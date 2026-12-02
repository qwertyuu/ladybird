/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUComputePipeline.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUComputePipeline);

GC::Ref<GPUComputePipeline> GPUComputePipeline::create(WGPUComputePipeline handle)
{
    return GC::Heap::the().allocate<GPUComputePipeline>(handle);
}

GPUComputePipeline::~GPUComputePipeline()
{
    if (m_handle)
        wgpuComputePipelineRelease(m_handle);
}

// https://www.w3.org/TR/webgpu/#dom-gpupipelinebase-getbindgrouplayout
GC::Ref<GPUBindGroupLayout> GPUComputePipeline::get_bind_group_layout(u32 index)
{
    // Invalid pipelines are still WebGPU objects. Do not pass their null native
    // handles through wgpu-native's FFI, which treats a null handle as a bug.
    if (!m_handle)
        return GPUBindGroupLayout::create(nullptr);
    return GPUBindGroupLayout::create(wgpuComputePipelineGetBindGroupLayout(m_handle, index));
}

}
