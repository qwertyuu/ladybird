/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWeb/Bindings/GPUInternalError.h>
#include <LibWeb/WebGPU/GPUError.h>
#include <LibWeb/WebIDL/ExceptionOr.h>

namespace Web::WebGPU {

class GPUInternalError final : public GPUError {
    WEB_WRAPPABLE(GPUInternalError, GPUError);
    GC_DECLARE_ALLOCATOR(GPUInternalError);

public:
    static GC::Ref<GPUInternalError> create(Utf16String message);
    static WebIDL::ExceptionOr<GC::Ref<GPUInternalError>> construct_impl(Utf16String const& message);

private:
    explicit GPUInternalError(Utf16String message)
        : GPUError(move(message))
    {
    }
};

}
