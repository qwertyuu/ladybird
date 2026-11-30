/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUMapMode.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

class GPUMapMode final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUMapMode, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUMapMode);
};

}
