/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibJS/Runtime/Realm.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebIDL/DOMException.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUBuffer);

GC::Ref<GPUBuffer> GPUBuffer::create(JS::Realm& realm, WGPUBuffer handle, u64 size, u32 usage, bool mapped_at_creation)
{
    return GC::Heap::the().allocate<GPUBuffer>(realm, handle, size, usage, mapped_at_creation);
}

GPUBuffer::GPUBuffer(JS::Realm& realm, WGPUBuffer handle, u64 size, u32 usage, bool mapped_at_creation)
    : m_realm(realm)
    , m_handle(handle)
    , m_size(size)
    , m_usage(usage)
{
    if (mapped_at_creation) {
        m_map_state = MapState::Mapped;
        m_mapped_for_write = true;
    }
}

GPUBuffer::~GPUBuffer()
{
    if (m_handle)
        wgpuBufferRelease(m_handle);
}

void GPUBuffer::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_realm);
    for (auto& range : m_ranges)
        visitor.visit(range.array_buffer);
}

String GPUBuffer::map_state() const
{
    switch (m_map_state) {
    case MapState::Unmapped:
        return "unmapped"_string;
    case MapState::Pending:
        return "pending"_string;
    case MapState::Mapped:
        return "mapped"_string;
    }
    VERIFY_NOT_REACHED();
}

struct MapRequestResult {
    bool done { false };
    WGPUMapAsyncStatus status { WGPUMapAsyncStatus_Error };
    ByteString message;
};

// https://www.w3.org/TR/webgpu/#dom-gpubuffer-mapasync
void GPUBuffer::map_async(u32 mode, u64 offset, Optional<u64> size, GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);

    if (!m_handle) {
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, "Buffer is invalid"_utf16));
        return;
    }

    if (m_map_state != MapState::Unmapped) {
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, "Buffer is already mapped or pending"_utf16));
        return;
    }

    u64 range_size = size.value_or(m_size > offset ? m_size - offset : 0);
    if (offset > m_size || range_size > m_size - offset) {
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, "Map range is out of bounds"_utf16));
        return;
    }

    MapRequestResult result;
    WGPUBufferMapCallbackInfo callback_info = {};
    callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
    callback_info.callback = [](WGPUMapAsyncStatus status, WGPUStringView message, void* userdata1, void*) {
        auto* result = static_cast<MapRequestResult*>(userdata1);
        result->done = true;
        result->status = status;
        result->message = Backend::to_byte_string(message);
    };
    callback_info.userdata1 = &result;

    wgpuBufferMapAsync(m_handle, mode, static_cast<size_t>(offset), static_cast<size_t>(range_size), callback_info);
    // Wait for the GPU to finish earlier submissions so that the mapping can complete.
    Backend::wait_for(result.done);

    if (result.status != WGPUMapAsyncStatus_Success) {
        auto message = String::from_byte_string(result.message).value_or("Buffer mapping failed"_string);
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, Utf16String::from_utf8(message)));
        return;
    }

    m_map_state = MapState::Mapped;
    m_mapped_for_write = (mode & WGPUMapMode_Write) != 0;
    WebIDL::resolve_promise(realm, promise);
}

// https://www.w3.org/TR/webgpu/#dom-gpubuffer-getmappedrange
WebIDL::ExceptionOr<GC::Ref<JS::ArrayBuffer>> GPUBuffer::get_mapped_range(u64 offset, Optional<u64> size)
{
    auto& realm = *m_realm;
    if (m_map_state != MapState::Mapped)
        return WebIDL::OperationError::create(realm, "Buffer is not mapped"_utf16);

    u64 range_size = size.value_or(m_size > offset ? m_size - offset : 0);
    if (offset > m_size || range_size > m_size - offset)
        return WebIDL::OperationError::create(realm, "Range is out of bounds"_utf16);

    void const* data = wgpuBufferGetConstMappedRange(m_handle, static_cast<size_t>(offset), static_cast<size_t>(range_size));
    if (!data && range_size != 0)
        return WebIDL::OperationError::create(realm, "Could not get mapped range"_utf16);

    // The returned ArrayBuffer is a snapshot of the mapped memory; on unmap() its contents are written back (for
    // write mappings) and it is detached, which preserves the observable WebGPU semantics.
    ByteBuffer bytes;
    if (range_size > 0)
        bytes = MUST(ByteBuffer::copy(static_cast<u8 const*>(data), static_cast<size_t>(range_size)));
    auto array_buffer = JS::ArrayBuffer::create(realm, move(bytes));
    m_ranges.append({ offset, range_size, array_buffer });
    return array_buffer;
}

void GPUBuffer::write_back_and_detach_ranges()
{
    for (auto& range : m_ranges) {
        if (!range.array_buffer || range.array_buffer->is_detached())
            continue;
        if (m_mapped_for_write && range.size > 0) {
            void* destination = wgpuBufferGetMappedRange(m_handle, static_cast<size_t>(range.offset), static_cast<size_t>(range.size));
            if (destination)
                memcpy(destination, range.array_buffer->data_at(0), min<size_t>(range.size, range.array_buffer->byte_length()));
        }
        (void)range.array_buffer->detach_and_take_data_block(range.array_buffer->vm());
    }
    m_ranges.clear();
}

// https://www.w3.org/TR/webgpu/#dom-gpubuffer-unmap
void GPUBuffer::unmap()
{
    if (!m_handle)
        return;
    if (m_map_state != MapState::Mapped)
        return;
    write_back_and_detach_ranges();
    wgpuBufferUnmap(m_handle);
    m_map_state = MapState::Unmapped;
    m_mapped_for_write = false;
}

// https://www.w3.org/TR/webgpu/#dom-gpubuffer-destroy
void GPUBuffer::destroy()
{
    if (!m_handle)
        return;
    if (m_map_state == MapState::Mapped)
        unmap();
    wgpuBufferDestroy(m_handle);
    m_destroyed = true;
}

}
