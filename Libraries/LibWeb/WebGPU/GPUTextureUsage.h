/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUTextureUsage.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

class GPUTextureUsage final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUTextureUsage, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUTextureUsage);
};

}
