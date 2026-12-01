/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWeb/Bindings/GPUValidationError.h>
#include <LibWeb/WebGPU/GPUError.h>
#include <LibWeb/WebIDL/ExceptionOr.h>

namespace Web::WebGPU {

class GPUValidationError final : public GPUError {
    WEB_WRAPPABLE(GPUValidationError, GPUError);
    GC_DECLARE_ALLOCATOR(GPUValidationError);

public:
    static GC::Ref<GPUValidationError> create(Utf16String message);
    static WebIDL::ExceptionOr<GC::Ref<GPUValidationError>> construct_impl(Utf16String const& message);

private:
    explicit GPUValidationError(Utf16String message)
        : GPUError(move(message))
    {
    }
};

}
