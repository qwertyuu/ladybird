/* SPDX-License-Identifier: BSD-2-Clause */
#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPUDevice.h>
#include <LibWeb/WebGPU/GPURenderBundleEncoder.h>
namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPURenderBundleEncoder);
GC::Ref<GPURenderBundleEncoder> GPURenderBundleEncoder::create(WGPURenderBundleEncoder handle, GPUDevice& device, Vector<WGPUTextureFormat> color_formats, WGPUTextureFormat depth_stencil_format, u32 sample_count, bool depth_read_only, bool stencil_read_only) { return GC::Heap::the().allocate<GPURenderBundleEncoder>(handle, device, move(color_formats), depth_stencil_format, sample_count, depth_read_only, stencil_read_only); }
GPURenderBundleEncoder::GPURenderBundleEncoder(WGPURenderBundleEncoder handle, GPUDevice& device, Vector<WGPUTextureFormat> color_formats, WGPUTextureFormat depth_stencil_format, u32 sample_count, bool depth_read_only, bool stencil_read_only)
    : m_handle(handle)
    , m_device(device)
    , m_depth_read_only(depth_read_only)
    , m_stencil_read_only(stencil_read_only)
    , m_color_formats(move(color_formats))
    , m_depth_stencil_format(depth_stencil_format)
    , m_sample_count(sample_count)
{
}
GPURenderBundleEncoder::~GPURenderBundleEncoder()
{
    if (m_handle)
        wgpuRenderBundleEncoderRelease(m_handle);
}
void GPURenderBundleEncoder::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_device);
    visitor.visit(m_current_pipeline);
    for (auto& b : m_buffers)
        visitor.visit(b);
    for (auto& t : m_textures)
        visitor.visit(t);
    for (auto& v : m_texture_views)
        visitor.visit(v);
}
void GPURenderBundleEncoder::track_bind_group(GPUBindGroup const& group)
{
    for (auto const& b : group.buffers())
        m_buffers.append(b);
    for (auto const& t : group.textures())
        m_textures.append(t);
    for (auto const& v : group.texture_views())
        m_texture_views.append(v);
}
void GPURenderBundleEncoder::set_pipeline(GC::Ref<GPURenderPipeline> pipeline)
{
    m_current_pipeline = pipeline;
    if (m_handle && pipeline->handle())
        wgpuRenderBundleEncoderSetPipeline(m_handle, pipeline->handle());
}
void GPURenderBundleEncoder::set_bind_group(u32 i, GC::Ptr<GPUBindGroup> g, Vector<u32> const& o)
{
    if (g)
        track_bind_group(*g);
    wgpuRenderBundleEncoderSetBindGroup(m_handle, i, g ? g->handle() : nullptr, o.size(), o.data());
}
void GPURenderBundleEncoder::set_vertex_buffer(u32 s, GC::Ptr<GPUBuffer> b, u64 o, Optional<u64> z)
{
    if (b)
        m_buffers.append(b);
    wgpuRenderBundleEncoderSetVertexBuffer(m_handle, s, b ? b->handle() : nullptr, o, z.has_value() ? *z : WGPU_WHOLE_SIZE);
}
void GPURenderBundleEncoder::set_index_buffer(GC::Ref<GPUBuffer> b, Utf16String const& f, u64 o, Optional<u64> z)
{
    m_buffers.append(b);
    wgpuRenderBundleEncoderSetIndexBuffer(m_handle, b->handle(), index_format(f), o, z.has_value() ? *z : WGPU_WHOLE_SIZE);
}
void GPURenderBundleEncoder::draw(u32 a, u32 b, u32 c, u32 d) { wgpuRenderBundleEncoderDraw(m_handle, a, b, c, d); }
void GPURenderBundleEncoder::draw_indexed(u32 a, u32 b, u32 c, i32 d, u32 e) { wgpuRenderBundleEncoderDrawIndexed(m_handle, a, b, c, d, e); }
void GPURenderBundleEncoder::draw_indirect(GC::Ref<GPUBuffer> b, u64 o)
{
    m_buffers.append(b);
    wgpuRenderBundleEncoderDrawIndirect(m_handle, b->handle(), o);
}
void GPURenderBundleEncoder::draw_indexed_indirect(GC::Ref<GPUBuffer> b, u64 o)
{
    m_buffers.append(b);
    wgpuRenderBundleEncoderDrawIndexedIndirect(m_handle, b->handle(), o);
}
void GPURenderBundleEncoder::push_debug_group(Utf16String const& s)
{
    auto u = s.to_utf8();
    wgpuRenderBundleEncoderPushDebugGroup(m_handle, Backend::string_view(u.bytes_as_string_view()));
}
void GPURenderBundleEncoder::pop_debug_group() { wgpuRenderBundleEncoderPopDebugGroup(m_handle); }
void GPURenderBundleEncoder::insert_debug_marker(Utf16String const& s)
{
    auto u = s.to_utf8();
    wgpuRenderBundleEncoderInsertDebugMarker(m_handle, Backend::string_view(u.bytes_as_string_view()));
}
GC::Ref<GPURenderBundle> GPURenderBundleEncoder::finish(Bindings::GPURenderBundleDescriptor const& descriptor)
{
    auto pipeline_is_incompatible = m_current_pipeline && m_current_pipeline->handle()
        && (m_current_pipeline->color_formats() != m_color_formats || m_current_pipeline->depth_stencil_format() != m_depth_stencil_format || m_current_pipeline->sample_count() != m_sample_count);
    if (m_handle && m_current_pipeline && m_current_pipeline->handle() && (pipeline_is_incompatible || (m_depth_read_only && m_current_pipeline->writes_depth()) || (m_stencil_read_only && m_current_pipeline->writes_stencil()))) {
        if (m_device)
            m_device->report_validation_error("Render pipeline is incompatible with the render bundle descriptor or its read-only attachments"sv);
        wgpuRenderBundleEncoderRelease(m_handle);
        m_handle = nullptr;
        return GPURenderBundle::create(nullptr, move(m_buffers), move(m_textures), move(m_texture_views));
    }

    WGPURenderBundleDescriptor backend_descriptor = {};
    auto label = descriptor.label.to_utf8();
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    auto bundle = m_handle ? wgpuRenderBundleEncoderFinish(m_handle, &backend_descriptor) : nullptr;
    if (m_handle)
        wgpuRenderBundleEncoderRelease(m_handle);
    m_handle = nullptr;
    return GPURenderBundle::create(bundle, move(m_buffers), move(m_textures), move(m_texture_views));
}

}
