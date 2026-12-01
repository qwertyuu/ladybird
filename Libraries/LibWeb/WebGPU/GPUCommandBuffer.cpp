/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUCommandBuffer.h>
#include <LibWeb/WebGPU/GPUDevice.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUCommandBuffer);

GC::Ref<GPUCommandBuffer> GPUCommandBuffer::create(WGPUCommandBuffer handle, GPUDevice& device, Vector<GC::Ptr<GPUTextureView>> views, Vector<GC::Ptr<GPUTexture>> textures, Vector<GC::Ptr<GPUBuffer>> buffers)
{
    return GC::Heap::the().allocate<GPUCommandBuffer>(handle, device, move(views), move(textures), move(buffers));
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
    for (auto const& buffer : m_buffers) {
        if (buffer && (buffer->is_destroyed() || buffer->is_mapped_or_pending()))
            return true;
    }
    return false;
}

void GPUCommandBuffer::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_device);
    for (auto& view : m_views)
        visitor.visit(view);
    for (auto& texture : m_textures)
        visitor.visit(texture);
    for (auto& buffer : m_buffers)
        visitor.visit(buffer);
}

}
