/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUPipelineLayout.h>
#include <LibWeb/WebGPU/Backend.h>

namespace Web::WebGPU {

class GPUPipelineLayout final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUPipelineLayout, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUPipelineLayout);

public:
    static GC::Ref<GPUPipelineLayout> create(WGPUPipelineLayout, u32 immediate_size = 0);
    virtual ~GPUPipelineLayout() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPUPipelineLayout handle() const { return m_handle; }
    u32 immediate_size() const { return m_immediate_size; }

private:
    GPUPipelineLayout(WGPUPipelineLayout handle, u32 immediate_size)
        : m_handle(handle)
        , m_immediate_size(immediate_size)
    {
    }

    WGPUPipelineLayout m_handle { nullptr };
    u32 m_immediate_size { 0 };
    Utf16String m_label;
};

}
