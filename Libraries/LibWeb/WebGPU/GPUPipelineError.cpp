/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUPipelineError.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUPipelineError);

GC::Ref<GPUPipelineError> GPUPipelineError::create(Bindings::GPUPipelineErrorReason reason, Utf16String message)
{
    return GC::Heap::the().allocate<GPUPipelineError>(reason, move(message));
}

WebIDL::ExceptionOr<GC::Ref<GPUPipelineError>> GPUPipelineError::construct_impl(Optional<Utf16String> const& message, Bindings::GPUPipelineErrorInit const& options)
{
    return create(options.reason, message.value_or(Utf16String {}));
}

}
