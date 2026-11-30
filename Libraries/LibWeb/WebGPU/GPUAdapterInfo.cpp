/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUAdapterInfo.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUAdapterInfo);

GC::Ref<GPUAdapterInfo> GPUAdapterInfo::create(String vendor, String architecture, String device, String description)
{
    return GC::Heap::the().allocate<GPUAdapterInfo>(move(vendor), move(architecture), move(device), move(description));
}

}
