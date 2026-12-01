/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPUDevice.h>
#include <LibWeb/WebGPU/GPUTexture.h>

namespace Web::WebGPU {

static WGPUTextureViewDimension view_dimension(Utf16String const& dimension)
{
    if (dimension == "1d"_utf16)
        return WGPUTextureViewDimension_1D;
    if (dimension == "2d-array"_utf16)
        return WGPUTextureViewDimension_2DArray;
    if (dimension == "cube"_utf16)
        return WGPUTextureViewDimension_Cube;
    if (dimension == "cube-array"_utf16)
        return WGPUTextureViewDimension_CubeArray;
    if (dimension == "3d"_utf16)
        return WGPUTextureViewDimension_3D;
    return WGPUTextureViewDimension_2D;
}

GC_DEFINE_ALLOCATOR(GPUTexture);

GC::Ref<GPUTexture> GPUTexture::create(WGPUTexture handle, u32 usage, GC::Ptr<GPUDevice> device, WGPUTextureFormat format)
{
    return GC::Heap::the().allocate<GPUTexture>(handle, usage, device, format);
}

GPUTexture::~GPUTexture()
{
    if (m_handle)
        wgpuTextureRelease(m_handle);
}

GC::Ref<GPUTextureView> GPUTexture::create_view(Bindings::GPUTextureViewDescriptor const& descriptor)
{
    if (m_destroyed)
        return GPUTextureView::create(nullptr, 0, 0, {}, {}, true, *this);
    if (!m_handle) {
        if (m_device)
            m_device->report_validation_error("Cannot create a view of an invalid texture"sv);
        return GPUTextureView::create(nullptr);
    }
    if (descriptor.usage & ~m_usage) {
        if (m_device)
            m_device->report_validation_error("GPUTextureView usage must be a subset of the texture usage"sv);
        return GPUTextureView::create(nullptr);
    }
    if ((m_usage & WGPUTextureUsage_TransientAttachment) && descriptor.usage && descriptor.usage != m_usage) {
        if (m_device)
            m_device->report_validation_error("Transient GPUTextureViews must use all or none of the texture usages"sv);
        return GPUTextureView::create(nullptr);
    }
    if (descriptor.array_layer_count.has_value() && *descriptor.array_layer_count == 0) {
        if (m_device)
            m_device->report_validation_error("GPUTextureView arrayLayerCount must be greater than zero"sv);
        return GPUTextureView::create(nullptr);
    }
    if (descriptor.mip_level_count.has_value() && *descriptor.mip_level_count == 0) {
        if (m_device)
            m_device->report_validation_error("GPUTextureView mipLevelCount must be greater than zero"sv);
        return GPUTextureView::create(nullptr);
    }
    auto label = descriptor.label.to_utf8();
    WGPUTextureViewDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.format = descriptor.format.has_value() ? texture_format(*descriptor.format) : WGPUTextureFormat_Undefined;
    backend_descriptor.dimension = descriptor.dimension.has_value() ? view_dimension(*descriptor.dimension) : WGPUTextureViewDimension_Undefined;
    backend_descriptor.usage = descriptor.usage;
    backend_descriptor.baseMipLevel = descriptor.base_mip_level;
    backend_descriptor.mipLevelCount = descriptor.mip_level_count.value_or(WGPU_MIP_LEVEL_COUNT_UNDEFINED);
    backend_descriptor.baseArrayLayer = descriptor.base_array_layer;
    backend_descriptor.arrayLayerCount = descriptor.array_layer_count.value_or(WGPU_ARRAY_LAYER_COUNT_UNDEFINED);
    if (descriptor.aspect == "depth-only"sv)
        backend_descriptor.aspect = WGPUTextureAspect_DepthOnly;
    else if (descriptor.aspect == "stencil-only"sv)
        backend_descriptor.aspect = WGPUTextureAspect_StencilOnly;
    else
        backend_descriptor.aspect = WGPUTextureAspect_All;
    auto const total_mip_levels = mip_level_count();
    auto const resolved_mip_level_count = descriptor.mip_level_count.value_or(descriptor.base_mip_level < total_mip_levels ? total_mip_levels - descriptor.base_mip_level : 0);
    auto const resolved_format = descriptor.format.value_or(format());
    auto const resolved_dimension = descriptor.dimension.value_or(dimension());
    auto resolved_layer_count = descriptor.array_layer_count.value_or(descriptor.base_array_layer < depth_or_array_layers() ? depth_or_array_layers() - descriptor.base_array_layer : 0);
    return GPUTextureView::create(wgpuTextureCreateView(m_handle, &backend_descriptor), resolved_mip_level_count, sample_count(), resolved_format, resolved_dimension, false, *this, descriptor.base_mip_level, descriptor.base_array_layer, resolved_layer_count, descriptor.aspect, descriptor.usage ? descriptor.usage : m_usage);
}

bool GPUTexture::is_valid_copy_region(u32 mip_level, WGPUOrigin3D origin, WGPUExtent3D extent, u32 required_usage) const
{
    if (!m_handle || m_destroyed || (m_usage & required_usage) != required_usage || sample_count() != 1 || mip_level >= mip_level_count())
        return false;

    if (!texture_copy_origin_is_block_aligned(m_format, origin.x, origin.y)
        || !texture_copy_size_is_block_aligned(m_format, extent.width, extent.height))
        return false;

    auto mip_dimension = [mip_level](u32 value) {
        if (mip_level >= 32)
            return 1u;
        return max(1u, value >> mip_level);
    };
    auto width_at_mip = mip_dimension(width());
    auto height_at_mip = dimension() == "1d"_utf16 ? 1u : mip_dimension(height());
    auto depth_at_mip = dimension() == "3d"_utf16 ? mip_dimension(depth_or_array_layers()) : depth_or_array_layers();
    u32 block_width = 1;
    u32 block_height = 1;
    texture_copy_block_dimensions(m_format, block_width, block_height);
    width_at_mip = static_cast<u32>(((static_cast<u64>(width_at_mip) + block_width - 1) / block_width) * block_width);
    height_at_mip = static_cast<u32>(((static_cast<u64>(height_at_mip) + block_height - 1) / block_height) * block_height);

    return origin.x <= width_at_mip && extent.width <= width_at_mip - origin.x
        && origin.y <= height_at_mip && extent.height <= height_at_mip - origin.y
        && origin.z <= depth_at_mip && extent.depthOrArrayLayers <= depth_at_mip - origin.z;
}

Utf16String GPUTexture::format() const
{
    switch (m_format) {
    case WGPUTextureFormat_RGBA8Unorm:
        return "rgba8unorm"_utf16;
    case WGPUTextureFormat_RGBA8UnormSrgb:
        return "rgba8unorm-srgb"_utf16;
    case WGPUTextureFormat_BGRA8Unorm:
        return "bgra8unorm"_utf16;
    case WGPUTextureFormat_BGRA8UnormSrgb:
        return "bgra8unorm-srgb"_utf16;
    case WGPUTextureFormat_RGBA16Float:
        return "rgba16float"_utf16;
    case WGPUTextureFormat_RGBA32Float:
        return "rgba32float"_utf16;
    case WGPUTextureFormat_R8Unorm:
        return "r8unorm"_utf16;
    case WGPUTextureFormat_R32Uint:
        return "r32uint"_utf16;
    case WGPUTextureFormat_Depth16Unorm:
        return "depth16unorm"_utf16;
    case WGPUTextureFormat_Depth24Plus:
        return "depth24plus"_utf16;
    case WGPUTextureFormat_Stencil8:
        return "stencil8"_utf16;
    case WGPUTextureFormat_Depth24PlusStencil8:
        return "depth24plus-stencil8"_utf16;
    case WGPUTextureFormat_Depth32Float:
        return "depth32float"_utf16;
    case WGPUTextureFormat_Depth32FloatStencil8:
        return "depth32float-stencil8"_utf16;
    default:
        return ""_utf16;
    }
}

Utf16String GPUTexture::dimension() const
{
    switch (wgpuTextureGetDimension(m_handle)) {
    case WGPUTextureDimension_1D:
        return "1d"_utf16;
    case WGPUTextureDimension_3D:
        return "3d"_utf16;
    default:
        return "2d"_utf16;
    }
}

}
