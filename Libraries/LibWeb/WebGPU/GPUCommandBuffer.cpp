/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUCommandBuffer.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUCommandBuffer);

GC::Ref<GPUCommandBuffer> GPUCommandBuffer::create(WGPUCommandBuffer handle, Vector<GC::Ptr<GPUTextureView>> views, Vector<GC::Ptr<GPUTexture>> textures)
{
    return GC::Heap::the().allocate<GPUCommandBuffer>(handle, move(views), move(textures));
}

GPUCommandBuffer::~GPUCommandBuffer()
{
    if (m_handle)
        wgpuCommandBufferRelease(m_handle);
}

bool GPUCommandBuffer::has_destroyed_attachments() const
{
    for (auto const& view : m_views) {
        if (view && view->is_from_destroyed_texture())
            return true;
    }
    for (auto const& texture : m_textures) {
        if (texture && texture->is_destroyed())
            return true;
    }
    return false;
}

void GPUCommandBuffer::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    for (auto& view : m_views)
        visitor.visit(view);
    for (auto& texture : m_textures)
        visitor.visit(texture);
}

}
