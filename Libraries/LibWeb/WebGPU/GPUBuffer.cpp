/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibJS/Runtime/Realm.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUDevice.h>
#include <LibWeb/HTML/EventLoop/EventLoop.h>
#include <LibWeb/HTML/Scripting/TemporaryExecutionContext.h>
#include <LibWeb/WebIDL/DOMException.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUBuffer);

GC::Ref<GPUBuffer> GPUBuffer::create(JS::Realm& realm, GPUDevice& device, WGPUBuffer handle, u64 size, u32 usage, bool mapped_at_creation)
{
    return GC::Heap::the().allocate<GPUBuffer>(realm, device, handle, size, usage, mapped_at_creation);
}

GPUBuffer::GPUBuffer(JS::Realm& realm, GPUDevice& device, WGPUBuffer handle, u64 size, u32 usage, bool mapped_at_creation)
    : m_realm(realm)
    , m_device(device)
    , m_handle(handle)
    , m_size(size)
    , m_usage(usage)
{
    if (mapped_at_creation) {
        m_map_state = MapState::Mapped;
        m_mapped_for_write = true;
        m_mapped_size = size;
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
    visitor.visit(m_device);
    visitor.visit(m_pending_map_promise);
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

bool GPUBuffer::is_mapped_or_pending() const
{
    return m_map_state != MapState::Unmapped;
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

    auto reject_validation_error = [&](Utf16String message) {
        m_device->report_validation_error(message.to_byte_string());
        m_map_state = MapState::Pending;
        m_pending_map_promise = promise;
        HTML::queue_global_task(HTML::Task::Source::WebGPU, realm.global_object(), GC::create_function(GC::Heap::the(), GC::captures(*this, promise, message), [](GPUBuffer& buffer, GC::Ref<WebIDL::Promise>& promise, Utf16String& message) {
            auto& realm = WebIDL::promise_realm(promise);
            HTML::TemporaryExecutionContext context { realm };
            if (buffer.m_map_state != MapState::Pending || buffer.m_pending_map_promise.ptr() != promise.ptr())
                return;
            buffer.m_pending_map_promise = nullptr;
            buffer.m_map_state = MapState::Unmapped;
            WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, message));
        }));
    };

    if (m_map_state != MapState::Unmapped) {
        m_device->report_validation_error("Buffer is already mapped or pending"sv);
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, "Buffer is already mapped or pending"_utf16));
        return;
    }

    if (m_device->is_destroyed()) {
        m_map_state = MapState::Pending;
        m_pending_map_promise = promise;
        HTML::queue_global_task(HTML::Task::Source::WebGPU, realm.global_object(), GC::create_function(GC::Heap::the(), GC::captures(*this, promise), [](GPUBuffer& buffer, GC::Ref<WebIDL::Promise>& promise) {
            auto& realm = WebIDL::promise_realm(promise);
            HTML::TemporaryExecutionContext context { realm };
            if (buffer.m_map_state != MapState::Pending || buffer.m_pending_map_promise.ptr() != promise.ptr())
                return;
            buffer.m_pending_map_promise = nullptr;
            buffer.m_map_state = MapState::Unmapped;
            WebIDL::reject_promise(realm, promise, WebIDL::AbortError::create(realm, "The device was destroyed"_utf16));
        }));
        return;
    }

    if (!m_handle || m_destroyed) {
        reject_validation_error(m_destroyed ? "Buffer has been destroyed"_utf16 : "Buffer is invalid"_utf16);
        return;
    }

    // Validate before crossing the wgpu-native boundary. In particular, wgpu-native
    // treats an invalid map mode as a programming error and panics rather than
    // reporting an asynchronous mapping failure.
    if (mode != WGPUMapMode_Read && mode != WGPUMapMode_Write) {
        reject_validation_error("Map mode must be READ or WRITE"_utf16);
        return;
    }

    auto required_usage = mode == WGPUMapMode_Read ? WGPUBufferUsage_MapRead : WGPUBufferUsage_MapWrite;
    if (!(m_usage & required_usage)) {
        reject_validation_error("Buffer usage does not allow this map mode"_utf16);
        return;
    }

    u64 range_size = size.value_or(m_size > offset ? m_size - offset : 0);
    if (offset % 8 != 0 || range_size % 4 != 0 || offset > m_size || range_size > m_size - offset) {
        reject_validation_error("Map range is out of bounds"_utf16);
        return;
    }

    m_map_state = MapState::Pending;
    m_pending_map_promise = promise;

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
    m_native_map_pending = result.status == WGPUMapAsyncStatus_Success;

    auto message = String::from_byte_string(result.message).value_or("Buffer mapping failed"_string);
    HTML::queue_global_task(HTML::Task::Source::WebGPU, realm.global_object(), GC::create_function(GC::Heap::the(), GC::captures(*this, promise, result.status, move(message), mode, offset, range_size), [](GPUBuffer& buffer, GC::Ref<WebIDL::Promise>& promise, WGPUMapAsyncStatus status, String& message, u32 mode, u64 offset, u64 range_size) {
        auto& realm = WebIDL::promise_realm(promise);
        HTML::TemporaryExecutionContext context { realm };
        if (buffer.m_map_state != MapState::Pending || buffer.m_pending_map_promise.ptr() != promise.ptr())
            return;
        buffer.m_pending_map_promise = nullptr;
        if (buffer.m_device->is_destroyed()) {
            if (status == WGPUMapAsyncStatus_Success)
                wgpuBufferUnmap(buffer.m_handle);
            buffer.m_native_map_pending = false;
            buffer.m_map_state = MapState::Unmapped;
            WebIDL::reject_promise(realm, promise, WebIDL::AbortError::create(realm, "The device was destroyed"_utf16));
            return;
        }
        if (status != WGPUMapAsyncStatus_Success) {
            buffer.m_map_state = MapState::Unmapped;
            WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, Utf16String::from_utf8(message)));
            return;
        }
        buffer.m_native_map_pending = false;
        buffer.m_map_state = MapState::Mapped;
        buffer.m_mapped_offset = offset;
        buffer.m_mapped_size = range_size;
        buffer.m_mapped_for_write = (mode & WGPUMapMode_Write) != 0;
        WebIDL::resolve_promise(realm, promise);
    }));
}

// https://www.w3.org/TR/webgpu/#dom-gpubuffer-getmappedrange
WebIDL::ExceptionOr<GC::Ref<JS::ArrayBuffer>> GPUBuffer::get_mapped_range(u64 offset, Optional<u64> size)
{
    auto& realm = *m_realm;
    if (m_map_state != MapState::Mapped)
        return WebIDL::OperationError::create(realm, "Buffer is not mapped"_utf16);

    u64 range_size = size.value_or(m_size > offset ? m_size - offset : 0);
    if (offset % 8 != 0 || range_size % 4 != 0 || offset > m_size || range_size > m_size - offset)
        return WebIDL::OperationError::create(realm, "Range is out of bounds"_utf16);

    if (offset < m_mapped_offset || range_size > m_mapped_size || offset - m_mapped_offset > m_mapped_size - range_size)
        return WebIDL::OperationError::create(realm, "Range is outside the mapped range"_utf16);

    for (auto const& range : m_ranges) {
        if (offset < range.offset + range.size && range.offset < offset + range_size)
            return WebIDL::OperationError::create(realm, "Mapped ranges must not overlap"_utf16);
    }

    void const* data = nullptr;
    if (m_handle) {
        data = wgpuBufferGetConstMappedRange(m_handle, static_cast<size_t>(offset), static_cast<size_t>(range_size));
        if (!data && range_size != 0)
            return WebIDL::OperationError::create(realm, "Could not get mapped range"_utf16);
    }

    // The returned ArrayBuffer is a snapshot of the mapped memory; on unmap() its contents are written back (for
    // write mappings) and it is detached, which preserves the observable WebGPU semantics.
    ByteBuffer bytes;
    if (range_size > 0) {
        if (data)
            bytes = MUST(ByteBuffer::copy(static_cast<u8 const*>(data), static_cast<size_t>(range_size)));
        else
            bytes = MUST(ByteBuffer::create_zeroed(static_cast<size_t>(range_size)));
    }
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
    if (m_map_state == MapState::Pending) {
        auto pending_promise = m_pending_map_promise;
        m_pending_map_promise = nullptr;
        m_map_state = MapState::Unmapped;
        if (m_native_map_pending)
            wgpuBufferUnmap(m_handle);
        m_native_map_pending = false;
        if (pending_promise) {
            auto& realm = WebIDL::promise_realm(*pending_promise);
            WebIDL::reject_promise(realm, *pending_promise, WebIDL::AbortError::create(realm, "Buffer mapping was cancelled"_utf16));
        }
        return;
    }
    if (m_map_state != MapState::Mapped)
        return;
    write_back_and_detach_ranges();
    wgpuBufferUnmap(m_handle);
    m_map_state = MapState::Unmapped;
    m_mapped_offset = 0;
    m_mapped_size = 0;
    m_mapped_for_write = false;
}

// https://www.w3.org/TR/webgpu/#dom-gpubuffer-destroy
void GPUBuffer::destroy()
{
    if (!m_handle)
        return;
    if (m_map_state == MapState::Mapped || m_map_state == MapState::Pending)
        unmap();
    wgpuBufferDestroy(m_handle);
    m_destroyed = true;
}

}
