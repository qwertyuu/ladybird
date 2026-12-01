/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUValidationError.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUValidationError);

GC::Ref<GPUValidationError> GPUValidationError::create(Utf16String message)
{
    return GC::Heap::the().allocate<GPUValidationError>(move(message));
}

WebIDL::ExceptionOr<GC::Ref<GPUValidationError>> GPUValidationError::construct_impl(Utf16String const& message)
{
    return create(message);
}

}
