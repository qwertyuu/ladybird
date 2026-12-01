/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUTexture.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

// https://www.w3.org/TR/webgpu/#gputexture
class GPUTexture final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUTexture, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUTexture);

public:
    static GC::Ref<GPUTexture> create(WGPUTexture);
    virtual ~GPUTexture() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    u32 width() const { return wgpuTextureGetWidth(m_handle); }
    u32 height() const { return wgpuTextureGetHeight(m_handle); }
    u32 depth_or_array_layers() const { return wgpuTextureGetDepthOrArrayLayers(m_handle); }
    u32 mip_level_count() const { return wgpuTextureGetMipLevelCount(m_handle); }
    u32 sample_count() const { return wgpuTextureGetSampleCount(m_handle); }
    u32 usage() const { return wgpuTextureGetUsage(m_handle); }
    Utf16String dimension() const;
    Utf16String format() const;
    GC::Ref<GPUTextureView> create_view(Bindings::GPUTextureViewDescriptor const&);
    void destroy()
    {
        if (m_handle)
            wgpuTextureDestroy(m_handle);
    }

    WGPUTexture handle() const { return m_handle; }

private:
    explicit GPUTexture(WGPUTexture handle)
        : m_handle(handle)
    {
    }

    WGPUTexture m_handle { nullptr };
    Utf16String m_label;
};

}
