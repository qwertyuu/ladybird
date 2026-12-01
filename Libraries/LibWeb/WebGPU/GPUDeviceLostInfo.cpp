/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUDeviceLostInfo.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUDeviceLostInfo);

GC::Ref<GPUDeviceLostInfo> GPUDeviceLostInfo::create(Bindings::GPUDeviceLostReason reason, String message)
{
    return GC::Heap::the().allocate<GPUDeviceLostInfo>(move(reason), move(message));
}

}
