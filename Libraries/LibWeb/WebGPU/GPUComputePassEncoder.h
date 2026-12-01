/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>
#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUComputePassEncoder.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBindGroup.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUComputePipeline.h>

namespace Web::WebGPU {

class GPUCommandEncoder;

// https://www.w3.org/TR/webgpu/#gpucomputepassencoder
class GPUComputePassEncoder final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUComputePassEncoder, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUComputePassEncoder);

public:
    static GC::Ref<GPUComputePassEncoder> create(WGPUComputePassEncoder, GPUCommandEncoder&);
    virtual ~GPUComputePassEncoder() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    void push_debug_group(Utf16String const& label);
    void pop_debug_group();
    void insert_debug_marker(Utf16String const& label);
    void set_pipeline(GC::Ref<GPUComputePipeline>);
    void set_bind_group(u32 index, GC::Ptr<GPUBindGroup>, Vector<u32> const& dynamic_offsets);
    void dispatch_workgroups(u32 x, u32 y, u32 z);
    void dispatch_workgroups_indirect(GC::Ref<GPUBuffer>, u64 indirect_offset);
    void end();

private:
    explicit GPUComputePassEncoder(WGPUComputePassEncoder handle, GPUCommandEncoder& parent)
        : m_handle(handle)
        , m_parent(parent)
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;

    WGPUComputePassEncoder m_handle { nullptr };
    GC::Ptr<GPUCommandEncoder> m_parent;
    Vector<GC::Ptr<GPUBindGroup>> m_bound_bind_groups;
    bool m_ended { false };
    Utf16String m_label;
};

}
