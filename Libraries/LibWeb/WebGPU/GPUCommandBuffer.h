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
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUTextureView.h>

namespace Web::WebGPU {

class GPUDevice;

class GPUCommandBuffer final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUCommandBuffer, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUCommandBuffer);

public:
    static GC::Ref<GPUCommandBuffer> create(WGPUCommandBuffer, GPUDevice&, Vector<GC::Ptr<GPUTextureView>> = {}, Vector<GC::Ptr<GPUTexture>> = {}, Vector<GC::Ptr<GPUBuffer>> = {});
    virtual ~GPUCommandBuffer() override;
    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPUCommandBuffer handle() const { return m_handle; }
    bool has_destroyed_attachments() const;
    GPUDevice const* device() const { return m_device.ptr(); }
    bool is_submitted() const { return m_submitted; }
    void set_submitted() { m_submitted = true; }

private:
    GPUCommandBuffer(WGPUCommandBuffer handle, GPUDevice& device, Vector<GC::Ptr<GPUTextureView>> views, Vector<GC::Ptr<GPUTexture>> textures, Vector<GC::Ptr<GPUBuffer>> buffers)
        : m_handle(handle)
        , m_device(device)
        , m_views(move(views))
        , m_textures(move(textures))
        , m_buffers(move(buffers))
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;

    WGPUCommandBuffer m_handle { nullptr };
    GC::Ptr<GPUDevice> m_device;
    bool m_submitted { false };
    Vector<GC::Ptr<GPUTextureView>> m_views;
    Vector<GC::Ptr<GPUTexture>> m_textures;
    Vector<GC::Ptr<GPUBuffer>> m_buffers;
    Utf16String m_label;
};

}
