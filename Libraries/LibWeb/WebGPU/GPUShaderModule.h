/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUShaderModule.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::WebGPU {

WEBGPU_HANDLE_CLASS(GPUShaderModule, WGPUShaderModule, void get_compilation_info(GC::Ref<WebIDL::Promise>););

}
