/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibGfx/DecodedImageFrame.h>
#include <LibWeb/Bindings/GPUCanvasContext.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/Forward.h>
#include <LibWeb/HTML/OffscreenCanvas.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUDevice.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebIDL/ExceptionOr.h>
#include <AK/Vector.h>

namespace Web::WebGPU {

// https://www.w3.org/TR/webgpu/#gpucanvascontext
// Presentation is done by reading the current texture back into a bitmap, which is painted as the image of the canvas.
class GPUCanvasContext final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUCanvasContext, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUCanvasContext);

public:
    using Canvas = Variant<GC::Ref<HTML::HTMLCanvasElement>, GC::Ref<HTML::OffscreenCanvas>>;
    static GC::Ref<GPUCanvasContext> create(HTML::HTMLCanvasElement&);
    static GC::Ref<GPUCanvasContext> create(HTML::OffscreenCanvas&);
    virtual ~GPUCanvasContext() override;

    Canvas canvas() const { return m_canvas; }
    void configure(Bindings::GPUCanvasConfiguration const&);
    void unconfigure();
    void canvas_size_changed() { m_texture = nullptr; }
    WebIDL::ExceptionOr<GC::Ref<GPUTexture>> get_current_texture();

    // The last presented image, or null if nothing has been presented yet.
    Gfx::DecodedImageFrame const* frame() const { return m_frame.has_value() ? &m_frame.value() : nullptr; }

private:
    explicit GPUCanvasContext(Canvas);
    virtual void visit_edges(Cell::Visitor&) override;
    void present();

    Canvas m_canvas;
    GC::Ptr<GPUDevice> m_device;
    GC::Ptr<GPUTexture> m_texture;
    WGPUTextureFormat m_format { WGPUTextureFormat_Undefined };
    Vector<WGPUTextureFormat> m_view_formats;
    u32 m_usage { 0 };
    bool m_premultiplied { false };
    bool m_present_scheduled { false };
    Optional<Gfx::DecodedImageFrame> m_frame;
};

}
