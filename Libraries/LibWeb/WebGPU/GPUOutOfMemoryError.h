/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWeb/Bindings/GPUOutOfMemoryError.h>
#include <LibWeb/WebGPU/GPUError.h>
#include <LibWeb/WebIDL/ExceptionOr.h>

namespace Web::WebGPU {

class GPUOutOfMemoryError final : public GPUError {
    WEB_WRAPPABLE(GPUOutOfMemoryError, GPUError);
    GC_DECLARE_ALLOCATOR(GPUOutOfMemoryError);

public:
    static GC::Ref<GPUOutOfMemoryError> create(Utf16String message);
    static WebIDL::ExceptionOr<GC::Ref<GPUOutOfMemoryError>> construct_impl(Utf16String const& message);

private:
    explicit GPUOutOfMemoryError(Utf16String message)
        : GPUError(move(message))
    {
    }
};

}
