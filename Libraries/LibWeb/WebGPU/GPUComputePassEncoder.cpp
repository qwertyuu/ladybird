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
    for (auto& bind_group : m_bound_bind_groups)
        visitor.visit(bind_group);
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
    // WebGPU objects returned after a failed pipeline creation are error
    // objects. Do not pass their null native handles to wgpu-native: some
    // backend versions panic instead of recording the validation error.
    if (!pipeline->handle()) {
        if (m_parent)
            m_parent->mark_validation_error("Cannot set an invalid compute pipeline"sv);
        return;
    }
    wgpuComputePassEncoderSetPipeline(m_handle, pipeline->handle());
}

void GPUComputePassEncoder::set_bind_group(u32 index, GC::Ptr<GPUBindGroup> bind_group, Vector<u32> const& dynamic_offsets)
{
    if (m_ended)
        return;
    if (bind_group && m_parent)
        m_parent->track_bind_group(*bind_group);
    while (m_bound_bind_groups.size() <= index)
        m_bound_bind_groups.append(nullptr);
    m_bound_bind_groups[index] = bind_group;
    wgpuComputePassEncoderSetBindGroup(m_handle, index, bind_group ? bind_group->handle() : nullptr, dynamic_offsets.size(), dynamic_offsets.data());
}

void GPUComputePassEncoder::dispatch_workgroups(u32 x, u32 y, u32 z)
{
    if (m_ended)
        return;
    for (size_t i = 0; i < m_bound_bind_groups.size(); ++i) {
        auto const& first_bind_group = m_bound_bind_groups[i];
        if (!first_bind_group)
            continue;
        for (size_t j = i; j < m_bound_bind_groups.size(); ++j) {
            auto const& second_bind_group = m_bound_bind_groups[j];
            if (!second_bind_group)
                continue;
            auto const& first_views = first_bind_group->writable_texture_views();
            auto const& second_views = second_bind_group->writable_texture_views();
            for (auto const& first_view : first_views) {
                for (auto const& second_view : second_views) {
                    if (!first_view || !second_view || first_view == second_view || first_view->texture() != second_view->texture())
                        continue;
                    auto mip_overlap = first_view->base_mip_level() < second_view->base_mip_level() + second_view->mip_level_count()
                        && second_view->base_mip_level() < first_view->base_mip_level() + first_view->mip_level_count();
                    auto layer_overlap = first_view->base_array_layer() < second_view->base_array_layer() + second_view->array_layer_count()
                        && second_view->base_array_layer() < first_view->base_array_layer() + first_view->array_layer_count();
                    auto aspect_overlap = first_view->aspect() == "all"_utf16 || second_view->aspect() == "all"_utf16 || first_view->aspect() == second_view->aspect();
                    if (mip_overlap && layer_overlap && aspect_overlap) {
                        if (m_parent)
                            m_parent->mark_validation_error("A compute dispatch cannot write the same texture subresource through multiple storage texture bindings"sv);
                        return;
                    }
                }
            }
        }
    }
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
