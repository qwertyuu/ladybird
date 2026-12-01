/* SPDX-License-Identifier: BSD-2-Clause */
#pragma once

#include <AK/Vector.h>
#include <LibWeb/Bindings/GPURenderBundle.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

class GPURenderBundle final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPURenderBundle, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPURenderBundle);

public:
    static GC::Ref<GPURenderBundle> create(WGPURenderBundle, Vector<GC::Ptr<GPUBuffer>>, Vector<GC::Ptr<GPUTexture>>, Vector<GC::Ptr<GPUTextureView>>);
    virtual ~GPURenderBundle() override;
    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPURenderBundle handle() const { return m_handle; }
    auto const& buffers() const { return m_buffers; }
    auto const& textures() const { return m_textures; }
    auto const& texture_views() const { return m_texture_views; }

private:
    GPURenderBundle(WGPURenderBundle handle, Vector<GC::Ptr<GPUBuffer>> buffers, Vector<GC::Ptr<GPUTexture>> textures, Vector<GC::Ptr<GPUTextureView>> texture_views)
        : m_handle(handle)
        , m_buffers(move(buffers))
        , m_textures(move(textures))
        , m_texture_views(move(texture_views))
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;
    WGPURenderBundle m_handle { nullptr };
    Vector<GC::Ptr<GPUBuffer>> m_buffers;
    Vector<GC::Ptr<GPUTexture>> m_textures;
    Vector<GC::Ptr<GPUTextureView>> m_texture_views;
    Utf16String m_label;
};

}
