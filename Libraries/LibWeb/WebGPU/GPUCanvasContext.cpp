/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGfx/Bitmap.h>
#include <LibWeb/HTML/HTMLCanvasElement.h>
#include <LibWeb/Platform/EventLoopPlugin.h>
#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPUCanvasContext.h>
#include <LibWeb/WebGPU/GPUQueue.h>
#include <LibWeb/WebIDL/DOMException.h>
#include <algorithm>
#include <cmath>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUCanvasContext);

GC::Ref<GPUCanvasContext> GPUCanvasContext::create(HTML::HTMLCanvasElement& canvas)
{
    return GC::Heap::the().allocate<GPUCanvasContext>(Canvas { GC::Ref { canvas } });
}

GC::Ref<GPUCanvasContext> GPUCanvasContext::create(HTML::OffscreenCanvas& canvas)
{
    return GC::Heap::the().allocate<GPUCanvasContext>(Canvas { GC::Ref { canvas } });
}

GPUCanvasContext::GPUCanvasContext(Canvas canvas)
    : m_canvas(move(canvas))
{
}

GPUCanvasContext::~GPUCanvasContext() = default;

void GPUCanvasContext::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_canvas);
    visitor.visit(m_device);
    visitor.visit(m_texture);
}

void GPUCanvasContext::configure(Bindings::GPUCanvasConfiguration const& configuration)
{
    auto format = texture_format(configuration.format);
    if (format == WGPUTextureFormat_BGRA8Unorm
        && (configuration.usage & WGPUTextureUsage_StorageBinding)
        && !wgpuDeviceHasFeature(configuration.device->handle(), WGPUFeatureName_BGRA8UnormStorage)) {
        configuration.device->report_validation_error("bgra8unorm storage usage requires the bgra8unorm-storage feature"sv);
        return;
    }
    m_device = configuration.device;
    m_format = format;
    m_view_formats.clear();
    for (auto const& format : configuration.view_formats)
        m_view_formats.append(texture_format(format));
    m_usage = configuration.usage;
    m_premultiplied = configuration.alpha_mode == "premultiplied"sv;
    m_texture = nullptr;
}

void GPUCanvasContext::unconfigure()
{
    m_device = nullptr;
    m_texture = nullptr;
}

// https://www.w3.org/TR/webgpu/#dom-gpucanvascontext-getcurrenttexture
WebIDL::ExceptionOr<GC::Ref<GPUTexture>> GPUCanvasContext::get_current_texture()
{
    if (!m_device)
        return m_canvas.visit([](auto const& canvas) { return WebIDL::InvalidStateError::create(canvas->canvas_relevant_global_object().shape().realm(), "Canvas context is not configured"_utf16); });

    u32 width = m_canvas.visit([](auto const& canvas) { return max<u32>(canvas->width(), 1); });
    u32 height = m_canvas.visit([](auto const& canvas) { return max<u32>(canvas->height(), 1); });
    if (!m_texture || m_texture->width() != width || m_texture->height() != height) {
        WGPUTextureDescriptor descriptor = {};
        descriptor.usage = m_usage | WGPUTextureUsage_CopySrc;
        descriptor.dimension = WGPUTextureDimension_2D;
        descriptor.size = { width, height, 1 };
        descriptor.format = m_format;
        descriptor.mipLevelCount = 1;
        descriptor.sampleCount = 1;
        descriptor.viewFormatCount = m_view_formats.size();
        descriptor.viewFormats = m_view_formats.data();
        m_texture = GPUTexture::create(wgpuDeviceCreateTexture(m_device->handle(), &descriptor), descriptor.usage, *m_device, descriptor.format);
    }

    if (!m_present_scheduled) {
        m_present_scheduled = true;
        Platform::EventLoopPlugin::the().deferred_invoke(GC::create_function(GC::Heap::the(), GC::captures(GC::Ref { *this }), [](auto& self) {
            self->present();
        }));
    }
    return GC::Ref { *m_texture };
}

void GPUCanvasContext::present()
{
    m_present_scheduled = false;
    if (!m_device || !m_texture)
        return;

    bool is_bgra = m_format == WGPUTextureFormat_BGRA8Unorm || m_format == WGPUTextureFormat_BGRA8UnormSrgb;
    bool is_rgba = m_format == WGPUTextureFormat_RGBA8Unorm || m_format == WGPUTextureFormat_RGBA8UnormSrgb;
    bool is_rgba16_float = m_format == WGPUTextureFormat_RGBA16Float;
    if (!is_bgra && !is_rgba && !is_rgba16_float)
        return;

    u32 width = m_texture->width();
    u32 height = m_texture->height();
    u32 bytes_per_pixel = is_rgba16_float ? 8 : 4;
    u32 bytes_per_row = (width * bytes_per_pixel + 255) & ~255u;
    u64 buffer_size = static_cast<u64>(bytes_per_row) * height;

    WGPUBufferDescriptor buffer_descriptor = {};
    buffer_descriptor.usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst;
    buffer_descriptor.size = buffer_size;
    auto* buffer = wgpuDeviceCreateBuffer(m_device->handle(), &buffer_descriptor);

    auto* encoder = wgpuDeviceCreateCommandEncoder(m_device->handle(), nullptr);
    WGPUTexelCopyTextureInfo source = {};
    source.texture = m_texture->handle();
    source.aspect = WGPUTextureAspect_All;
    WGPUTexelCopyBufferInfo destination = {};
    destination.buffer = buffer;
    destination.layout.bytesPerRow = bytes_per_row;
    destination.layout.rowsPerImage = height;
    WGPUExtent3D extent = { width, height, 1 };
    wgpuCommandEncoderCopyTextureToBuffer(encoder, &source, &destination, &extent);
    auto* command_buffer = wgpuCommandEncoderFinish(encoder, nullptr);
    auto* queue = wgpuDeviceGetQueue(m_device->handle());
    wgpuQueueSubmit(queue, 1, &command_buffer);

    bool done = false;
    WGPUBufferMapCallbackInfo callback_info = {};
    callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
    callback_info.callback = [](WGPUMapAsyncStatus, WGPUStringView, void* userdata1, void*) {
        *static_cast<bool*>(userdata1) = true;
    };
    callback_info.userdata1 = &done;
    wgpuBufferMapAsync(buffer, WGPUMapMode_Read, 0, buffer_size, callback_info);
    Backend::wait_for(done);

    if (auto const* data = static_cast<u8 const*>(wgpuBufferGetConstMappedRange(buffer, 0, buffer_size))) {
        auto bitmap_or_error = Gfx::Bitmap::create(
            (is_bgra || is_rgba16_float) ? Gfx::BitmapFormat::BGRA8888 : Gfx::BitmapFormat::RGBA8888,
            Gfx::AlphaType::Premultiplied,
            { static_cast<int>(width), static_cast<int>(height) });
        if (!bitmap_or_error.is_error()) {
            auto bitmap = bitmap_or_error.release_value();
            for (u32 y = 0; y < height; ++y) {
                auto* row = bitmap->scanline_u8(y);
                auto const* source_row = data + static_cast<size_t>(y) * bytes_per_row;
                if (is_rgba16_float) {
                    auto const* source_pixels = reinterpret_cast<f16 const*>(source_row);
                    for (u32 x = 0; x < width; ++x) {
                        auto to_srgb = [](float value) {
                            value = std::clamp(value, 0.0f, 1.0f);
                            auto encoded = value <= 0.0031308f ? value * 12.92f : 1.055f * std::pow(value, 1.0f / 2.4f) - 0.055f;
                            return static_cast<u8>(std::clamp(encoded * 255.0f, 0.0f, 255.0f));
                        };
                        auto red = to_srgb(static_cast<float>(source_pixels[x * 4 + 0]));
                        auto green = to_srgb(static_cast<float>(source_pixels[x * 4 + 1]));
                        auto blue = to_srgb(static_cast<float>(source_pixels[x * 4 + 2]));
                        row[x * 4 + 0] = blue;
                        row[x * 4 + 1] = green;
                        row[x * 4 + 2] = red;
                        row[x * 4 + 3] = m_premultiplied ? static_cast<u8>(std::clamp(static_cast<float>(source_pixels[x * 4 + 3]) * 255.0f, 0.0f, 255.0f)) : 0xff;
                    }
                } else {
                    memcpy(row, source_row, width * 4);
                    if (!m_premultiplied) {
                        for (u32 x = 0; x < width; ++x)
                            row[x * 4 + 3] = 0xff;
                    }
                }
            }
            if (auto frame = Gfx::DecodedImageFrame::create(*bitmap); !frame.is_error()) {
                m_frame = frame.release_value();
                m_canvas.visit(
                    [](GC::Ref<HTML::HTMLCanvasElement>& canvas) { canvas->did_change_canvas_content(); },
                    [&](GC::Ref<HTML::OffscreenCanvas>& canvas) { canvas->update_gpu_canvas_frame(m_frame); });
            }
        }
        wgpuBufferUnmap(buffer);
    }

    wgpuCommandBufferRelease(command_buffer);
    wgpuCommandEncoderRelease(encoder);
    wgpuQueueRelease(queue);
    wgpuBufferRelease(buffer);
}

}
