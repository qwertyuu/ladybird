/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>
#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUBindGroup.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

class GPUBindGroup final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUBindGroup, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUBindGroup);

public:
    static GC::Ref<GPUBindGroup> create(WGPUBindGroup, Vector<GC::Ptr<GPUBuffer>>, Vector<GC::Ptr<GPUTexture>>, Vector<GC::Ptr<GPUTextureView>>, Vector<GC::Ptr<GPUTextureView>> writable_texture_views = {});
    virtual ~GPUBindGroup() override;
    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPUBindGroup handle() const { return m_handle; }
    auto const& buffers() const { return m_buffers; }
    auto const& textures() const { return m_textures; }
    auto const& texture_views() const { return m_texture_views; }
    auto const& writable_texture_views() const { return m_writable_texture_views; }

private:
    GPUBindGroup(WGPUBindGroup handle, Vector<GC::Ptr<GPUBuffer>> buffers, Vector<GC::Ptr<GPUTexture>> textures, Vector<GC::Ptr<GPUTextureView>> texture_views, Vector<GC::Ptr<GPUTextureView>> writable_texture_views)
        : m_handle(handle)
        , m_buffers(move(buffers))
        , m_textures(move(textures))
        , m_texture_views(move(texture_views))
        , m_writable_texture_views(move(writable_texture_views))
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;

    WGPUBindGroup m_handle { nullptr };
    Vector<GC::Ptr<GPUBuffer>> m_buffers;
    Vector<GC::Ptr<GPUTexture>> m_textures;
    Vector<GC::Ptr<GPUTextureView>> m_texture_views;
    Vector<GC::Ptr<GPUTextureView>> m_writable_texture_views;
    Utf16String m_label;
};

}
