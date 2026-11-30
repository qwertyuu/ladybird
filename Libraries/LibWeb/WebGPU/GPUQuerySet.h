/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWeb/WebGPU/Backend.h>

namespace Web::WebGPU {

WEBGPU_HANDLE_CLASS(GPUQuerySet, WGPUQuerySet,
    Utf16String type() const { return wgpuQuerySetGetType(m_handle) == WGPUQueryType_Occlusion ? "occlusion"_utf16 : "timestamp"_utf16; }
    u32 count() const { return wgpuQuerySetGetCount(m_handle); }
    void destroy() { wgpuQuerySetDestroy(m_handle); });

}
