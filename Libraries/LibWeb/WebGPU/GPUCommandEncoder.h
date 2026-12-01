/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUCommandEncoder.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUCommandBuffer.h>
#include <LibWeb/WebGPU/GPUComputePassEncoder.h>
#include <LibWeb/WebGPU/GPURenderPassEncoder.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUTextureView.h>
#include <LibWeb/WebGPU/GPUQuerySet.h>

namespace Web::WebGPU {

class GPUDevice;
class GPUBindGroup;

using GPUComputePassDescriptor = Bindings::GPUComputePassDescriptor;
using GPUCommandBufferDescriptor = Bindings::GPUCommandBufferDescriptor;

// https://www.w3.org/TR/webgpu/#gpucommandencoder
class GPUCommandEncoder final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUCommandEncoder, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUCommandEncoder);

public:
    static GC::Ref<GPUCommandEncoder> create(WGPUCommandEncoder, GPUDevice&);
    virtual ~GPUCommandEncoder() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    void push_debug_group(Utf16String const& label);
    void pop_debug_group();
    void insert_debug_marker(Utf16String const& label);
    void clear_buffer(GC::Ref<GPUBuffer>, u64 offset, Optional<u64> size);
    GC::Ref<GPUComputePassEncoder> begin_compute_pass(GPUComputePassDescriptor const&);
    GC::Ref<GPURenderPassEncoder> begin_render_pass(Bindings::GPURenderPassDescriptor const&);
    void copy_buffer_to_buffer(GC::Ref<GPUBuffer> source, u64 source_offset, GC::Ref<GPUBuffer> destination, u64 destination_offset, u64 size);
    void copy_buffer_to_buffer(GC::Ref<GPUBuffer> source, GC::Ref<GPUBuffer> destination);
    void resolve_query_set(GC::Ref<GPUQuerySet>, u32 first_query, u32 query_count, GC::Ref<GPUBuffer>, u64 destination_offset);
    void write_timestamp(GC::Ref<GPUQuerySet>, u32 query_index);
    void copy_texture_to_texture(Bindings::GPUImageCopyTexture const& source, Bindings::GPUImageCopyTexture const& destination, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const& copy_size);
    void copy_buffer_to_texture(Bindings::GPUImageCopyBuffer const& source, Bindings::GPUImageCopyTexture const& destination, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const& copy_size);
    void copy_texture_to_buffer(Bindings::GPUImageCopyTexture const& source, Bindings::GPUImageCopyBuffer const& destination, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const& copy_size);
    GC::Ref<GPUCommandBuffer> finish(GPUCommandBufferDescriptor const&);
    void track_buffer(GC::Ptr<GPUBuffer> buffer) { if (buffer) m_used_buffers.append(buffer); }
    void track_texture(GC::Ptr<GPUTexture> texture) { if (texture) m_attachment_textures.append(texture); }
    void track_texture_view(GC::Ptr<GPUTextureView> view) { if (view) m_attachment_views.append(view); }
    void track_bind_group(GPUBindGroup const&);
    void mark_validation_error(ByteString message)
    {
        m_has_validation_error = true;
        if (!m_pending_validation_error_message.has_value())
            m_pending_validation_error_message = move(message);
    }

    WGPUCommandEncoder handle() const { return m_handle; }
    GC::Ptr<GPUDevice> device() const { return m_device; }

private:
    explicit GPUCommandEncoder(WGPUCommandEncoder handle, GPUDevice& device)
        : m_handle(handle)
        , m_device(device)
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;

    WGPUCommandEncoder m_handle { nullptr };
    GC::Ptr<GPUDevice> m_device;
    bool m_has_validation_error { false };
    Optional<ByteString> m_pending_validation_error_message;
    u32 m_debug_group_depth { 0 };
    Vector<GC::Ptr<GPUTextureView>> m_attachment_views;
    Vector<GC::Ptr<GPUTexture>> m_attachment_textures;
    Vector<GC::Ptr<GPUBuffer>> m_used_buffers;
    Utf16String m_label;
};

}
