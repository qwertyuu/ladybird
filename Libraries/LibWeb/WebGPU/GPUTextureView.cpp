/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUTextureView);

GC::Ref<GPUTextureView> GPUTextureView::create(WGPUTextureView handle, u32 mip_level_count, u32 sample_count, Utf16String format, Utf16String dimension, bool from_destroyed_texture)
{
    return GC::Heap::the().allocate<GPUTextureView>(handle, mip_level_count, sample_count, move(format), move(dimension), from_destroyed_texture);
}

GPUTextureView::~GPUTextureView()
{
    if (m_handle)
        wgpuTextureViewRelease(m_handle);
}

}
