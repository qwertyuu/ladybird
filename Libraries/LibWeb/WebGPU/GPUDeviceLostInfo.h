/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/String.h>
#include <LibWeb/Bindings/GPUDeviceLostInfo.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

class GPUDeviceLostInfo final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUDeviceLostInfo, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUDeviceLostInfo);

public:
    static GC::Ref<GPUDeviceLostInfo> create(Bindings::GPUDeviceLostReason reason, String message);

    Bindings::GPUDeviceLostReason reason() const { return m_reason; }
    String message() const { return m_message; }

private:
    GPUDeviceLostInfo(Bindings::GPUDeviceLostReason reason, String message)
        : m_reason(reason)
        , m_message(move(message))
    {
    }

    Bindings::GPUDeviceLostReason m_reason;
    String m_message;
};

}
