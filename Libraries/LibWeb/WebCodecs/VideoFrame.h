/*
 * Copyright (c) 2026, Ladybird contributors.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Optional.h>
#include <LibGfx/Forward.h>
#include <LibWeb/Bindings/VideoFrame.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/Geometry/DOMRectReadOnly.h>
#include <LibWeb/WebIDL/ExceptionOr.h>

namespace Web::HTML {
class HTMLVideoElement;
}

namespace Web::WebCodecs {

class VideoFrame final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(VideoFrame, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(VideoFrame);

public:
    static WebIDL::ExceptionOr<GC::Ref<VideoFrame>> construct_impl(GC::Ref<HTML::HTMLVideoElement>);

    u32 coded_width() const { return m_width; }
    u32 coded_height() const { return m_height; }
    GC::Ref<Geometry::DOMRectReadOnly> coded_rect() const;
    GC::Ref<Geometry::DOMRectReadOnly> visible_rect() const;
    void close() { m_video = nullptr; }
    GC::Ptr<HTML::HTMLVideoElement> video_source() const { return m_video; }

private:
    VideoFrame(GC::Ref<HTML::HTMLVideoElement>, u32 width, u32 height);
    virtual void visit_edges(Cell::Visitor&) override;

    GC::Ptr<HTML::HTMLVideoElement> m_video;
    u32 m_width { 0 };
    u32 m_height { 0 };
};

}
