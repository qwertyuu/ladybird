/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/HTML/Scripting/Environments.h>
#include <LibWeb/HighResolutionTime/TimeOrigin.h>
#include <LibWeb/WebGPU/GPUUncapturedErrorEvent.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUUncapturedErrorEvent);

GC::Ref<GPUUncapturedErrorEvent> GPUUncapturedErrorEvent::create(Utf16FlyString const& type, GC::Ref<GPUError> error, HighResolutionTime::DOMHighResTimeStamp time_stamp)
{
    return GC::Heap::the().allocate<GPUUncapturedErrorEvent>(type, error, time_stamp);
}

WebIDL::ExceptionOr<GC::Ref<GPUUncapturedErrorEvent>> GPUUncapturedErrorEvent::construct_impl(Utf16String const& type, Init const& init)
{
    auto event = create(Utf16FlyString { type }, init.error, HighResolutionTime::current_high_resolution_time(HTML::current_global_object()));
    event->set_bubbles(init.bubbles);
    event->set_cancelable(init.cancelable);
    event->set_composed(init.composed);
    return event;
}

GPUUncapturedErrorEvent::GPUUncapturedErrorEvent(Utf16FlyString const& type, GC::Ref<GPUError> error, HighResolutionTime::DOMHighResTimeStamp time_stamp)
    : DOM::Event(type, time_stamp)
    , m_error(error)
{
}

void GPUUncapturedErrorEvent::visit_edges(GC::Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_error);
}

}
