/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibJS/Runtime/Object.h>
#include <LibJS/Runtime/PrimitiveString.h>
#include <LibJS/Runtime/Realm.h>
#include <LibJS/Runtime/Set.h>
#include <LibJS/Runtime/VM.h>
#include <webgpu/webgpu.h>

namespace Web::WebGPU {

struct WebGPUFeature {
    StringView name;
    WGPUFeatureName backend_name;
};

inline constexpr WebGPUFeature webgpu_features[] = {
    { "depth-clip-control"sv, WGPUFeatureName_DepthClipControl },
    { "depth32float-stencil8"sv, WGPUFeatureName_Depth32FloatStencil8 },
    { "texture-compression-bc"sv, WGPUFeatureName_TextureCompressionBC },
    { "texture-compression-bc-sliced-3d"sv, WGPUFeatureName_TextureCompressionBCSliced3D },
    { "texture-compression-etc2"sv, WGPUFeatureName_TextureCompressionETC2 },
    { "texture-compression-astc"sv, WGPUFeatureName_TextureCompressionASTC },
    { "texture-compression-astc-sliced-3d"sv, WGPUFeatureName_TextureCompressionASTCSliced3D },
    { "timestamp-query"sv, WGPUFeatureName_TimestampQuery },
    { "indirect-first-instance"sv, WGPUFeatureName_IndirectFirstInstance },
    { "shader-f16"sv, WGPUFeatureName_ShaderF16 },
    { "rg11b10ufloat-renderable"sv, WGPUFeatureName_RG11B10UfloatRenderable },
    { "bgra8unorm-storage"sv, WGPUFeatureName_BGRA8UnormStorage },
    { "float32-filterable"sv, WGPUFeatureName_Float32Filterable },
    { "float32-blendable"sv, WGPUFeatureName_Float32Blendable },
    { "clip-distances"sv, WGPUFeatureName_ClipDistances },
    { "dual-source-blending"sv, WGPUFeatureName_DualSourceBlending },
    { "subgroups"sv, WGPUFeatureName_Subgroups },
    { "texture-formats-tier1"sv, WGPUFeatureName_TextureFormatsTier1 },
    { "texture-formats-tier2"sv, WGPUFeatureName_TextureFormatsTier2 },
    { "primitive-index"sv, WGPUFeatureName_PrimitiveIndex },
    { "texture-component-swizzle"sv, WGPUFeatureName_TextureComponentSwizzle },
};

inline Optional<WGPUFeatureName> backend_feature_name(Utf16String const& name)
{
    auto utf8_name = name.to_utf8();
    for (auto const& feature : webgpu_features) {
        if (utf8_name.bytes_as_string_view() == feature.name)
            return feature.backend_name;
    }
    return {};
}

// The core feature level is always enabled. Optional features are exposed only
// when the native adapter or device reports support for them.
inline GC::Ref<JS::Object> make_supported_features(JS::Realm& realm, WGPUAdapter adapter)
{
    auto set = JS::Set::create(realm);
    set->set_add(JS::PrimitiveString::create(realm.vm(), "core-features-and-limits"_utf16));
    for (auto const& feature : webgpu_features) {
        if (wgpuAdapterHasFeature(adapter, feature.backend_name))
            set->set_add(JS::PrimitiveString::create(realm.vm(), Utf16String::from_utf8(feature.name)));
    }
    return set;
}

inline GC::Ref<JS::Object> make_supported_features(JS::Realm& realm, WGPUDevice device)
{
    auto set = JS::Set::create(realm);
    set->set_add(JS::PrimitiveString::create(realm.vm(), "core-features-and-limits"_utf16));
    for (auto const& feature : webgpu_features) {
        if (wgpuDeviceHasFeature(device, feature.backend_name))
            set->set_add(JS::PrimitiveString::create(realm.vm(), Utf16String::from_utf8(feature.name)));
    }
    return set;
}

inline GC::Ref<JS::Object> make_supported_limits(JS::Realm& realm, WGPULimits const& raw_limits)
{
    auto limits = raw_limits;
#define GPU_LIMIT_U32_DEFAULT(name, default_value) \
    if (limits.name == WGPU_LIMIT_U32_UNDEFINED)   \
        limits.name = default_value;
#define GPU_LIMIT_U64_DEFAULT(name, default_value) \
    if (limits.name == WGPU_LIMIT_U64_UNDEFINED)   \
        limits.name = default_value;
    GPU_LIMIT_U32_DEFAULT(maxTextureDimension1D, 8192)
    GPU_LIMIT_U32_DEFAULT(maxTextureDimension2D, 8192)
    GPU_LIMIT_U32_DEFAULT(maxTextureDimension3D, 2048)
    GPU_LIMIT_U32_DEFAULT(maxTextureArrayLayers, 256)
    GPU_LIMIT_U32_DEFAULT(maxBindGroups, 4)
    GPU_LIMIT_U32_DEFAULT(maxBindGroupsPlusVertexBuffers, 24)
    GPU_LIMIT_U32_DEFAULT(maxBindingsPerBindGroup, 1000)
    GPU_LIMIT_U32_DEFAULT(maxDynamicUniformBuffersPerPipelineLayout, 8)
    GPU_LIMIT_U32_DEFAULT(maxDynamicStorageBuffersPerPipelineLayout, 4)
    GPU_LIMIT_U32_DEFAULT(maxSampledTexturesPerShaderStage, 16)
    GPU_LIMIT_U32_DEFAULT(maxSamplersPerShaderStage, 16)
    GPU_LIMIT_U32_DEFAULT(maxStorageBuffersPerShaderStage, 8)
    GPU_LIMIT_U32_DEFAULT(maxStorageTexturesPerShaderStage, 4)
    GPU_LIMIT_U32_DEFAULT(maxUniformBuffersPerShaderStage, 12)
    // The WebGPU specification fixes these resource limits. Some native
    // adapters expose larger descriptor counts than WebGPU permits.
    limits.maxSampledTexturesPerShaderStage = min<u32>(limits.maxSampledTexturesPerShaderStage, 16);
    limits.maxSamplersPerShaderStage = min<u32>(limits.maxSamplersPerShaderStage, 16);
    limits.maxStorageBuffersPerShaderStage = min<u32>(limits.maxStorageBuffersPerShaderStage, 8);
    limits.maxStorageTexturesPerShaderStage = min<u32>(limits.maxStorageTexturesPerShaderStage, 4);
    limits.maxUniformBuffersPerShaderStage = min<u32>(limits.maxUniformBuffersPerShaderStage, 12);
    GPU_LIMIT_U64_DEFAULT(maxUniformBufferBindingSize, 65536)
    GPU_LIMIT_U64_DEFAULT(maxStorageBufferBindingSize, 134217728)
    GPU_LIMIT_U32_DEFAULT(minUniformBufferOffsetAlignment, 256)
    GPU_LIMIT_U32_DEFAULT(minStorageBufferOffsetAlignment, 256)
    GPU_LIMIT_U32_DEFAULT(maxVertexBuffers, 8)
    GPU_LIMIT_U64_DEFAULT(maxBufferSize, 268435456)
    // wgpu-native can advertise a 1 TiB maxBufferSize on adapters where it
    // fails buffer creation at that limit with a validation error. Expose and
    // request the WebGPU default instead, which the backend can reliably honor.
    limits.maxBufferSize = min<u64>(limits.maxBufferSize, 268435456);
    // Keep storage binding ranges within the default-sized buffer this backend
    // can create reliably, even when it advertises larger adapter limits.
    limits.maxStorageBufferBindingSize = min<u64>(limits.maxStorageBufferBindingSize, 134217728);
    GPU_LIMIT_U32_DEFAULT(maxVertexAttributes, 16)
    GPU_LIMIT_U32_DEFAULT(maxVertexBufferArrayStride, 2048)
    GPU_LIMIT_U32_DEFAULT(maxInterStageShaderVariables, 16)
    GPU_LIMIT_U32_DEFAULT(maxColorAttachments, 8)
    GPU_LIMIT_U32_DEFAULT(maxColorAttachmentBytesPerSample, 32)
    GPU_LIMIT_U32_DEFAULT(maxComputeWorkgroupStorageSize, 16384)
    GPU_LIMIT_U32_DEFAULT(maxComputeInvocationsPerWorkgroup, 256)
    GPU_LIMIT_U32_DEFAULT(maxComputeWorkgroupSizeX, 256)
    GPU_LIMIT_U32_DEFAULT(maxComputeWorkgroupSizeY, 256)
    GPU_LIMIT_U32_DEFAULT(maxComputeWorkgroupSizeZ, 64)
    GPU_LIMIT_U32_DEFAULT(maxComputeWorkgroupsPerDimension, 65535)
    GPU_LIMIT_U32_DEFAULT(maxImmediateSize, 64)
#undef GPU_LIMIT_U32_DEFAULT
#undef GPU_LIMIT_U64_DEFAULT

    auto object = JS::Object::create(realm, realm.intrinsics().object_prototype());
    object->define_direct_property("maxTextureDimension1D"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureDimension1D)), JS::default_attributes);
    object->define_direct_property("maxTextureDimension2D"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureDimension2D)), JS::default_attributes);
    object->define_direct_property("maxTextureDimension3D"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureDimension3D)), JS::default_attributes);
    object->define_direct_property("maxTextureArrayLayers"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureArrayLayers)), JS::default_attributes);
    object->define_direct_property("maxBindGroups"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxBindGroups)), JS::default_attributes);
    object->define_direct_property("maxBindGroupsPlusVertexBuffers"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxBindGroupsPlusVertexBuffers)), JS::default_attributes);
    // The WebGPU default guarantees at least 64 bytes, even when the native
    // backend reports zero for this newer limit.
    object->define_direct_property("maxImmediateSize"_utf16_fly_string, JS::Value(static_cast<double>(max<u32>(limits.maxImmediateSize, 64))), JS::default_attributes);
    object->define_direct_property("maxBindingsPerBindGroup"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxBindingsPerBindGroup)), JS::default_attributes);
    object->define_direct_property("maxDynamicUniformBuffersPerPipelineLayout"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxDynamicUniformBuffersPerPipelineLayout)), JS::default_attributes);
    object->define_direct_property("maxDynamicStorageBuffersPerPipelineLayout"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxDynamicStorageBuffersPerPipelineLayout)), JS::default_attributes);
    object->define_direct_property("maxSampledTexturesPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxSampledTexturesPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxSamplersPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxSamplersPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageBuffersPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageBuffersPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageBuffersInVertexStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageBuffersPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageBuffersInFragmentStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageBuffersPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageTexturesPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageTexturesPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageTexturesInVertexStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageTexturesPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageTexturesInFragmentStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageTexturesPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxUniformBuffersPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxUniformBuffersPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxUniformBufferBindingSize"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxUniformBufferBindingSize)), JS::default_attributes);
    object->define_direct_property("maxStorageBufferBindingSize"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageBufferBindingSize)), JS::default_attributes);
    object->define_direct_property("minUniformBufferOffsetAlignment"_utf16_fly_string, JS::Value(static_cast<double>(limits.minUniformBufferOffsetAlignment)), JS::default_attributes);
    object->define_direct_property("minStorageBufferOffsetAlignment"_utf16_fly_string, JS::Value(static_cast<double>(limits.minStorageBufferOffsetAlignment)), JS::default_attributes);
    object->define_direct_property("maxVertexBuffers"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxVertexBuffers)), JS::default_attributes);
    object->define_direct_property("maxBufferSize"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxBufferSize)), JS::default_attributes);
    object->define_direct_property("maxVertexAttributes"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxVertexAttributes)), JS::default_attributes);
    object->define_direct_property("maxVertexBufferArrayStride"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxVertexBufferArrayStride)), JS::default_attributes);
    object->define_direct_property("maxInterStageShaderVariables"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxInterStageShaderVariables)), JS::default_attributes);
    object->define_direct_property("maxColorAttachments"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxColorAttachments)), JS::default_attributes);
    object->define_direct_property("maxColorAttachmentBytesPerSample"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxColorAttachmentBytesPerSample)), JS::default_attributes);
    object->define_direct_property("maxComputeWorkgroupStorageSize"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxComputeWorkgroupStorageSize)), JS::default_attributes);
    object->define_direct_property("maxComputeInvocationsPerWorkgroup"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxComputeInvocationsPerWorkgroup)), JS::default_attributes);
    object->define_direct_property("maxComputeWorkgroupSizeX"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxComputeWorkgroupSizeX)), JS::default_attributes);
    object->define_direct_property("maxComputeWorkgroupSizeY"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxComputeWorkgroupSizeY)), JS::default_attributes);
    object->define_direct_property("maxComputeWorkgroupSizeZ"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxComputeWorkgroupSizeZ)), JS::default_attributes);
    object->define_direct_property("maxComputeWorkgroupsPerDimension"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxComputeWorkgroupsPerDimension)), JS::default_attributes);
    return object;
}

}
