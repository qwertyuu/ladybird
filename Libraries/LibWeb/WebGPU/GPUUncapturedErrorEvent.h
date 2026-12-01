/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWeb/Bindings/GPUUncapturedErrorEvent.h>
#include <LibWeb/DOM/Event.h>
#include <LibWeb/WebGPU/GPUError.h>
#include <LibWeb/WebIDL/ExceptionOr.h>

namespace Web::WebGPU {

class GPUUncapturedErrorEvent final : public DOM::Event {
    WEB_WRAPPABLE(GPUUncapturedErrorEvent, DOM::Event);
    GC_DECLARE_ALLOCATOR(GPUUncapturedErrorEvent);

public:
    using Init = Bindings::GPUUncapturedErrorEventInit;

    static GC::Ref<GPUUncapturedErrorEvent> create(Utf16FlyString const& type, GC::Ref<GPUError> error, HighResolutionTime::DOMHighResTimeStamp);
    static WebIDL::ExceptionOr<GC::Ref<GPUUncapturedErrorEvent>> construct_impl(Utf16String const& type, Init const&);
    GC::Ref<GPUError> error() const { return *m_error; }

private:
    GPUUncapturedErrorEvent(Utf16FlyString const& type, GC::Ref<GPUError> error, HighResolutionTime::DOMHighResTimeStamp);
    virtual void visit_edges(GC::Cell::Visitor&) override;

    GC::Ref<GPUError> m_error;
};

}
