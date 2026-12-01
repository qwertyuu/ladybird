/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/String.h>
#include <LibGC/Ptr.h>
#include <LibWeb/Bindings/GPUAdapter.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUAdapterInfo.h>
#include <LibWeb/WebGPU/GPUSupportedLimits.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::WebGPU {

using GPUDeviceDescriptor = Bindings::GPUDeviceDescriptor;

// https://www.w3.org/TR/webgpu/#gpuadapter
class GPUAdapter final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUAdapter, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUAdapter);

public:
    JS::Value features(JS::Realm&);
    GC::Ref<GPUSupportedLimits> limits(JS::Realm&);

    static GC::Ref<GPUAdapter> create(WGPUAdapter);
    virtual ~GPUAdapter() override;

    GC::Ref<GPUAdapterInfo> info() const { return *m_info; }
    bool is_fallback_adapter() const { return m_is_fallback; }
    void request_device(Optional<GPUDeviceDescriptor> const&, GC::Ref<WebIDL::Promise>);

    WGPUAdapter handle() const { return m_handle; }

private:
    explicit GPUAdapter(WGPUAdapter);
    virtual void visit_edges(Cell::Visitor&) override;

    WGPUAdapter m_handle { nullptr };
    GC::Ptr<GPUAdapterInfo> m_info;
    bool m_device_request_pending { false };
    bool m_is_consumed { false };
    bool m_is_fallback { false };
    GC::Ptr<JS::Object> m_features;
    GC::Ptr<GPUSupportedLimits> m_limits;
};

}
