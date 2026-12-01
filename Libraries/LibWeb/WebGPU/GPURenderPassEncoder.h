/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>
#include <LibGC/Heap.h>
#include <LibGC/RootVector.h>
#include <LibWeb/Bindings/GPURenderPassEncoder.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBindGroup.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPURenderPipeline.h>
#include <LibWeb/WebGPU/GPURenderBundle.h>

namespace Web::WebGPU {

class GPUCommandEncoder;

// https://www.w3.org/TR/webgpu/#gpurenderpassencoder
class GPURenderPassEncoder final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPURenderPassEncoder, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPURenderPassEncoder);

public:
    static GC::Ref<GPURenderPassEncoder> create(WGPURenderPassEncoder, GPUCommandEncoder&);
    virtual ~GPURenderPassEncoder() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    void push_debug_group(Utf16String const& label);
    void pop_debug_group();
    void insert_debug_marker(Utf16String const& label);
    void set_pipeline(GC::Ref<GPURenderPipeline>);
    void set_bind_group(u32 index, GC::Ptr<GPUBindGroup>, Vector<u32> const& dynamic_offsets);
    void set_vertex_buffer(u32 slot, GC::Ref<GPUBuffer>, u64 offset, Optional<u64> size);
    void set_index_buffer(GC::Ref<GPUBuffer>, Utf16String const& format, u64 offset, Optional<u64> size);
    void draw(u32 vertex_count, u32 instance_count, u32 first_vertex, u32 first_instance);
    void draw_indirect(GC::Ref<GPUBuffer>, u64 indirect_offset);
    void draw_indexed(u32 index_count, u32 instance_count, u32 first_index, i32 base_vertex, u32 first_instance);
    void draw_indexed_indirect(GC::Ref<GPUBuffer>, u64 indirect_offset);
    void set_viewport(float x, float y, float width, float height, float min_depth, float max_depth);
    void set_scissor_rect(u32 x, u32 y, u32 width, u32 height);
    void set_blend_constant(Variant<Vector<double>, Bindings::GPUColorDict> const&);
    void set_stencil_reference(u32 reference);
    void begin_occlusion_query(u32 query_index);
    void end_occlusion_query();
    void execute_bundles(GC::RootVector<GC::Ref<GPURenderBundle>> const&);
    void end();

private:
    explicit GPURenderPassEncoder(WGPURenderPassEncoder handle, GPUCommandEncoder& parent)
        : m_handle(handle)
        , m_parent(parent)
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;

    WGPURenderPassEncoder m_handle { nullptr };
    GC::Ptr<GPUCommandEncoder> m_parent;
    bool m_ended { false };
    Utf16String m_label;
};

}
