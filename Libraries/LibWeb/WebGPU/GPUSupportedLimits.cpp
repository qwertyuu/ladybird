/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUSupportedLimits.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUSupportedLimits);

GC::Ref<GPUSupportedLimits> GPUSupportedLimits::create(WGPULimits limits)
{
    return GC::Heap::the().allocate<GPUSupportedLimits>(limits);
}

}
