/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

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
    static GC::Ref<GPURenderPipeline> create(WGPURenderPipeline, bool writes_depth = false, bool writes_stencil = false);
    virtual ~GPURenderPipeline() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    GC::Ref<GPUBindGroupLayout> get_bind_group_layout(u32 index);

    WGPURenderPipeline handle() const { return m_handle; }
    bool writes_depth() const { return m_writes_depth; }
    bool writes_stencil() const { return m_writes_stencil; }

private:
    explicit GPURenderPipeline(WGPURenderPipeline handle, bool writes_depth, bool writes_stencil)
        : m_handle(handle)
        , m_writes_depth(writes_depth)
        , m_writes_stencil(writes_stencil)
    {
    }

    WGPURenderPipeline m_handle { nullptr };
    bool m_writes_depth { false };
    bool m_writes_stencil { false };
    Utf16String m_label;
};

}
