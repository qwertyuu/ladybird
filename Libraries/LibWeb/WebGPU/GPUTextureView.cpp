/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUTextureView.h>
#include <LibWeb/WebGPU/GPUTexture.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUTextureView);

GC::Ref<GPUTextureView> GPUTextureView::create(WGPUTextureView handle, u32 mip_level_count, u32 sample_count, Utf16String format, Utf16String dimension, bool from_destroyed_texture, GC::Ptr<GPUTexture> texture)
{
    return GC::Heap::the().allocate<GPUTextureView>(handle, mip_level_count, sample_count, move(format), move(dimension), from_destroyed_texture, texture);
}

bool GPUTextureView::is_from_destroyed_texture() const
{
    return m_from_destroyed_texture || (m_texture && m_texture->is_destroyed());
}

void GPUTextureView::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_texture);
}

GPUTextureView::~GPUTextureView()
{
    if (m_handle)
        wgpuTextureViewRelease(m_handle);
}

}
