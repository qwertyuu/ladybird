/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibJS/Runtime/Object.h>
#include <LibJS/Runtime/PrimitiveString.h>
#include <LibJS/Runtime/VM.h>
#include <LibJS/Runtime/Realm.h>
#include <LibJS/Runtime/Set.h>
#include <webgpu/webgpu.h>

namespace Web::WebGPU {

// No optional features are enabled on devices yet; only the core feature level is advertised.
inline GC::Ref<JS::Object> make_supported_features(JS::Realm& realm, WGPUAdapter adapter)
{
    auto set = JS::Set::create(realm);
    set->set_add(JS::PrimitiveString::create(realm.vm(), "core-features-and-limits"_utf16));
    if (wgpuAdapterHasFeature(adapter, WGPUFeatureName_TimestampQuery))
        set->set_add(JS::PrimitiveString::create(realm.vm(), "timestamp-query"_utf16));
    if (wgpuAdapterHasFeature(adapter, WGPUFeatureName_PrimitiveIndex))
        set->set_add(JS::PrimitiveString::create(realm.vm(), "primitive-index"_utf16));
    return set;
}

inline GC::Ref<JS::Object> make_supported_features(JS::Realm& realm, WGPUDevice device)
{
    auto set = JS::Set::create(realm);
    set->set_add(JS::PrimitiveString::create(realm.vm(), "core-features-and-limits"_utf16));
    if (wgpuDeviceHasFeature(device, WGPUFeatureName_TimestampQuery))
        set->set_add(JS::PrimitiveString::create(realm.vm(), "timestamp-query"_utf16));
    if (wgpuDeviceHasFeature(device, WGPUFeatureName_PrimitiveIndex))
        set->set_add(JS::PrimitiveString::create(realm.vm(), "primitive-index"_utf16));
    return set;
}

inline GC::Ref<JS::Object> make_supported_limits(JS::Realm& realm, WGPULimits const& limits)
{
    auto object = JS::Object::create(realm, realm.intrinsics().object_prototype());
    object->define_direct_property("maxTextureDimension1D"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureDimension1D)), JS::default_attributes);
    object->define_direct_property("maxTextureDimension2D"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureDimension2D)), JS::default_attributes);
    object->define_direct_property("maxTextureDimension3D"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureDimension3D)), JS::default_attributes);
    object->define_direct_property("maxTextureArrayLayers"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxTextureArrayLayers)), JS::default_attributes);
    object->define_direct_property("maxBindGroups"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxBindGroups)), JS::default_attributes);
    object->define_direct_property("maxBindGroupsPlusVertexBuffers"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxBindGroupsPlusVertexBuffers)), JS::default_attributes);
    object->define_direct_property("maxBindingsPerBindGroup"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxBindingsPerBindGroup)), JS::default_attributes);
    object->define_direct_property("maxDynamicUniformBuffersPerPipelineLayout"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxDynamicUniformBuffersPerPipelineLayout)), JS::default_attributes);
    object->define_direct_property("maxDynamicStorageBuffersPerPipelineLayout"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxDynamicStorageBuffersPerPipelineLayout)), JS::default_attributes);
    object->define_direct_property("maxSampledTexturesPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxSampledTexturesPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxSamplersPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxSamplersPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageBuffersPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageBuffersPerShaderStage)), JS::default_attributes);
    object->define_direct_property("maxStorageTexturesPerShaderStage"_utf16_fly_string, JS::Value(static_cast<double>(limits.maxStorageTexturesPerShaderStage)), JS::default_attributes);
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
