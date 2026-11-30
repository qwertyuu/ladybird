/* SPDX-License-Identifier: BSD-2-Clause */
#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPURenderBundleEncoder.h>
namespace Web::WebGPU {
GC_DEFINE_ALLOCATOR(GPURenderBundleEncoder);
GC::Ref<GPURenderBundleEncoder> GPURenderBundleEncoder::create(WGPURenderBundleEncoder h) { return GC::Heap::the().allocate<GPURenderBundleEncoder>(h); }
GPURenderBundleEncoder::~GPURenderBundleEncoder() { if (m_handle) wgpuRenderBundleEncoderRelease(m_handle); }
void GPURenderBundleEncoder::set_pipeline(GC::Ref<GPURenderPipeline> p) { wgpuRenderBundleEncoderSetPipeline(m_handle, p->handle()); }
void GPURenderBundleEncoder::set_bind_group(u32 i, GC::Ptr<GPUBindGroup> g, Vector<u32> const& o) { wgpuRenderBundleEncoderSetBindGroup(m_handle, i, g ? g->handle() : nullptr, o.size(), o.data()); }
void GPURenderBundleEncoder::set_vertex_buffer(u32 s, GC::Ptr<GPUBuffer> b, u64 o, Optional<u64> z) { wgpuRenderBundleEncoderSetVertexBuffer(m_handle, s, b ? b->handle() : nullptr, o, z.has_value() ? *z : WGPU_WHOLE_SIZE); }
void GPURenderBundleEncoder::set_index_buffer(GC::Ref<GPUBuffer> b, Utf16String const& f, u64 o, Optional<u64> z) { wgpuRenderBundleEncoderSetIndexBuffer(m_handle, b->handle(), index_format(f), o, z.has_value() ? *z : WGPU_WHOLE_SIZE); }
void GPURenderBundleEncoder::draw(u32 a,u32 b,u32 c,u32 d) { wgpuRenderBundleEncoderDraw(m_handle,a,b,c,d); }
void GPURenderBundleEncoder::draw_indexed(u32 a,u32 b,u32 c,i32 d,u32 e) { wgpuRenderBundleEncoderDrawIndexed(m_handle,a,b,c,d,e); }
void GPURenderBundleEncoder::draw_indirect(GC::Ref<GPUBuffer> b,u64 o) { wgpuRenderBundleEncoderDrawIndirect(m_handle,b->handle(),o); }
void GPURenderBundleEncoder::draw_indexed_indirect(GC::Ref<GPUBuffer> b,u64 o) { wgpuRenderBundleEncoderDrawIndexedIndirect(m_handle,b->handle(),o); }
void GPURenderBundleEncoder::push_debug_group(Utf16String const& s) { auto u=s.to_utf8(); wgpuRenderBundleEncoderPushDebugGroup(m_handle,Backend::string_view(u.bytes_as_string_view())); }
void GPURenderBundleEncoder::pop_debug_group() { wgpuRenderBundleEncoderPopDebugGroup(m_handle); }
void GPURenderBundleEncoder::insert_debug_marker(Utf16String const& s) { auto u=s.to_utf8(); wgpuRenderBundleEncoderInsertDebugMarker(m_handle,Backend::string_view(u.bytes_as_string_view())); }
GC::Ref<GPURenderBundle> GPURenderBundleEncoder::finish(Bindings::GPURenderBundleDescriptor const& d) { WGPURenderBundleDescriptor b={}; auto l=d.label.to_utf8(); b.label=Backend::string_view(l.bytes_as_string_view()); return GPURenderBundle::create(wgpuRenderBundleEncoderFinish(m_handle,&b)); }
}
