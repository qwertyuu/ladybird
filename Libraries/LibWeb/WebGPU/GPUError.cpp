/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUError.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUError);

GPUError::~GPUError() = default;

}
