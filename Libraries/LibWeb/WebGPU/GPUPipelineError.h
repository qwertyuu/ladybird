/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWeb/Bindings/GPUPipelineError.h>
#include <LibWeb/WebIDL/DOMException.h>
#include <LibWeb/WebIDL/ExceptionOr.h>

namespace Web::WebGPU {

class GPUPipelineError final : public WebIDL::DOMException {
    WEB_WRAPPABLE(GPUPipelineError, WebIDL::DOMException);
    GC_DECLARE_ALLOCATOR(GPUPipelineError);

public:
    static GC::Ref<GPUPipelineError> create(Bindings::GPUPipelineErrorReason reason, Utf16String message);
    static WebIDL::ExceptionOr<GC::Ref<GPUPipelineError>> construct_impl(Optional<Utf16String> const& message, Bindings::GPUPipelineErrorInit const& options);

    Bindings::GPUPipelineErrorReason reason() const { return m_reason; }

private:
    GPUPipelineError(Bindings::GPUPipelineErrorReason reason, Utf16String message)
        : WebIDL::DOMException("GPUPipelineError"_utf16_fly_string, message)
        , m_reason(reason)
    {
    }

    Bindings::GPUPipelineErrorReason m_reason;
};

}
