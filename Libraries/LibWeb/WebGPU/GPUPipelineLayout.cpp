/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUPipelineLayout.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUPipelineLayout);

GC::Ref<GPUPipelineLayout> GPUPipelineLayout::create(WGPUPipelineLayout handle, u32 immediate_size)
{
    return GC::Heap::the().allocate<GPUPipelineLayout>(handle, immediate_size);
}

GPUPipelineLayout::~GPUPipelineLayout()
{
    if (m_handle)
        wgpuPipelineLayoutRelease(m_handle);
}

}
