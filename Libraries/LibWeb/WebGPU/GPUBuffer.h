/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/ByteBuffer.h>
#include <AK/String.h>
#include <AK/Vector.h>
#include <LibGC/Heap.h>
#include <LibJS/Runtime/ArrayBuffer.h>
#include <LibWeb/Bindings/GPUBuffer.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebIDL/ExceptionOr.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::WebGPU {

using GPUBufferDescriptor = Bindings::GPUBufferDescriptor;
class GPUDevice;

// https://www.w3.org/TR/webgpu/#gpubuffer
class GPUBuffer final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUBuffer, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUBuffer);

public:
    static GC::Ref<GPUBuffer> create(JS::Realm&, GPUDevice&, WGPUBuffer, u64 size, u32 usage, bool mapped_at_creation);
    virtual ~GPUBuffer() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    u64 size() const { return m_size; }
    u32 usage() const { return m_usage; }
    bool is_destroyed() const { return m_destroyed; }
    GPUDevice const* device() const { return m_device.ptr(); }
    bool is_mapped_or_pending() const;
    String map_state() const;
    void map_async(u32 mode, u64 offset, Optional<u64> size, GC::Ref<WebIDL::Promise>);
    WebIDL::ExceptionOr<GC::Ref<JS::ArrayBuffer>> get_mapped_range(u64 offset, Optional<u64> size);
    void unmap();
    void destroy();

    WGPUBuffer handle() const { return m_handle; }

private:
    GPUBuffer(JS::Realm&, GPUDevice&, WGPUBuffer, u64 size, u32 usage, bool mapped_at_creation);
    virtual void visit_edges(Cell::Visitor&) override;

    enum class MapState {
        Unmapped,
        Pending,
        Mapped,
    };

    struct ExposedRange {
        u64 offset { 0 };
        u64 size { 0 };
        GC::Ptr<JS::ArrayBuffer> array_buffer;
    };

    void write_back_and_detach_ranges();

    GC::Ptr<JS::Realm> m_realm;
    GC::Ptr<GPUDevice> m_device;
    GC::Ptr<WebIDL::Promise> m_pending_map_promise;
    WGPUBuffer m_handle { nullptr };
    u64 m_size { 0 };
    u64 m_mapped_offset { 0 };
    u64 m_mapped_size { 0 };
    u32 m_usage { 0 };
    bool m_destroyed { false };
    MapState m_map_state { MapState::Unmapped };
    bool m_mapped_for_write { false };
    bool m_native_map_pending { false };
    Vector<ExposedRange> m_ranges;
    Utf16String m_label;
};

}
