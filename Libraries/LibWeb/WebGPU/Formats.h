/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Utf16String.h>
#include <AK/Optional.h>
#include <LibWeb/Bindings/GPUCommandEncoder.h>
#include <webgpu/webgpu.h>

namespace Web::WebGPU {

#define WEBGPU_MAP(name, value) \
    if (string == name##sv)     \
        return value;

inline WGPUTextureFormat texture_format(Utf16String const& string)
{
    WEBGPU_MAP("r8snorm", WGPUTextureFormat_R8Snorm)
    WEBGPU_MAP("r8uint", WGPUTextureFormat_R8Uint)
    WEBGPU_MAP("r8sint", WGPUTextureFormat_R8Sint)
    WEBGPU_MAP("r16unorm", WGPUTextureFormat_R16Unorm)
    WEBGPU_MAP("r16snorm", WGPUTextureFormat_R16Snorm)
    WEBGPU_MAP("r16uint", WGPUTextureFormat_R16Uint)
    WEBGPU_MAP("r16sint", WGPUTextureFormat_R16Sint)
    WEBGPU_MAP("r16float", WGPUTextureFormat_R16Float)
    WEBGPU_MAP("rg8unorm", WGPUTextureFormat_RG8Unorm)
    WEBGPU_MAP("rg8snorm", WGPUTextureFormat_RG8Snorm)
    WEBGPU_MAP("rg8uint", WGPUTextureFormat_RG8Uint)
    WEBGPU_MAP("rg8sint", WGPUTextureFormat_RG8Sint)
    WEBGPU_MAP("r8unorm", WGPUTextureFormat_R8Unorm)
    WEBGPU_MAP("r32uint", WGPUTextureFormat_R32Uint)
    WEBGPU_MAP("r32sint", WGPUTextureFormat_R32Sint)
    WEBGPU_MAP("r32float", WGPUTextureFormat_R32Float)
    WEBGPU_MAP("rgba8unorm", WGPUTextureFormat_RGBA8Unorm)
    WEBGPU_MAP("rgba8unorm-srgb", WGPUTextureFormat_RGBA8UnormSrgb)
    WEBGPU_MAP("rgba8snorm", WGPUTextureFormat_RGBA8Snorm)
    WEBGPU_MAP("rgba8uint", WGPUTextureFormat_RGBA8Uint)
    WEBGPU_MAP("rgba8sint", WGPUTextureFormat_RGBA8Sint)
    WEBGPU_MAP("bgra8unorm", WGPUTextureFormat_BGRA8Unorm)
    WEBGPU_MAP("bgra8unorm-srgb", WGPUTextureFormat_BGRA8UnormSrgb)
    WEBGPU_MAP("rgba16float", WGPUTextureFormat_RGBA16Float)
    WEBGPU_MAP("rgba16unorm", WGPUTextureFormat_RGBA16Unorm)
    WEBGPU_MAP("rgba16snorm", WGPUTextureFormat_RGBA16Snorm)
    WEBGPU_MAP("rgba16uint", WGPUTextureFormat_RGBA16Uint)
    WEBGPU_MAP("rgba16sint", WGPUTextureFormat_RGBA16Sint)
    WEBGPU_MAP("rgba32float", WGPUTextureFormat_RGBA32Float)
    WEBGPU_MAP("rgba32uint", WGPUTextureFormat_RGBA32Uint)
    WEBGPU_MAP("rgba32sint", WGPUTextureFormat_RGBA32Sint)
    WEBGPU_MAP("rg16unorm", WGPUTextureFormat_RG16Unorm)
    WEBGPU_MAP("rg16snorm", WGPUTextureFormat_RG16Snorm)
    WEBGPU_MAP("rg16uint", WGPUTextureFormat_RG16Uint)
    WEBGPU_MAP("rg16sint", WGPUTextureFormat_RG16Sint)
    WEBGPU_MAP("rg16float", WGPUTextureFormat_RG16Float)
    WEBGPU_MAP("rg32float", WGPUTextureFormat_RG32Float)
    WEBGPU_MAP("rg32uint", WGPUTextureFormat_RG32Uint)
    WEBGPU_MAP("rg32sint", WGPUTextureFormat_RG32Sint)
    WEBGPU_MAP("rgb10a2uint", WGPUTextureFormat_RGB10A2Uint)
    WEBGPU_MAP("rgb10a2unorm", WGPUTextureFormat_RGB10A2Unorm)
    WEBGPU_MAP("rg11b10ufloat", WGPUTextureFormat_RG11B10Ufloat)
    WEBGPU_MAP("rgb9e5ufloat", WGPUTextureFormat_RGB9E5Ufloat)
    WEBGPU_MAP("stencil8", WGPUTextureFormat_Stencil8)
    WEBGPU_MAP("depth16unorm", WGPUTextureFormat_Depth16Unorm)
    WEBGPU_MAP("depth24plus", WGPUTextureFormat_Depth24Plus)
    WEBGPU_MAP("depth24plus-stencil8", WGPUTextureFormat_Depth24PlusStencil8)
    WEBGPU_MAP("depth32float", WGPUTextureFormat_Depth32Float)
    WEBGPU_MAP("depth32float-stencil8", WGPUTextureFormat_Depth32FloatStencil8)
    WEBGPU_MAP("bc1-rgba-unorm", WGPUTextureFormat_BC1RGBAUnorm)
    WEBGPU_MAP("bc1-rgba-unorm-srgb", WGPUTextureFormat_BC1RGBAUnormSrgb)
    WEBGPU_MAP("bc2-rgba-unorm", WGPUTextureFormat_BC2RGBAUnorm)
    WEBGPU_MAP("bc2-rgba-unorm-srgb", WGPUTextureFormat_BC2RGBAUnormSrgb)
    WEBGPU_MAP("bc3-rgba-unorm", WGPUTextureFormat_BC3RGBAUnorm)
    WEBGPU_MAP("bc3-rgba-unorm-srgb", WGPUTextureFormat_BC3RGBAUnormSrgb)
    WEBGPU_MAP("bc4-r-unorm", WGPUTextureFormat_BC4RUnorm)
    WEBGPU_MAP("bc4-r-snorm", WGPUTextureFormat_BC4RSnorm)
    WEBGPU_MAP("bc5-rg-unorm", WGPUTextureFormat_BC5RGUnorm)
    WEBGPU_MAP("bc5-rg-snorm", WGPUTextureFormat_BC5RGSnorm)
    WEBGPU_MAP("bc6h-rgb-ufloat", WGPUTextureFormat_BC6HRGBUfloat)
    WEBGPU_MAP("bc6h-rgb-float", WGPUTextureFormat_BC6HRGBFloat)
    WEBGPU_MAP("bc7-rgba-unorm", WGPUTextureFormat_BC7RGBAUnorm)
    WEBGPU_MAP("bc7-rgba-unorm-srgb", WGPUTextureFormat_BC7RGBAUnormSrgb)
    WEBGPU_MAP("etc2-rgb8unorm", WGPUTextureFormat_ETC2RGB8Unorm)
    WEBGPU_MAP("etc2-rgb8unorm-srgb", WGPUTextureFormat_ETC2RGB8UnormSrgb)
    WEBGPU_MAP("etc2-rgb8a1unorm", WGPUTextureFormat_ETC2RGB8A1Unorm)
    WEBGPU_MAP("etc2-rgb8a1unorm-srgb", WGPUTextureFormat_ETC2RGB8A1UnormSrgb)
    WEBGPU_MAP("etc2-rgba8unorm", WGPUTextureFormat_ETC2RGBA8Unorm)
    WEBGPU_MAP("etc2-rgba8unorm-srgb", WGPUTextureFormat_ETC2RGBA8UnormSrgb)
    WEBGPU_MAP("eac-r11unorm", WGPUTextureFormat_EACR11Unorm)
    WEBGPU_MAP("eac-r11snorm", WGPUTextureFormat_EACR11Snorm)
    WEBGPU_MAP("eac-rg11unorm", WGPUTextureFormat_EACRG11Unorm)
    WEBGPU_MAP("eac-rg11snorm", WGPUTextureFormat_EACRG11Snorm)
    WEBGPU_MAP("astc-4x4-unorm", WGPUTextureFormat_ASTC4x4Unorm)
    WEBGPU_MAP("astc-4x4-unorm-srgb", WGPUTextureFormat_ASTC4x4UnormSrgb)
    WEBGPU_MAP("astc-5x4-unorm", WGPUTextureFormat_ASTC5x4Unorm)
    WEBGPU_MAP("astc-5x4-unorm-srgb", WGPUTextureFormat_ASTC5x4UnormSrgb)
    WEBGPU_MAP("astc-5x5-unorm", WGPUTextureFormat_ASTC5x5Unorm)
    WEBGPU_MAP("astc-5x5-unorm-srgb", WGPUTextureFormat_ASTC5x5UnormSrgb)
    WEBGPU_MAP("astc-6x5-unorm", WGPUTextureFormat_ASTC6x5Unorm)
    WEBGPU_MAP("astc-6x5-unorm-srgb", WGPUTextureFormat_ASTC6x5UnormSrgb)
    WEBGPU_MAP("astc-6x6-unorm", WGPUTextureFormat_ASTC6x6Unorm)
    WEBGPU_MAP("astc-6x6-unorm-srgb", WGPUTextureFormat_ASTC6x6UnormSrgb)
    WEBGPU_MAP("astc-8x5-unorm", WGPUTextureFormat_ASTC8x5Unorm)
    WEBGPU_MAP("astc-8x5-unorm-srgb", WGPUTextureFormat_ASTC8x5UnormSrgb)
    WEBGPU_MAP("astc-8x6-unorm", WGPUTextureFormat_ASTC8x6Unorm)
    WEBGPU_MAP("astc-8x6-unorm-srgb", WGPUTextureFormat_ASTC8x6UnormSrgb)
    WEBGPU_MAP("astc-8x8-unorm", WGPUTextureFormat_ASTC8x8Unorm)
    WEBGPU_MAP("astc-8x8-unorm-srgb", WGPUTextureFormat_ASTC8x8UnormSrgb)
    WEBGPU_MAP("astc-10x5-unorm", WGPUTextureFormat_ASTC10x5Unorm)
    WEBGPU_MAP("astc-10x5-unorm-srgb", WGPUTextureFormat_ASTC10x5UnormSrgb)
    WEBGPU_MAP("astc-10x6-unorm", WGPUTextureFormat_ASTC10x6Unorm)
    WEBGPU_MAP("astc-10x6-unorm-srgb", WGPUTextureFormat_ASTC10x6UnormSrgb)
    WEBGPU_MAP("astc-10x8-unorm", WGPUTextureFormat_ASTC10x8Unorm)
    WEBGPU_MAP("astc-10x8-unorm-srgb", WGPUTextureFormat_ASTC10x8UnormSrgb)
    WEBGPU_MAP("astc-10x10-unorm", WGPUTextureFormat_ASTC10x10Unorm)
    WEBGPU_MAP("astc-10x10-unorm-srgb", WGPUTextureFormat_ASTC10x10UnormSrgb)
    WEBGPU_MAP("astc-12x10-unorm", WGPUTextureFormat_ASTC12x10Unorm)
    WEBGPU_MAP("astc-12x10-unorm-srgb", WGPUTextureFormat_ASTC12x10UnormSrgb)
    WEBGPU_MAP("astc-12x12-unorm", WGPUTextureFormat_ASTC12x12Unorm)
    WEBGPU_MAP("astc-12x12-unorm-srgb", WGPUTextureFormat_ASTC12x12UnormSrgb)
    return WGPUTextureFormat_Undefined;
}

inline WGPUTextureAspect texture_copy_aspect(Bindings::GPUTextureAspect aspect)
{
    switch (aspect) {
    case Bindings::GPUTextureAspect::DepthOnly:
        return WGPUTextureAspect_DepthOnly;
    case Bindings::GPUTextureAspect::StencilOnly:
        return WGPUTextureAspect_StencilOnly;
    case Bindings::GPUTextureAspect::All:
        return WGPUTextureAspect_All;
    }
    return WGPUTextureAspect_All;
}

inline bool texture_copy_aspect_is_valid(WGPUTextureFormat format, Bindings::GPUTextureAspect aspect, bool to_texture)
{
    using Aspect = Bindings::GPUTextureAspect;
    switch (format) {
    case WGPUTextureFormat_Depth24Plus:
        return false;
    case WGPUTextureFormat_Depth24PlusStencil8:
        return aspect == Aspect::StencilOnly;
    case WGPUTextureFormat_Depth16Unorm:
        return aspect == Aspect::All || aspect == Aspect::DepthOnly;
    case WGPUTextureFormat_Depth32Float:
        return !to_texture && (aspect == Aspect::All || aspect == Aspect::DepthOnly);
    case WGPUTextureFormat_Depth32FloatStencil8:
        return to_texture ? aspect == Aspect::StencilOnly : (aspect == Aspect::DepthOnly || aspect == Aspect::StencilOnly);
    case WGPUTextureFormat_Stencil8:
        return aspect == Aspect::All || aspect == Aspect::StencilOnly;
    default:
        return aspect == Aspect::All;
    }
}

// Keep block-based copy validation common to queue writes and encoder copies.
inline void texture_copy_block_dimensions(WGPUTextureFormat format, u32& width, u32& height)
{
    width = 1;
    height = 1;
    switch (format) {
    case WGPUTextureFormat_BC1RGBAUnorm:
    case WGPUTextureFormat_BC1RGBAUnormSrgb:
    case WGPUTextureFormat_BC2RGBAUnorm:
    case WGPUTextureFormat_BC2RGBAUnormSrgb:
    case WGPUTextureFormat_BC3RGBAUnorm:
    case WGPUTextureFormat_BC3RGBAUnormSrgb:
    case WGPUTextureFormat_BC4RUnorm:
    case WGPUTextureFormat_BC4RSnorm:
    case WGPUTextureFormat_BC5RGUnorm:
    case WGPUTextureFormat_BC5RGSnorm:
    case WGPUTextureFormat_BC6HRGBUfloat:
    case WGPUTextureFormat_BC6HRGBFloat:
    case WGPUTextureFormat_BC7RGBAUnorm:
    case WGPUTextureFormat_BC7RGBAUnormSrgb:
    case WGPUTextureFormat_ETC2RGB8Unorm:
    case WGPUTextureFormat_ETC2RGB8UnormSrgb:
    case WGPUTextureFormat_ETC2RGB8A1Unorm:
    case WGPUTextureFormat_ETC2RGB8A1UnormSrgb:
    case WGPUTextureFormat_ETC2RGBA8Unorm:
    case WGPUTextureFormat_ETC2RGBA8UnormSrgb:
    case WGPUTextureFormat_EACR11Unorm:
    case WGPUTextureFormat_EACR11Snorm:
    case WGPUTextureFormat_EACRG11Unorm:
    case WGPUTextureFormat_EACRG11Snorm:
        width = 4;
        height = 4;
        break;
    case WGPUTextureFormat_ASTC4x4Unorm:
    case WGPUTextureFormat_ASTC4x4UnormSrgb:
        width = 4;
        height = 4;
        break;
    case WGPUTextureFormat_ASTC5x4Unorm:
    case WGPUTextureFormat_ASTC5x4UnormSrgb:
        width = 5;
        height = 4;
        break;
    case WGPUTextureFormat_ASTC5x5Unorm:
    case WGPUTextureFormat_ASTC5x5UnormSrgb:
        width = 5;
        height = 5;
        break;
    case WGPUTextureFormat_ASTC6x5Unorm:
    case WGPUTextureFormat_ASTC6x5UnormSrgb:
        width = 6;
        height = 5;
        break;
    case WGPUTextureFormat_ASTC6x6Unorm:
    case WGPUTextureFormat_ASTC6x6UnormSrgb:
        width = 6;
        height = 6;
        break;
    case WGPUTextureFormat_ASTC8x5Unorm:
    case WGPUTextureFormat_ASTC8x5UnormSrgb:
        width = 8;
        height = 5;
        break;
    case WGPUTextureFormat_ASTC8x6Unorm:
    case WGPUTextureFormat_ASTC8x6UnormSrgb:
        width = 8;
        height = 6;
        break;
    case WGPUTextureFormat_ASTC8x8Unorm:
    case WGPUTextureFormat_ASTC8x8UnormSrgb:
        width = 8;
        height = 8;
        break;
    case WGPUTextureFormat_ASTC10x5Unorm:
    case WGPUTextureFormat_ASTC10x5UnormSrgb:
        width = 10;
        height = 5;
        break;
    case WGPUTextureFormat_ASTC10x6Unorm:
    case WGPUTextureFormat_ASTC10x6UnormSrgb:
        width = 10;
        height = 6;
        break;
    case WGPUTextureFormat_ASTC10x8Unorm:
    case WGPUTextureFormat_ASTC10x8UnormSrgb:
        width = 10;
        height = 8;
        break;
    case WGPUTextureFormat_ASTC10x10Unorm:
    case WGPUTextureFormat_ASTC10x10UnormSrgb:
        width = 10;
        height = 10;
        break;
    case WGPUTextureFormat_ASTC12x10Unorm:
    case WGPUTextureFormat_ASTC12x10UnormSrgb:
        width = 12;
        height = 10;
        break;
    case WGPUTextureFormat_ASTC12x12Unorm:
    case WGPUTextureFormat_ASTC12x12UnormSrgb:
        width = 12;
        height = 12;
        break;
    default:
        break;
    }
}

inline bool texture_copy_size_is_block_aligned(WGPUTextureFormat format, u32 width, u32 height)
{
    u32 block_width = 1;
    u32 block_height = 1;
    texture_copy_block_dimensions(format, block_width, block_height);
    return width % block_width == 0 && height % block_height == 0;
}

inline bool texture_copy_origin_is_block_aligned(WGPUTextureFormat format, u32 x, u32 y)
{
    u32 block_width = 1;
    u32 block_height = 1;
    texture_copy_block_dimensions(format, block_width, block_height);
    return x % block_width == 0 && y % block_height == 0;
}

inline u32 texture_copy_bytes_per_block(WGPUTextureFormat format, Bindings::GPUTextureAspect aspect = Bindings::GPUTextureAspect::All)
{
    switch (format) {
    case WGPUTextureFormat_Depth24PlusStencil8:
    case WGPUTextureFormat_Depth32FloatStencil8:
        if (aspect == Bindings::GPUTextureAspect::StencilOnly)
            return 1;
        if (format == WGPUTextureFormat_Depth32FloatStencil8 && aspect == Bindings::GPUTextureAspect::DepthOnly)
            return 4;
        return 8;
    case WGPUTextureFormat_R8Unorm:
    case WGPUTextureFormat_R8Snorm:
    case WGPUTextureFormat_R8Uint:
    case WGPUTextureFormat_R8Sint:
    case WGPUTextureFormat_Stencil8:
        return 1;
    case WGPUTextureFormat_R16Unorm:
    case WGPUTextureFormat_R16Snorm:
    case WGPUTextureFormat_R16Uint:
    case WGPUTextureFormat_R16Sint:
    case WGPUTextureFormat_R16Float:
    case WGPUTextureFormat_RG8Unorm:
    case WGPUTextureFormat_RG8Snorm:
    case WGPUTextureFormat_RG8Uint:
    case WGPUTextureFormat_RG8Sint:
    case WGPUTextureFormat_Depth16Unorm:
        return 2;
    case WGPUTextureFormat_RG16Unorm:
    case WGPUTextureFormat_RG16Snorm:
    case WGPUTextureFormat_RG16Uint:
    case WGPUTextureFormat_RG16Sint:
    case WGPUTextureFormat_RG16Float:
    case WGPUTextureFormat_RGBA8Unorm:
    case WGPUTextureFormat_RGBA8UnormSrgb:
    case WGPUTextureFormat_RGBA8Snorm:
    case WGPUTextureFormat_RGBA8Uint:
    case WGPUTextureFormat_RGBA8Sint:
    case WGPUTextureFormat_BGRA8Unorm:
    case WGPUTextureFormat_BGRA8UnormSrgb:
    case WGPUTextureFormat_RGB10A2Uint:
    case WGPUTextureFormat_RGB10A2Unorm:
    case WGPUTextureFormat_RG11B10Ufloat:
    case WGPUTextureFormat_RGB9E5Ufloat:
    case WGPUTextureFormat_R32Uint:
    case WGPUTextureFormat_R32Sint:
    case WGPUTextureFormat_R32Float:
    case WGPUTextureFormat_Depth24Plus:
    case WGPUTextureFormat_Depth32Float:
        return 4;
    case WGPUTextureFormat_RGBA16Unorm:
    case WGPUTextureFormat_RGBA16Snorm:
    case WGPUTextureFormat_RGBA16Uint:
    case WGPUTextureFormat_RGBA16Sint:
    case WGPUTextureFormat_RGBA16Float:
    case WGPUTextureFormat_RG32Uint:
    case WGPUTextureFormat_RG32Sint:
    case WGPUTextureFormat_RG32Float:
        return 8;
    case WGPUTextureFormat_RGBA32Uint:
    case WGPUTextureFormat_RGBA32Sint:
    case WGPUTextureFormat_RGBA32Float:
        return 16;
    case WGPUTextureFormat_BC1RGBAUnorm:
    case WGPUTextureFormat_BC1RGBAUnormSrgb:
    case WGPUTextureFormat_BC4RUnorm:
    case WGPUTextureFormat_BC4RSnorm:
    case WGPUTextureFormat_ETC2RGB8Unorm:
    case WGPUTextureFormat_ETC2RGB8UnormSrgb:
    case WGPUTextureFormat_ETC2RGB8A1Unorm:
    case WGPUTextureFormat_ETC2RGB8A1UnormSrgb:
    case WGPUTextureFormat_EACR11Unorm:
    case WGPUTextureFormat_EACR11Snorm:
        return 8;
    case WGPUTextureFormat_ETC2RGBA8Unorm:
    case WGPUTextureFormat_ETC2RGBA8UnormSrgb:
    case WGPUTextureFormat_EACRG11Unorm:
    case WGPUTextureFormat_EACRG11Snorm:
        return 16;
    default:
        return 16;
    }
}

inline bool texture_copy_layout_is_valid(WGPUTextureFormat format, Optional<u32> bytes_per_row, Optional<u32> rows_per_image, WGPUExtent3D extent, bool require_256_byte_alignment = true, Bindings::GPUTextureAspect aspect = Bindings::GPUTextureAspect::All)
{
    u32 block_width = 1;
    u32 block_height = 1;
    texture_copy_block_dimensions(format, block_width, block_height);
    auto height_in_blocks = (static_cast<u64>(extent.height) + block_height - 1) / block_height;
    auto needs_bytes_per_row = height_in_blocks > 1 || extent.depthOrArrayLayers > 1;
    if (needs_bytes_per_row && !bytes_per_row.has_value())
        return false;
    if (require_256_byte_alignment && bytes_per_row.has_value() && *bytes_per_row % 256 != 0)
        return false;
    auto bytes_in_last_row = ((static_cast<u64>(extent.width) + block_width - 1) / block_width) * texture_copy_bytes_per_block(format, aspect);
    if (bytes_per_row.has_value() && *bytes_per_row < bytes_in_last_row)
        return false;
    if (extent.depthOrArrayLayers > 1 && !rows_per_image.has_value())
        return false;
    if (rows_per_image.has_value() && *rows_per_image < height_in_blocks)
        return false;
    (void)block_width;
    return true;
}

inline u64 texture_copy_required_bytes(WGPUTextureFormat format, Optional<u32> bytes_per_row, Optional<u32> rows_per_image, WGPUExtent3D extent, u64 offset, Bindings::GPUTextureAspect aspect = Bindings::GPUTextureAspect::All)
{
    u32 block_width = 1;
    u32 block_height = 1;
    texture_copy_block_dimensions(format, block_width, block_height);
    auto width_in_blocks = (static_cast<u64>(extent.width) + block_width - 1) / block_width;
    auto height_in_blocks = (static_cast<u64>(extent.height) + block_height - 1) / block_height;
    auto bytes_in_last_row = width_in_blocks * texture_copy_bytes_per_block(format, aspect);
    auto resolved_bytes_per_row = bytes_per_row.value_or(0);
    auto resolved_rows_per_image = rows_per_image.value_or(0);
    auto multiply_saturating = [](u64 a, u64 b) {
        constexpr u64 max_value = ~u64 { 0 };
        if (b && a > max_value / b)
            return max_value;
        return a * b;
    };
    auto add_saturating = [](u64 a, u64 b) {
        constexpr u64 max_value = ~u64 { 0 };
        if (a > max_value - b)
            return max_value;
        return a + b;
    };
    u64 required_bytes = offset;
    if (extent.depthOrArrayLayers > 1) {
        auto bytes_before_last_image = multiply_saturating(resolved_bytes_per_row, resolved_rows_per_image);
        bytes_before_last_image = multiply_saturating(bytes_before_last_image, extent.depthOrArrayLayers - 1);
        required_bytes = add_saturating(required_bytes, bytes_before_last_image);
    }
    if (extent.depthOrArrayLayers > 0) {
        if (height_in_blocks > 1)
            required_bytes = add_saturating(required_bytes, multiply_saturating(resolved_bytes_per_row, height_in_blocks - 1));
        if (height_in_blocks > 0)
            required_bytes = add_saturating(required_bytes, bytes_in_last_row);
    }
    return required_bytes;
}

inline WGPUVertexFormat vertex_format(Utf16String const& string)
{
    WEBGPU_MAP("uint8", WGPUVertexFormat_Uint8)
    WEBGPU_MAP("uint8x2", WGPUVertexFormat_Uint8x2)
    WEBGPU_MAP("uint8x4", WGPUVertexFormat_Uint8x4)
    WEBGPU_MAP("sint8", WGPUVertexFormat_Sint8)
    WEBGPU_MAP("sint8x2", WGPUVertexFormat_Sint8x2)
    WEBGPU_MAP("sint8x4", WGPUVertexFormat_Sint8x4)
    WEBGPU_MAP("unorm8", WGPUVertexFormat_Unorm8)
    WEBGPU_MAP("snorm8", WGPUVertexFormat_Snorm8)
    WEBGPU_MAP("snorm8x2", WGPUVertexFormat_Snorm8x2)
    WEBGPU_MAP("snorm8x4", WGPUVertexFormat_Snorm8x4)
    WEBGPU_MAP("uint16", WGPUVertexFormat_Uint16)
    WEBGPU_MAP("uint16x2", WGPUVertexFormat_Uint16x2)
    WEBGPU_MAP("uint16x4", WGPUVertexFormat_Uint16x4)
    WEBGPU_MAP("sint16", WGPUVertexFormat_Sint16)
    WEBGPU_MAP("sint16x2", WGPUVertexFormat_Sint16x2)
    WEBGPU_MAP("sint16x4", WGPUVertexFormat_Sint16x4)
    WEBGPU_MAP("unorm16", WGPUVertexFormat_Unorm16)
    WEBGPU_MAP("unorm16x2", WGPUVertexFormat_Unorm16x2)
    WEBGPU_MAP("unorm16x4", WGPUVertexFormat_Unorm16x4)
    WEBGPU_MAP("snorm16", WGPUVertexFormat_Snorm16)
    WEBGPU_MAP("snorm16x2", WGPUVertexFormat_Snorm16x2)
    WEBGPU_MAP("snorm16x4", WGPUVertexFormat_Snorm16x4)
    WEBGPU_MAP("float32", WGPUVertexFormat_Float32)
    WEBGPU_MAP("float32x2", WGPUVertexFormat_Float32x2)
    WEBGPU_MAP("float32x3", WGPUVertexFormat_Float32x3)
    WEBGPU_MAP("float32x4", WGPUVertexFormat_Float32x4)
    WEBGPU_MAP("uint32", WGPUVertexFormat_Uint32)
    WEBGPU_MAP("uint32x2", WGPUVertexFormat_Uint32x2)
    WEBGPU_MAP("uint32x3", WGPUVertexFormat_Uint32x3)
    WEBGPU_MAP("uint32x4", WGPUVertexFormat_Uint32x4)
    WEBGPU_MAP("sint32", WGPUVertexFormat_Sint32)
    WEBGPU_MAP("unorm8x2", WGPUVertexFormat_Unorm8x2)
    WEBGPU_MAP("unorm8x4", WGPUVertexFormat_Unorm8x4)
    return WGPUVertexFormat_Float32x4;
}

inline WGPUPrimitiveTopology primitive_topology(Utf16String const& string)
{
    WEBGPU_MAP("point-list", WGPUPrimitiveTopology_PointList)
    WEBGPU_MAP("line-list", WGPUPrimitiveTopology_LineList)
    WEBGPU_MAP("line-strip", WGPUPrimitiveTopology_LineStrip)
    WEBGPU_MAP("triangle-strip", WGPUPrimitiveTopology_TriangleStrip)
    return WGPUPrimitiveTopology_TriangleList;
}

inline WGPUIndexFormat index_format(Utf16String const& string)
{
    WEBGPU_MAP("uint32", WGPUIndexFormat_Uint32)
    return WGPUIndexFormat_Uint16;
}

inline WGPUCompareFunction compare_function(Utf16String const& string)
{
    WEBGPU_MAP("never", WGPUCompareFunction_Never)
    WEBGPU_MAP("less", WGPUCompareFunction_Less)
    WEBGPU_MAP("equal", WGPUCompareFunction_Equal)
    WEBGPU_MAP("less-equal", WGPUCompareFunction_LessEqual)
    WEBGPU_MAP("greater", WGPUCompareFunction_Greater)
    WEBGPU_MAP("not-equal", WGPUCompareFunction_NotEqual)
    WEBGPU_MAP("greater-equal", WGPUCompareFunction_GreaterEqual)
    return WGPUCompareFunction_Always;
}

inline WGPUBlendFactor blend_factor(Utf16String const& string)
{
    WEBGPU_MAP("zero", WGPUBlendFactor_Zero)
    WEBGPU_MAP("src", WGPUBlendFactor_Src)
    WEBGPU_MAP("one-minus-src", WGPUBlendFactor_OneMinusSrc)
    WEBGPU_MAP("src-alpha", WGPUBlendFactor_SrcAlpha)
    WEBGPU_MAP("one-minus-src-alpha", WGPUBlendFactor_OneMinusSrcAlpha)
    WEBGPU_MAP("dst", WGPUBlendFactor_Dst)
    WEBGPU_MAP("one-minus-dst", WGPUBlendFactor_OneMinusDst)
    WEBGPU_MAP("dst-alpha", WGPUBlendFactor_DstAlpha)
    WEBGPU_MAP("one-minus-dst-alpha", WGPUBlendFactor_OneMinusDstAlpha)
    return WGPUBlendFactor_One;
}

inline WGPUBlendOperation blend_operation(Utf16String const& string)
{
    WEBGPU_MAP("subtract", WGPUBlendOperation_Subtract)
    WEBGPU_MAP("reverse-subtract", WGPUBlendOperation_ReverseSubtract)
    WEBGPU_MAP("min", WGPUBlendOperation_Min)
    WEBGPU_MAP("max", WGPUBlendOperation_Max)
    return WGPUBlendOperation_Add;
}

#undef WEBGPU_MAP

}
