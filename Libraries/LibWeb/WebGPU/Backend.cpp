/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/Backend.h>

namespace Web::WebGPU::Backend {

WGPUInstance instance()
{
    static WGPUInstance s_instance = [] {
        WGPUInstanceDescriptor descriptor = {};
        return wgpuCreateInstance(&descriptor);
    }();
    return s_instance;
}

}
