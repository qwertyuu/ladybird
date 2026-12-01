/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPUCommandEncoder.h>
#include <LibWeb/WebGPU/GPURenderPassEncoder.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPURenderPassEncoder);

GC::Ref<GPURenderPassEncoder> GPURenderPassEncoder::create(WGPURenderPassEncoder handle, GPUCommandEncoder& parent)
{
    return GC::Heap::the().allocate<GPURenderPassEncoder>(handle, parent);
}

void GPURenderPassEncoder::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_parent);
}

GPURenderPassEncoder::~GPURenderPassEncoder()
{
    if (m_handle)
        wgpuRenderPassEncoderRelease(m_handle);
}

void GPURenderPassEncoder::push_debug_group(Utf16String const& label)
{
    if (m_ended || !m_handle)
        return;
    auto utf8 = label.to_utf8();
    wgpuRenderPassEncoderPushDebugGroup(m_handle, Backend::string_view(utf8.bytes_as_string_view()));
}

void GPURenderPassEncoder::pop_debug_group()
{
    if (!m_ended && m_handle)
        wgpuRenderPassEncoderPopDebugGroup(m_handle);
}

void GPURenderPassEncoder::insert_debug_marker(Utf16String const& label)
{
    if (m_ended || !m_handle)
        return;
    auto utf8 = label.to_utf8();
    wgpuRenderPassEncoderInsertDebugMarker(m_handle, Backend::string_view(utf8.bytes_as_string_view()));
}

void GPURenderPassEncoder::set_pipeline(GC::Ref<GPURenderPipeline> pipeline)
{
    if (!m_ended && m_handle)
        wgpuRenderPassEncoderSetPipeline(m_handle, pipeline->handle());
}

void GPURenderPassEncoder::set_bind_group(u32 index, GC::Ptr<GPUBindGroup> bind_group, Vector<u32> const& dynamic_offsets)
{
    if (!m_ended && m_handle) {
        if (bind_group && m_parent)
            m_parent->track_bind_group(*bind_group);
        wgpuRenderPassEncoderSetBindGroup(m_handle, index, bind_group ? bind_group->handle() : nullptr, dynamic_offsets.size(), dynamic_offsets.data());
    }
}

void GPURenderPassEncoder::set_vertex_buffer(u32 slot, GC::Ref<GPUBuffer> buffer, u64 offset, Optional<u64> size)
{
    if (!m_ended && m_handle) {
        if (m_parent)
            m_parent->track_buffer(buffer);
        wgpuRenderPassEncoderSetVertexBuffer(m_handle, slot, buffer->handle(), offset, size.has_value() ? *size : WGPU_WHOLE_SIZE);
    }
}

void GPURenderPassEncoder::set_index_buffer(GC::Ref<GPUBuffer> buffer, Utf16String const& format, u64 offset, Optional<u64> size)
{
    if (!m_ended && m_handle) {
        if (m_parent)
            m_parent->track_buffer(buffer);
        wgpuRenderPassEncoderSetIndexBuffer(m_handle, buffer->handle(), index_format(format), offset, size.has_value() ? *size : WGPU_WHOLE_SIZE);
    }
}

void GPURenderPassEncoder::draw(u32 vertex_count, u32 instance_count, u32 first_vertex, u32 first_instance)
{
    if (!m_ended && m_handle)
        wgpuRenderPassEncoderDraw(m_handle, vertex_count, instance_count, first_vertex, first_instance);
}

void GPURenderPassEncoder::draw_indirect(GC::Ref<GPUBuffer> buffer, u64 indirect_offset)
{
    if (!m_ended && m_handle) {
        if (m_parent)
            m_parent->track_buffer(buffer);
        wgpuRenderPassEncoderDrawIndirect(m_handle, buffer->handle(), indirect_offset);
    }
}

void GPURenderPassEncoder::draw_indexed(u32 index_count, u32 instance_count, u32 first_index, i32 base_vertex, u32 first_instance)
{
    if (!m_ended && m_handle)
        wgpuRenderPassEncoderDrawIndexed(m_handle, index_count, instance_count, first_index, base_vertex, first_instance);
}

void GPURenderPassEncoder::draw_indexed_indirect(GC::Ref<GPUBuffer> buffer, u64 indirect_offset)
{
    if (!m_ended && m_handle) {
        if (m_parent)
            m_parent->track_buffer(buffer);
        wgpuRenderPassEncoderDrawIndexedIndirect(m_handle, buffer->handle(), indirect_offset);
    }
}

void GPURenderPassEncoder::set_viewport(float x, float y, float width, float height, float min_depth, float max_depth)
{
    if (!m_ended && m_handle)
        wgpuRenderPassEncoderSetViewport(m_handle, x, y, width, height, min_depth, max_depth);
}

void GPURenderPassEncoder::set_scissor_rect(u32 x, u32 y, u32 width, u32 height)
{
    if (!m_ended && m_handle)
        wgpuRenderPassEncoderSetScissorRect(m_handle, x, y, width, height);
}

void GPURenderPassEncoder::set_blend_constant(Variant<Vector<double>, Bindings::GPUColorDict> const& color)
{
    if (m_ended || !m_handle)
        return;
    WGPUColor backend_color = {};
    color.visit(
        [&](Vector<double> const& values) {
            if (values.size() > 0)
                backend_color.r = values[0];
            if (values.size() > 1)
                backend_color.g = values[1];
            if (values.size() > 2)
                backend_color.b = values[2];
            if (values.size() > 3)
                backend_color.a = values[3];
        },
        [&](Bindings::GPUColorDict const& value) { backend_color = { value.r, value.g, value.b, value.a }; });
    wgpuRenderPassEncoderSetBlendConstant(m_handle, &backend_color);
}

void GPURenderPassEncoder::set_stencil_reference(u32 reference)
{
    if (!m_ended && m_handle)
        wgpuRenderPassEncoderSetStencilReference(m_handle, reference);
}

void GPURenderPassEncoder::begin_occlusion_query(u32 query_index)
{
    if (m_ended || !m_handle)
        return;
    wgpuRenderPassEncoderBeginOcclusionQuery(m_handle, query_index);
}

void GPURenderPassEncoder::end_occlusion_query()
{
    if (m_ended || !m_handle)
        return;
    wgpuRenderPassEncoderEndOcclusionQuery(m_handle);
}

void GPURenderPassEncoder::execute_bundles(GC::RootVector<GC::Ref<GPURenderBundle>> const& bundles)
{
    if (m_ended || !m_handle)
        return;
    Vector<WGPURenderBundle> handles;
    bool has_invalid_bundle = false;
    for (auto const& bundle : bundles) {
        if (!bundle->handle()) {
            has_invalid_bundle = true;
            continue;
        }
        if (m_parent) {
            for (auto const& buffer : bundle->buffers())
                m_parent->track_buffer(buffer);
            for (auto const& texture : bundle->textures())
                m_parent->track_texture(texture);
            for (auto const& view : bundle->texture_views())
                m_parent->track_texture_view(view);
        }
        handles.append(bundle->handle());
    }
    if (has_invalid_bundle)
        return;
    wgpuRenderPassEncoderExecuteBundles(m_handle, handles.size(), handles.data());
}

void GPURenderPassEncoder::end()
{
    if (m_ended)
        return;
    m_ended = true;
    if (m_handle)
        wgpuRenderPassEncoderEnd(m_handle);
}

}
