/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>
#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUCommandBuffer.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

class GPUCommandBuffer final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUCommandBuffer, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUCommandBuffer);

public:
    static GC::Ref<GPUCommandBuffer> create(WGPUCommandBuffer, Vector<GC::Ptr<GPUTextureView>> = {}, Vector<GC::Ptr<GPUTexture>> = {});
    virtual ~GPUCommandBuffer() override;
    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPUCommandBuffer handle() const { return m_handle; }
    bool has_destroyed_attachments() const;

private:
    GPUCommandBuffer(WGPUCommandBuffer handle, Vector<GC::Ptr<GPUTextureView>> views, Vector<GC::Ptr<GPUTexture>> textures)
        : m_handle(handle)
        , m_views(move(views))
        , m_textures(move(textures))
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;

    WGPUCommandBuffer m_handle { nullptr };
    Vector<GC::Ptr<GPUTextureView>> m_views;
    Vector<GC::Ptr<GPUTexture>> m_textures;
    Utf16String m_label;
};

}
