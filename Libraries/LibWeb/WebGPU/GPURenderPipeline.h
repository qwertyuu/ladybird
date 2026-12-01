/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>
#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPURenderPipeline.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBindGroupLayout.h>

namespace Web::WebGPU {

// https://www.w3.org/TR/webgpu/#gpurenderpipeline
class GPURenderPipeline final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPURenderPipeline, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPURenderPipeline);

public:
    static GC::Ref<GPURenderPipeline> create(WGPURenderPipeline, bool writes_depth = false, bool writes_stencil = false, Vector<WGPUTextureFormat> color_formats = {}, WGPUTextureFormat depth_stencil_format = WGPUTextureFormat_Undefined, u32 sample_count = 1);
    virtual ~GPURenderPipeline() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    GC::Ref<GPUBindGroupLayout> get_bind_group_layout(u32 index);

    WGPURenderPipeline handle() const { return m_handle; }
    bool writes_depth() const { return m_writes_depth; }
    bool writes_stencil() const { return m_writes_stencil; }
    auto const& color_formats() const { return m_color_formats; }
    WGPUTextureFormat depth_stencil_format() const { return m_depth_stencil_format; }
    u32 sample_count() const { return m_sample_count; }

private:
    explicit GPURenderPipeline(WGPURenderPipeline handle, bool writes_depth, bool writes_stencil, Vector<WGPUTextureFormat> color_formats, WGPUTextureFormat depth_stencil_format, u32 sample_count)
        : m_handle(handle)
        , m_writes_depth(writes_depth)
        , m_writes_stencil(writes_stencil)
        , m_color_formats(move(color_formats))
        , m_depth_stencil_format(depth_stencil_format)
        , m_sample_count(sample_count)
    {
    }

    WGPURenderPipeline m_handle { nullptr };
    bool m_writes_depth { false };
    bool m_writes_stencil { false };
    Vector<WGPUTextureFormat> m_color_formats;
    WGPUTextureFormat m_depth_stencil_format { WGPUTextureFormat_Undefined };
    u32 m_sample_count { 1 };
    Utf16String m_label;
};

}
