/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUTextureView);

GC::Ref<GPUTextureView> GPUTextureView::create(WGPUTextureView handle, u32 mip_level_count, u32 sample_count, Utf16String format, Utf16String dimension, bool from_destroyed_texture, GC::Ptr<GPUTexture> texture, u32 base_mip_level, u32 base_array_layer, u32 array_layer_count, Utf16String aspect, u32 usage)
{
    return GC::Heap::the().allocate<GPUTextureView>(handle, mip_level_count, sample_count, move(format), move(dimension), from_destroyed_texture, texture, base_mip_level, base_array_layer, array_layer_count, move(aspect), usage);
}

bool GPUTextureView::is_from_destroyed_texture() const
{
    return m_from_destroyed_texture || (m_texture && m_texture->is_destroyed());
}

u32 GPUTextureView::usage() const
{
    return m_usage ? m_usage : (m_texture ? m_texture->usage() : 0);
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
