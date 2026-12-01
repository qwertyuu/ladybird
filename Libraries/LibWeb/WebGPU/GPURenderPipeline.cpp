/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPURenderPipeline.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPURenderPipeline);

GC::Ref<GPURenderPipeline> GPURenderPipeline::create(WGPURenderPipeline handle, bool writes_depth, bool writes_stencil, Vector<WGPUTextureFormat> color_formats, WGPUTextureFormat depth_stencil_format, u32 sample_count)
{
    return GC::Heap::the().allocate<GPURenderPipeline>(handle, writes_depth, writes_stencil, move(color_formats), depth_stencil_format, sample_count);
}

GPURenderPipeline::~GPURenderPipeline()
{
    if (m_handle)
        wgpuRenderPipelineRelease(m_handle);
}

GC::Ref<GPUBindGroupLayout> GPURenderPipeline::get_bind_group_layout(u32 index)
{
    return GPUBindGroupLayout::create(wgpuRenderPipelineGetBindGroupLayout(m_handle, index));
}

}
