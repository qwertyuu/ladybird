/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/String.h>
#include <LibJS/Forward.h>
#include <LibGC/Ptr.h>
#include <LibGC/RootVector.h>
#include <LibWeb/Bindings/GPUQueue.h>
#include <LibWeb/Bindings/GPUCommandEncoder.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUCommandBuffer.h>
#include <LibWeb/WebIDL/AbstractOperations.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::Bindings {
using JS::SharedArrayBuffer;
}

namespace Web::WebGPU {

class GPUDevice;

// https://www.w3.org/TR/webgpu/#gpuqueue
class GPUQueue final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUQueue, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUQueue);

public:
    static GC::Ref<GPUQueue> create(WGPUQueue, WGPUDevice, GPUDevice&, JS::Realm&);
    virtual ~GPUQueue() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }

    void submit(GC::RootVector<GC::Ref<GPUCommandBuffer>> const&);
    void write_texture(Bindings::GPUImageCopyTexture const&, WebIDL::BufferSource const&, Bindings::GPUImageDataLayout const&, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const&);
    WebIDL::ExceptionOr<void> copy_external_image_to_texture(Bindings::GPUExternalImageSource const&, Bindings::GPUExternalImageDestination const&, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUExternalImageCopySize> const&);
    void on_submitted_work_done(GC::Ref<WebIDL::Promise>);

    // data is any BufferSource variant; offsets are in elements for typed arrays and bytes otherwise.
    template<typename Data>
    WebIDL::ExceptionOr<void> write_buffer(GC::Ref<GPUBuffer> buffer, u64 buffer_offset, Data const& data, u64 data_offset, Optional<u64> size)
    {
        Optional<GC::Ref<WebIDL::DOMException>> operation_error;
        data.visit([&](auto const& view) {
            if constexpr (!requires { *view; }) {
                return;
            } else {
            auto copy = WebIDL::get_buffer_source_copy(*view);
            if (copy.is_error())
                return;
            u64 element_size = 1;
            if constexpr (requires { view->element_size(); })
                element_size = view->element_size();
            auto const& bytes = copy.value().bytes();
            if (data_offset > bytes.size() / element_size) {
                operation_error = WebIDL::OperationError::create(*m_realm, "Source data offset is out of range"_utf16);
                return;
            }
            auto byte_offset = data_offset * element_size;
            u64 byte_size = size.has_value() ? *size * element_size : bytes.size() - byte_offset;
            if (byte_size > bytes.size() - byte_offset) {
                operation_error = WebIDL::OperationError::create(*m_realm, "Source data range is out of range"_utf16);
                return;
            }
            if (byte_size % 4 != 0) {
                operation_error = WebIDL::OperationError::create(*m_realm, "Source data size must be a multiple of 4"_utf16);
                return;
            }
            write_bytes(buffer, buffer_offset, bytes, byte_offset, byte_size);
            }
        });
        if (operation_error.has_value())
            return *operation_error;
        return {};
    }

    WGPUQueue handle() const { return m_handle; }
    WGPUDevice device() const { return m_device; }

private:
    GPUQueue(WGPUQueue, WGPUDevice, GPUDevice&, JS::Realm&);
    virtual void visit_edges(Cell::Visitor&) override;
    void write_bytes(GC::Ref<GPUBuffer>, u64 buffer_offset, ReadonlyBytes, u64 byte_offset, Optional<u64> byte_size);

    WGPUQueue m_handle { nullptr };
    WGPUDevice m_device { nullptr };
    GC::Ptr<GPUDevice> m_device_object;
    GC::Ptr<JS::Realm> m_realm;
    Utf16String m_label;
};

}
