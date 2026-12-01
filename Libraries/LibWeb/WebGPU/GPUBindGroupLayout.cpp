/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUBindGroupLayout.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUBindGroupLayout);

GC::Ref<GPUBindGroupLayout> GPUBindGroupLayout::create(WGPUBindGroupLayout handle, Vector<u32> external_texture_bindings, Vector<u32> storage_texture_bindings, Vector<u32> writable_storage_texture_bindings)
{
    return GC::Heap::the().allocate<GPUBindGroupLayout>(handle, move(external_texture_bindings), move(storage_texture_bindings), move(writable_storage_texture_bindings));
}

GPUBindGroupLayout::~GPUBindGroupLayout()
{
    if (m_handle)
        wgpuBindGroupLayoutRelease(m_handle);
}

}
