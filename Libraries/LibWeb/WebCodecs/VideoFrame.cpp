/*
 * Copyright (c) 2026, Ladybird contributors.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/Geometry/DOMRectReadOnly.h>
#include <LibWeb/HTML/HTMLVideoElement.h>
#include <LibWeb/WebCodecs/VideoFrame.h>

namespace Web::WebCodecs {

GC_DEFINE_ALLOCATOR(VideoFrame);

WebIDL::ExceptionOr<GC::Ref<VideoFrame>> VideoFrame::construct_impl(GC::Ref<HTML::HTMLVideoElement> source)
{
    auto width = source->video_width();
    auto height = source->video_height();
    if (!width || !height)
        return WebIDL::InvalidStateError::create("The video element has no current frame"_utf16);
    return GC::Heap::the().allocate<VideoFrame>(*source, width, height);
}

VideoFrame::VideoFrame(GC::Ref<HTML::HTMLVideoElement> video, u32 width, u32 height)
    : m_video(video)
    , m_width(width)
    , m_height(height)
{
}

void VideoFrame::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_video);
}

GC::Ref<Geometry::DOMRectReadOnly> VideoFrame::coded_rect() const
{
    return Geometry::DOMRectReadOnly::create(0, 0, m_width, m_height);
}

GC::Ref<Geometry::DOMRectReadOnly> VideoFrame::visible_rect() const
{
    return Geometry::DOMRectReadOnly::create(0, 0, m_width, m_height);
}

}
