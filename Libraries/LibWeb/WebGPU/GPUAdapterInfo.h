/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/String.h>
#include <LibGC/Ptr.h>
#include <LibWeb/Bindings/GPUAdapterInfo.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

// https://www.w3.org/TR/webgpu/#gpuadapterinfo
class GPUAdapterInfo final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUAdapterInfo, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUAdapterInfo);

public:
    static GC::Ref<GPUAdapterInfo> create(String vendor, String architecture, String device, String description);

    String vendor() const { return m_vendor; }
    String architecture() const { return m_architecture; }
    String device() const { return m_device; }
    String description() const { return m_description; }

private:
    GPUAdapterInfo(String vendor, String architecture, String device, String description)
        : m_vendor(move(vendor))
        , m_architecture(move(architecture))
        , m_device(move(device))
        , m_description(move(description))
    {
    }

    String m_vendor;
    String m_architecture;
    String m_device;
    String m_description;
};

}
