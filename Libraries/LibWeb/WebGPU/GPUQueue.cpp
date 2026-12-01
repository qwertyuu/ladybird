/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibGfx/Bitmap.h>
#include <LibWeb/HTML/HTMLCanvasElement.h>
#include <LibWeb/HTML/Canvas/CanvasDrawImage.h>
#include <LibWeb/HTML/ImageBitmap.h>
#include <LibWeb/HTML/OffscreenCanvas.h>
#include <LibWeb/WebIDL/AbstractOperations.h>
#include <LibWeb/WebGPU/GPUQueue.h>
#include <LibWeb/WebGPU/GPUDevice.h>
#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPUTexture.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUQueue);

static u16 float_to_half_bits(float value)
{
    auto bits = bit_cast<u32>(value);
    auto sign = (bits >> 16) & 0x8000;
    auto exponent = static_cast<int>((bits >> 23) & 0xff) - 127 + 15;
    auto mantissa = bits & 0x7fffff;
    if (exponent <= 0) {
        if (exponent < -10)
            return static_cast<u16>(sign);
        mantissa = (mantissa | 0x800000) >> (1 - exponent);
        return static_cast<u16>(sign | ((mantissa + 0x1000) >> 13));
    }
    if (exponent >= 31)
        return static_cast<u16>(sign | 0x7c00);
    return static_cast<u16>(sign | (static_cast<u32>(exponent) << 10) | ((mantissa + 0x1000) >> 13));
}

static u32 pack_unsigned_float(float value, u32 mantissa_bits)
{
    if (value <= 0)
        return 0;
    int exponent = 0;
    auto significand = frexp(value, &exponent) * 2.0f;
    --exponent;
    auto mantissa = static_cast<u32>(round((significand - 1.0f) * static_cast<float>(1u << mantissa_bits)));
    if (mantissa == (1u << mantissa_bits)) {
        mantissa = 0;
        ++exponent;
    }
    return (static_cast<u32>(exponent + 15) << mantissa_bits) | mantissa;
}

GC::Ref<GPUQueue> GPUQueue::create(WGPUQueue handle, WGPUDevice device, GPUDevice& device_object, JS::Realm& realm)
{
    return GC::Heap::the().allocate<GPUQueue>(handle, device, device_object, realm);
}

GPUQueue::GPUQueue(WGPUQueue handle, WGPUDevice device, GPUDevice& device_object, JS::Realm& realm)
    : m_handle(handle)
    , m_device(device)
    , m_device_object(device_object)
    , m_realm(realm)
{
    wgpuDeviceAddRef(m_device);
}

void GPUQueue::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_device_object);
}

GPUQueue::~GPUQueue()
{
    if (m_handle)
        wgpuQueueRelease(m_handle);
    if (m_device)
        wgpuDeviceRelease(m_device);
}

// https://www.w3.org/TR/webgpu/#dom-gpuqueue-submit
void GPUQueue::submit(GC::RootVector<GC::Ref<GPUCommandBuffer>> const& command_buffers)
{
    Vector<WGPUCommandBuffer> handles;
    bool has_validation_error = false;
    for (size_t i = 0; i < command_buffers.size(); ++i) {
        auto const& command_buffer = command_buffers[i];
        bool is_duplicate = false;
        for (size_t j = 0; j < i; ++j) {
            if (command_buffers[j].ptr() == command_buffer.ptr()) {
                is_duplicate = true;
                break;
            }
        }
        has_validation_error |= !command_buffer->handle()
            || command_buffer->has_destroyed_attachments()
            || command_buffer->device() != m_device_object.ptr()
            || command_buffer->is_submitted()
            || is_duplicate;
        command_buffer->set_submitted();
        handles.append(command_buffer->handle());
    }
    if (has_validation_error) {
        if (m_device_object)
            m_device_object->report_validation_error("Queue submission contains an invalid command buffer"sv);
        return;
    }
    wgpuQueueSubmit(m_handle, handles.size(), handles.data());
}

void GPUQueue::write_texture(Bindings::GPUImageCopyTexture const& destination, WebIDL::BufferSource const& data, Bindings::GPUImageDataLayout const& data_layout, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const& copy_size)
{
    if (!destination.texture->handle() || destination.texture->is_destroyed() || destination.texture->device() != m_device_object.ptr()) {
        if (m_device_object)
            m_device_object->report_validation_error("writeTexture has an invalid texture"sv);
        return;
    }
    auto bytes = WebIDL::get_buffer_source_copy(data);
    if (bytes.is_error())
        return;
    if (data_layout.offset > bytes.value().bytes().size()) {
        if (m_device_object)
            m_device_object->report_validation_error("writeTexture data offset exceeds the source data size"sv);
        return;
    }

    WGPUOrigin3D origin = {};
    destination.origin.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0) origin.x = values[0];
            if (values.size() > 1) origin.y = values[1];
            if (values.size() > 2) origin.z = values[2];
        },
        [&](Bindings::GPUOrigin3DDict const& value) { origin = { value.x, value.y, value.z }; });

    WGPUExtent3D extent = { 1, 1, 1 };
    copy_size.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0) extent.width = values[0];
            if (values.size() > 1) extent.height = values[1];
            if (values.size() > 2) extent.depthOrArrayLayers = values[2];
        },
        [&](Bindings::GPUCopyExtent3DDict const& value) { extent = { value.width, value.height, value.depth_or_array_layers }; });

    // A zero-sized copy performs no memory access. In particular, rowsPerImage may
    // be zero when the copied height is zero; wgpu-native's C API conversion
    // currently cannot represent every such layout without panicking.
    if (!destination.texture->is_valid_copy_region(destination.mip_level, origin, extent, WGPUTextureUsage_CopyDst)) {
        if (m_device_object)
            m_device_object->report_validation_error("writeTexture uses an invalid texture copy region or usage"sv);
        return;
    }
    if (!texture_copy_aspect_is_valid(destination.texture->native_format(), destination.aspect, true)) {
        if (m_device_object)
            m_device_object->report_validation_error("writeTexture uses an unsupported texture aspect"sv);
        return;
    }
    if (!texture_copy_layout_is_valid(destination.texture->native_format(), data_layout.bytes_per_row, data_layout.rows_per_image, extent, false, destination.aspect)) {
        if (m_device_object)
            m_device_object->report_validation_error("writeTexture has an invalid bytesPerRow or rowsPerImage layout"sv);
        return;
    }
    if (texture_copy_required_bytes(destination.texture->native_format(), data_layout.bytes_per_row, data_layout.rows_per_image, extent, data_layout.offset, destination.aspect) > bytes.value().bytes().size()) {
        if (m_device_object)
            m_device_object->report_validation_error("writeTexture source data is too small for the copy"sv);
        return;
    }
    if (!extent.width || !extent.height || !extent.depthOrArrayLayers)
        return;

    if ((data_layout.bytes_per_row.has_value() && *data_layout.bytes_per_row == 0) || (data_layout.rows_per_image.has_value() && *data_layout.rows_per_image == 0)) {
        if (m_device_object)
            m_device_object->report_validation_error("writeTexture has a zero copy stride"sv);
        return;
    }

    WGPUTexelCopyTextureInfo destination_info = {};
    destination_info.texture = destination.texture->handle();
    destination_info.mipLevel = destination.mip_level;
    destination_info.origin = origin;
    destination_info.aspect = texture_copy_aspect(destination.aspect);

    WGPUTexelCopyBufferLayout layout = {};
    layout.offset = data_layout.offset;
    layout.bytesPerRow = data_layout.bytes_per_row.value_or(WGPU_COPY_STRIDE_UNDEFINED);
    layout.rowsPerImage = data_layout.rows_per_image.value_or(WGPU_COPY_STRIDE_UNDEFINED);
    auto const& data_bytes = bytes.value().bytes();
    wgpuQueueWriteTexture(m_handle, &destination_info, data_bytes.data(), data_bytes.size(), &layout, &extent);
}

WebIDL::ExceptionOr<void> GPUQueue::copy_external_image_to_texture(Bindings::GPUExternalImageSource const& source, Bindings::GPUExternalImageDestination const& destination, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUExternalImageCopySize> const& copy_size)
{
    auto canvas_image_source = source.source.visit([](auto const& image) -> HTML::CanvasImageSource { return image; });
    if (HTML::image_is_not_origin_clean(canvas_image_source))
        return WebIDL::SecurityError::create(*m_realm, "Source image is not origin-clean"_utf16);
    TRY(HTML::check_usability_of_image(canvas_image_source));

    auto source_state_error = source.source.visit(
        [&](GC::Ref<HTML::ImageBitmap> bitmap) -> Optional<GC::Ref<WebIDL::DOMException>> {
            if (bitmap->is_detached())
                return WebIDL::InvalidStateError::create(*m_realm, "ImageBitmap is detached"_utf16);
            return {};
        },
        [&](GC::Ref<HTML::HTMLCanvasElement> canvas) -> Optional<GC::Ref<WebIDL::DOMException>> {
            if (canvas->is_placeholder())
                return WebIDL::InvalidStateError::create(*m_realm, "HTMLCanvasElement is a placeholder"_utf16);
            if (canvas->context().has<Empty>())
                return WebIDL::OperationError::create(*m_realm, "Canvas has no rendering context"_utf16);
            return {};
        },
        [&](GC::Ref<HTML::OffscreenCanvas> canvas) -> Optional<GC::Ref<WebIDL::DOMException>> {
            if (canvas->is_detached())
                return WebIDL::InvalidStateError::create(*m_realm, "OffscreenCanvas is detached"_utf16);
            if (canvas->context().has<Empty>())
                return WebIDL::OperationError::create(*m_realm, "OffscreenCanvas has no rendering context"_utf16);
            return {};
        });
    if (source_state_error.has_value())
        return source_state_error.release_value();

    if (!destination.texture->handle() || destination.texture->is_destroyed() || destination.texture->device() != m_device_object.ptr()) {
        if (m_device_object)
            m_device_object->report_validation_error("copyExternalImageToTexture has an invalid texture"sv);
        return {};
    }

    Optional<Gfx::DecodedImageFrame> canvas_frame;
    Gfx::DecodedImageFrame const* frame = nullptr;
    source.source.visit(
        [&](GC::Ref<HTML::ImageBitmap> const& bitmap) { frame = bitmap->frame(); },
        [&](GC::Ref<HTML::HTMLCanvasElement> const& canvas) {
            canvas_frame = canvas->get_frame_from_surface();
            if (canvas_frame.has_value())
                frame = &*canvas_frame;
        },
        [&](GC::Ref<HTML::OffscreenCanvas> const& canvas) {
            canvas_frame = canvas->get_frame_from_surface();
            if (canvas_frame.has_value())
                frame = &*canvas_frame;
        });
    if (!frame) {
        if (m_device_object)
            m_device_object->report_validation_error("copyExternalImageToTexture has an invalid source"sv);
        return {};
    }
    u32 width = 0;
    u32 height = 1;
    u32 depth = 1;
    copy_size.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0) width = values[0];
            if (values.size() > 1) height = values[1];
            if (values.size() > 2) depth = values[2];
        },
        [&](Bindings::GPUExternalImageCopySize const& values) {
            width = values.width;
            height = values.height;
            depth = values.depth_or_array_layers;
        });
    if (depth > 1)
        return WebIDL::OperationError::create(*m_realm, "copySize depth must be 1"_utf16);
    if (source.origin.x > static_cast<u32>(frame->width())
        || source.origin.y > static_cast<u32>(frame->height())
        || width > static_cast<u32>(frame->width()) - source.origin.x
        || height > static_cast<u32>(frame->height()) - source.origin.y)
        return WebIDL::OperationError::create(*m_realm, "Source image copy region is out of bounds"_utf16);

    WGPUOrigin3D destination_origin = {};
    destination.origin.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0) destination_origin.x = values[0];
            if (values.size() > 1) destination_origin.y = values[1];
            if (values.size() > 2) destination_origin.z = values[2];
        },
        [&](Bindings::GPUOrigin3DDict const& value) { destination_origin = { value.x, value.y, value.z }; });
    WGPUExtent3D extent = { width, height, depth };
    if (!destination.texture->is_valid_copy_region(destination.mip_level, destination_origin, extent, WGPUTextureUsage_CopyDst | WGPUTextureUsage_RenderAttachment)) {
        if (m_device_object)
            m_device_object->report_validation_error("copyExternalImageToTexture has an invalid destination region or usage"sv);
        return {};
    }

    auto bitmap = frame->bitmap_sharing_pixels();
    auto destination_format = destination.texture->native_format();
    switch (destination_format) {
    case WGPUTextureFormat_R8Unorm:
    case WGPUTextureFormat_RG8Unorm:
    case WGPUTextureFormat_RGBA8Unorm:
    case WGPUTextureFormat_RGBA8UnormSrgb:
    case WGPUTextureFormat_BGRA8Unorm:
    case WGPUTextureFormat_BGRA8UnormSrgb:
    case WGPUTextureFormat_R16Unorm:
    case WGPUTextureFormat_RG16Unorm:
    case WGPUTextureFormat_RGBA16Unorm:
    case WGPUTextureFormat_R16Float:
    case WGPUTextureFormat_RG16Float:
    case WGPUTextureFormat_RGBA16Float:
    case WGPUTextureFormat_R32Float:
    case WGPUTextureFormat_RG32Float:
    case WGPUTextureFormat_RGBA32Float:
    case WGPUTextureFormat_RGB10A2Unorm:
    case WGPUTextureFormat_RG11B10Ufloat:
        break;
    default:
        if (m_device_object)
            m_device_object->report_validation_error("copyExternalImageToTexture uses an unsupported texture format"sv);
        return {};
    }
    if (!width || !height || !depth)
        return {};
    auto bytes_per_pixel = texture_copy_bytes_per_block(destination_format, Bindings::GPUTextureAspect::All);
    Vector<u8> pixels;
    pixels.ensure_capacity(static_cast<size_t>(width) * height * bytes_per_pixel);
    auto append_u16 = [&](u16 value) {
        pixels.append(static_cast<u8>(value));
        pixels.append(static_cast<u8>(value >> 8));
    };
    auto append_u32 = [&](u32 value) {
        for (u32 byte = 0; byte < 4; ++byte)
            pixels.append(static_cast<u8>(value >> (byte * 8)));
    };
    auto append_channel = [&](float value) {
        switch (destination_format) {
        case WGPUTextureFormat_R8Unorm:
        case WGPUTextureFormat_RG8Unorm:
            pixels.append(static_cast<u8>(round(value * 255.0f)));
            break;
        case WGPUTextureFormat_R16Unorm:
        case WGPUTextureFormat_RG16Unorm:
        case WGPUTextureFormat_RGBA16Unorm:
            append_u16(static_cast<u16>(round(value * 65535.0f)));
            break;
        case WGPUTextureFormat_R16Float:
        case WGPUTextureFormat_RG16Float:
        case WGPUTextureFormat_RGBA16Float:
            append_u16(float_to_half_bits(value));
            break;
        case WGPUTextureFormat_R32Float:
        case WGPUTextureFormat_RG32Float:
        case WGPUTextureFormat_RGBA32Float:
            append_u32(bit_cast<u32>(value));
            break;
        default:
            pixels.append(static_cast<u8>(round(value * 255.0f)));
            break;
        }
    };
    for (u32 y = 0; y < height; ++y) {
        for (u32 x = 0; x < width; ++x) {
            auto color = bitmap->get_pixel(static_cast<int>(source.origin.x + x), static_cast<int>(source.origin.y + y));
            auto r = color.red() / 255.0f;
            auto g = color.green() / 255.0f;
            auto b = color.blue() / 255.0f;
            auto a = color.alpha() / 255.0f;
            switch (destination_format) {
            case WGPUTextureFormat_R8Unorm:
            case WGPUTextureFormat_R16Unorm:
            case WGPUTextureFormat_R16Float:
            case WGPUTextureFormat_R32Float:
                append_channel(r);
                break;
            case WGPUTextureFormat_RG8Unorm:
            case WGPUTextureFormat_RG16Unorm:
            case WGPUTextureFormat_RG16Float:
            case WGPUTextureFormat_RG32Float:
                append_channel(r);
                append_channel(g);
                break;
            case WGPUTextureFormat_RGBA16Unorm:
            case WGPUTextureFormat_RGBA16Float:
            case WGPUTextureFormat_RGBA32Float:
                append_channel(r);
                append_channel(g);
                append_channel(b);
                append_channel(a);
                break;
            case WGPUTextureFormat_RGB10A2Unorm:
                append_u32(static_cast<u32>(round(r * 1023.0f)) | (static_cast<u32>(round(g * 1023.0f)) << 10) | (static_cast<u32>(round(b * 1023.0f)) << 20) | (static_cast<u32>(round(a * 3.0f)) << 30));
                break;
            case WGPUTextureFormat_RG11B10Ufloat:
                append_u32(pack_unsigned_float(r, 6) | (pack_unsigned_float(g, 6) << 11) | (pack_unsigned_float(b, 5) << 22));
                break;
            case WGPUTextureFormat_BGRA8Unorm:
            case WGPUTextureFormat_BGRA8UnormSrgb:
                pixels.append(color.blue());
                pixels.append(color.green());
                pixels.append(color.red());
                pixels.append(color.alpha());
                break;
            default:
                pixels.append(color.red());
                pixels.append(color.green());
                pixels.append(color.blue());
                pixels.append(color.alpha());
                break;
            }
        }
    }

    WGPUTexelCopyTextureInfo destination_info = {};
    destination_info.texture = destination.texture->handle();
    destination_info.mipLevel = destination.mip_level;
    destination_info.origin = destination_origin;
    WGPUTexelCopyBufferLayout layout = {};
    layout.bytesPerRow = width * bytes_per_pixel;
    layout.rowsPerImage = height;
    wgpuQueueWriteTexture(m_handle, &destination_info, pixels.data(), pixels.size(), &layout, &extent);
    return {};
}

void GPUQueue::write_bytes(GC::Ref<GPUBuffer> buffer, u64 buffer_offset, ReadonlyBytes bytes, u64 byte_offset, Optional<u64> byte_size)
{
    if (!buffer->handle() || buffer->is_destroyed() || buffer->is_mapped_or_pending()) {
        if (m_device_object)
            m_device_object->report_validation_error("writeBuffer uses an invalid or mapped buffer"sv);
        return;
    }
    if (byte_offset > bytes.size())
        return;
    u64 length = byte_size.has_value() ? *byte_size : bytes.size() - byte_offset;
    if (byte_offset + length > bytes.size())
        return;
    if ((buffer->usage() & WGPUBufferUsage_CopyDst) == 0 || buffer_offset % 4 != 0 || length % 4 != 0 || buffer_offset > buffer->size() || length > buffer->size() - buffer_offset) {
        if (m_device_object)
            m_device_object->report_validation_error("writeBuffer destination range or usage is invalid"sv);
        return;
    }
    wgpuQueueWriteBuffer(m_handle, buffer->handle(), buffer_offset, bytes.data() + byte_offset, length);
}

// https://www.w3.org/TR/webgpu/#dom-gpuqueue-onsubmittedworkdone
void GPUQueue::on_submitted_work_done(GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);
    bool done = false;
    WGPUQueueWorkDoneCallbackInfo callback_info = {};
    callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
    callback_info.callback = [](WGPUQueueWorkDoneStatus, WGPUStringView, void* userdata1, void*) {
        *static_cast<bool*>(userdata1) = true;
    };
    callback_info.userdata1 = &done;
    wgpuQueueOnSubmittedWorkDone(m_handle, callback_info);
    Backend::wait_for(done);
    WebIDL::resolve_promise(realm, promise, JS::js_undefined());
}

}
