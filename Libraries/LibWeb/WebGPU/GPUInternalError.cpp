/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUInternalError.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUInternalError);

GC::Ref<GPUInternalError> GPUInternalError::create(Utf16String message)
{
    return GC::Heap::the().allocate<GPUInternalError>(move(message));
}

WebIDL::ExceptionOr<GC::Ref<GPUInternalError>> GPUInternalError::construct_impl(Utf16String const& message)
{
    return create(message);
}

}
