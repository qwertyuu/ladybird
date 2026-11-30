/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUBufferUsage.h>
#include <LibWeb/WebGPU/GPUMapMode.h>
#include <LibWeb/WebGPU/GPUShaderStage.h>
#include <LibWeb/WebGPU/GPUTextureUsage.h>
#include <LibWeb/WebGPU/GPUColorWrite.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUBufferUsage);
GC_DEFINE_ALLOCATOR(GPUMapMode);
GC_DEFINE_ALLOCATOR(GPUShaderStage);
GC_DEFINE_ALLOCATOR(GPUTextureUsage);
GC_DEFINE_ALLOCATOR(GPUColorWrite);

}
