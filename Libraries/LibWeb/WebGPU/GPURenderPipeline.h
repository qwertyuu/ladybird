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
    static GC::Ref<GPURenderPipeline> create(WGPURenderPipeline);
    virtual ~GPURenderPipeline() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    GC::Ref<GPUBindGroupLayout> get_bind_group_layout(u32 index);

    WGPURenderPipeline handle() const { return m_handle; }

private:
    explicit GPURenderPipeline(WGPURenderPipeline handle)
        : m_handle(handle)
    {
    }

    WGPURenderPipeline m_handle { nullptr };
    Utf16String m_label;
};

}
