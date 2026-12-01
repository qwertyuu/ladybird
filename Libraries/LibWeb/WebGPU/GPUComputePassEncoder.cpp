/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUComputePassEncoder.h>
#include <LibWeb/WebGPU/GPUCommandEncoder.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUComputePassEncoder);

GC::Ref<GPUComputePassEncoder> GPUComputePassEncoder::create(WGPUComputePassEncoder handle, GPUCommandEncoder& parent)
{
    return GC::Heap::the().allocate<GPUComputePassEncoder>(handle, parent);
}

void GPUComputePassEncoder::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_parent);
}

GPUComputePassEncoder::~GPUComputePassEncoder()
{
    if (m_handle)
        wgpuComputePassEncoderRelease(m_handle);
}

void GPUComputePassEncoder::push_debug_group(Utf16String const& label)
{
    if (m_ended)
        return;
    auto utf8 = label.to_utf8();
    wgpuComputePassEncoderPushDebugGroup(m_handle, Backend::string_view(utf8.bytes_as_string_view()));
}

void GPUComputePassEncoder::pop_debug_group()
{
    if (!m_ended)
        wgpuComputePassEncoderPopDebugGroup(m_handle);
}

void GPUComputePassEncoder::insert_debug_marker(Utf16String const& label)
{
    if (m_ended)
        return;
    auto utf8 = label.to_utf8();
    wgpuComputePassEncoderInsertDebugMarker(m_handle, Backend::string_view(utf8.bytes_as_string_view()));
}

void GPUComputePassEncoder::set_pipeline(GC::Ref<GPUComputePipeline> pipeline)
{
    if (m_ended)
        return;
    wgpuComputePassEncoderSetPipeline(m_handle, pipeline->handle());
}

void GPUComputePassEncoder::set_bind_group(u32 index, GC::Ptr<GPUBindGroup> bind_group, Vector<u32> const& dynamic_offsets)
{
    if (m_ended)
        return;
    if (bind_group && m_parent)
        m_parent->track_bind_group(*bind_group);
    wgpuComputePassEncoderSetBindGroup(m_handle, index, bind_group ? bind_group->handle() : nullptr, dynamic_offsets.size(), dynamic_offsets.data());
}

void GPUComputePassEncoder::dispatch_workgroups(u32 x, u32 y, u32 z)
{
    if (m_ended)
        return;
    wgpuComputePassEncoderDispatchWorkgroups(m_handle, x, y, z);
}

void GPUComputePassEncoder::dispatch_workgroups_indirect(GC::Ref<GPUBuffer> buffer, u64 indirect_offset)
{
    if (m_parent)
        m_parent->track_buffer(buffer);
    if (m_ended)
        return;
    wgpuComputePassEncoderDispatchWorkgroupsIndirect(m_handle, buffer->handle(), indirect_offset);
}

void GPUComputePassEncoder::end()
{
    if (m_ended)
        return;
    m_ended = true;
    wgpuComputePassEncoderEnd(m_handle);
}

}
