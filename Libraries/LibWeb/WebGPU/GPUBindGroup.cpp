/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUBindGroup.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUBindGroup);

GC::Ref<GPUBindGroup> GPUBindGroup::create(WGPUBindGroup handle, Vector<GC::Ptr<GPUBuffer>> buffers, Vector<GC::Ptr<GPUTexture>> textures, Vector<GC::Ptr<GPUTextureView>> texture_views, Vector<GC::Ptr<GPUTextureView>> writable_texture_views)
{
    return GC::Heap::the().allocate<GPUBindGroup>(handle, move(buffers), move(textures), move(texture_views), move(writable_texture_views));
}

GPUBindGroup::~GPUBindGroup()
{
    if (m_handle)
        wgpuBindGroupRelease(m_handle);
}

void GPUBindGroup::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    for (auto& buffer : m_buffers)
        visitor.visit(buffer);
    for (auto& texture : m_textures)
        visitor.visit(texture);
    for (auto& texture_view : m_texture_views)
        visitor.visit(texture_view);
    for (auto& texture_view : m_writable_texture_views)
        visitor.visit(texture_view);
}

}
