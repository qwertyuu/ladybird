/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUTexture.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibGC/Ptr.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

class GPUDevice;

// https://www.w3.org/TR/webgpu/#gputexture
class GPUTexture final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUTexture, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUTexture);

public:
    static GC::Ref<GPUTexture> create(WGPUTexture, u32 usage = 0, GC::Ptr<GPUDevice> device = {}, WGPUTextureFormat format = WGPUTextureFormat_Undefined);
    virtual ~GPUTexture() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    u32 width() const { return wgpuTextureGetWidth(m_handle); }
    u32 height() const { return wgpuTextureGetHeight(m_handle); }
    u32 depth_or_array_layers() const { return wgpuTextureGetDepthOrArrayLayers(m_handle); }
    u32 mip_level_count() const { return wgpuTextureGetMipLevelCount(m_handle); }
    u32 sample_count() const { return wgpuTextureGetSampleCount(m_handle); }
    u32 usage() const { return m_usage; }
    bool is_destroyed() const { return m_destroyed; }
    Utf16String dimension() const;
    Utf16String format() const;
    WGPUTextureFormat native_format() const { return m_format; }
    bool is_valid_copy_region(u32 mip_level, WGPUOrigin3D origin, WGPUExtent3D extent, u32 required_usage) const;
    GC::Ref<GPUTextureView> create_view(Bindings::GPUTextureViewDescriptor const&);
    void destroy()
    {
        if (m_handle && !m_destroyed) {
            wgpuTextureDestroy(m_handle);
            m_destroyed = true;
        }
    }

    WGPUTexture handle() const { return m_handle; }
    GPUDevice const* device() const { return m_device.ptr(); }

private:
    explicit GPUTexture(WGPUTexture handle, u32 usage, GC::Ptr<GPUDevice> device, WGPUTextureFormat format)
        : m_handle(handle)
        , m_usage(usage)
        , m_device(device)
        , m_format(format == WGPUTextureFormat_Undefined && handle ? wgpuTextureGetFormat(handle) : format)
    {
    }

    WGPUTexture m_handle { nullptr };
    u32 m_usage { 0 };
    GC::Ptr<GPUDevice> m_device;
    WGPUTextureFormat m_format { WGPUTextureFormat_Undefined };
    bool m_destroyed { false };
    Utf16String m_label;
};

}
