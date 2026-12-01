/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUOutOfMemoryError.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUOutOfMemoryError);

GC::Ref<GPUOutOfMemoryError> GPUOutOfMemoryError::create(Utf16String message)
{
    return GC::Heap::the().allocate<GPUOutOfMemoryError>(move(message));
}

WebIDL::ExceptionOr<GC::Ref<GPUOutOfMemoryError>> GPUOutOfMemoryError::construct_impl(Utf16String const& message)
{
    return create(message);
}

}
