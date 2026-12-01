/* SPDX-License-Identifier: BSD-2-Clause */
#pragma once
#include <AK/Vector.h>
#include <LibWeb/Bindings/GPURenderBundleEncoder.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBindGroup.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPURenderBundle.h>
#include <LibWeb/WebGPU/GPURenderPipeline.h>
namespace Web::WebGPU {

class GPUDevice;
class GPURenderBundleEncoder final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPURenderBundleEncoder, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPURenderBundleEncoder);

public:
    static GC::Ref<GPURenderBundleEncoder> create(WGPURenderBundleEncoder, GPUDevice&, Vector<WGPUTextureFormat> color_formats, WGPUTextureFormat depth_stencil_format, u32 sample_count, bool depth_read_only, bool stencil_read_only);
    virtual ~GPURenderBundleEncoder() override;
    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    void set_pipeline(GC::Ref<GPURenderPipeline>);
    void set_bind_group(u32, GC::Ptr<GPUBindGroup>, Vector<u32> const&);
    void set_vertex_buffer(u32, GC::Ptr<GPUBuffer>, u64, Optional<u64>);
    void set_index_buffer(GC::Ref<GPUBuffer>, Utf16String const&, u64, Optional<u64>);
    void draw(u32, u32, u32, u32);
    void draw_indexed(u32, u32, u32, i32, u32);
    void draw_indirect(GC::Ref<GPUBuffer>, u64);
    void draw_indexed_indirect(GC::Ref<GPUBuffer>, u64);
    void push_debug_group(Utf16String const&);
    void pop_debug_group();
    void insert_debug_marker(Utf16String const&);
    GC::Ref<GPURenderBundle> finish(Bindings::GPURenderBundleDescriptor const&);

private:
    explicit GPURenderBundleEncoder(WGPURenderBundleEncoder, GPUDevice&, Vector<WGPUTextureFormat>, WGPUTextureFormat depth_stencil_format, u32 sample_count, bool depth_read_only, bool stencil_read_only);
    virtual void visit_edges(Cell::Visitor&) override;
    void track_bind_group(GPUBindGroup const&);
    WGPURenderBundleEncoder m_handle { nullptr };
    GC::Ptr<GPUDevice> m_device;
    GC::Ptr<GPURenderPipeline> m_current_pipeline;
    bool m_depth_read_only { false };
    bool m_stencil_read_only { false };
    Vector<WGPUTextureFormat> m_color_formats;
    WGPUTextureFormat m_depth_stencil_format { WGPUTextureFormat_Undefined };
    u32 m_sample_count { 1 };
    Vector<GC::Ptr<GPUBuffer>> m_buffers;
    Vector<GC::Ptr<GPUTexture>> m_textures;
    Vector<GC::Ptr<GPUTextureView>> m_texture_views;
    Utf16String m_label;
};

}
