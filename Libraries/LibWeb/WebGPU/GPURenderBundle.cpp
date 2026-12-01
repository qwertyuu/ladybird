/* SPDX-License-Identifier: BSD-2-Clause */
#include <LibWeb/WebGPU/GPURenderBundle.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPURenderBundle);

GC::Ref<GPURenderBundle> GPURenderBundle::create(WGPURenderBundle handle, Vector<GC::Ptr<GPUBuffer>> buffers, Vector<GC::Ptr<GPUTexture>> textures, Vector<GC::Ptr<GPUTextureView>> texture_views)
{
    return GC::Heap::the().allocate<GPURenderBundle>(handle, move(buffers), move(textures), move(texture_views));
}

GPURenderBundle::~GPURenderBundle()
{
    if (m_handle)
        wgpuRenderBundleRelease(m_handle);
}

void GPURenderBundle::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    for (auto& buffer : m_buffers)
        visitor.visit(buffer);
    for (auto& texture : m_textures)
        visitor.visit(texture);
    for (auto& view : m_texture_views)
        visitor.visit(view);
}

}
