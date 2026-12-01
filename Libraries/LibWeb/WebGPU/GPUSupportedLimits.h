/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWeb/Bindings/GPUSupportedLimits.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <webgpu/webgpu.h>

namespace Web::WebGPU {

class GPUSupportedLimits final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUSupportedLimits, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUSupportedLimits);

public:
    static GC::Ref<GPUSupportedLimits> create(WGPULimits);

#define LIMIT_U32(method, member) u32 method() const { return m_limits.member; }
#define LIMIT_U64(method, member) u64 method() const { return m_limits.member; }
    LIMIT_U32(max_texture_dimension1d, maxTextureDimension1D)
    LIMIT_U32(max_texture_dimension2d, maxTextureDimension2D)
    LIMIT_U32(max_texture_dimension3d, maxTextureDimension3D)
    LIMIT_U32(max_texture_array_layers, maxTextureArrayLayers)
    LIMIT_U32(max_bind_groups, maxBindGroups)
    LIMIT_U32(max_bind_groups_plus_vertex_buffers, maxBindGroupsPlusVertexBuffers)
    LIMIT_U32(max_bindings_per_bind_group, maxBindingsPerBindGroup)
    LIMIT_U32(max_dynamic_uniform_buffers_per_pipeline_layout, maxDynamicUniformBuffersPerPipelineLayout)
    LIMIT_U32(max_dynamic_storage_buffers_per_pipeline_layout, maxDynamicStorageBuffersPerPipelineLayout)
    LIMIT_U32(max_sampled_textures_per_shader_stage, maxSampledTexturesPerShaderStage)
    LIMIT_U32(max_samplers_per_shader_stage, maxSamplersPerShaderStage)
    LIMIT_U32(max_storage_buffers_per_shader_stage, maxStorageBuffersPerShaderStage)
    u32 max_storage_buffers_in_vertex_stage() const { return m_limits.maxStorageBuffersPerShaderStage; }
    u32 max_storage_buffers_in_fragment_stage() const { return m_limits.maxStorageBuffersPerShaderStage; }
    LIMIT_U32(max_storage_textures_per_shader_stage, maxStorageTexturesPerShaderStage)
    u32 max_storage_textures_in_vertex_stage() const { return m_limits.maxStorageTexturesPerShaderStage; }
    u32 max_storage_textures_in_fragment_stage() const { return m_limits.maxStorageTexturesPerShaderStage; }
    LIMIT_U32(max_uniform_buffers_per_shader_stage, maxUniformBuffersPerShaderStage)
    LIMIT_U64(max_uniform_buffer_binding_size, maxUniformBufferBindingSize)
    LIMIT_U64(max_storage_buffer_binding_size, maxStorageBufferBindingSize)
    LIMIT_U32(min_uniform_buffer_offset_alignment, minUniformBufferOffsetAlignment)
    LIMIT_U32(min_storage_buffer_offset_alignment, minStorageBufferOffsetAlignment)
    LIMIT_U32(max_vertex_buffers, maxVertexBuffers)
    LIMIT_U64(max_buffer_size, maxBufferSize)
    LIMIT_U32(max_vertex_attributes, maxVertexAttributes)
    LIMIT_U32(max_vertex_buffer_array_stride, maxVertexBufferArrayStride)
    LIMIT_U32(max_inter_stage_shader_variables, maxInterStageShaderVariables)
    LIMIT_U32(max_color_attachments, maxColorAttachments)
    LIMIT_U32(max_color_attachment_bytes_per_sample, maxColorAttachmentBytesPerSample)
    LIMIT_U32(max_compute_workgroup_storage_size, maxComputeWorkgroupStorageSize)
    LIMIT_U32(max_compute_invocations_per_workgroup, maxComputeInvocationsPerWorkgroup)
    LIMIT_U32(max_compute_workgroup_size_x, maxComputeWorkgroupSizeX)
    LIMIT_U32(max_compute_workgroup_size_y, maxComputeWorkgroupSizeY)
    LIMIT_U32(max_compute_workgroup_size_z, maxComputeWorkgroupSizeZ)
    LIMIT_U32(max_compute_workgroups_per_dimension, maxComputeWorkgroupsPerDimension)
    u32 max_immediate_size() const { return max<u32>(m_limits.maxImmediateSize, 64); }
#undef LIMIT_U32
#undef LIMIT_U64

private:
    explicit GPUSupportedLimits(WGPULimits limits)
        : m_limits(limits)
    {
    }

    WGPULimits m_limits;
};

}
