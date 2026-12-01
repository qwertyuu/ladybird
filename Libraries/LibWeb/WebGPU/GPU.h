/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Optional.h>
#include <LibGC/Ptr.h>
#include <LibJS/Runtime/Object.h>
#include <LibJS/Runtime/Realm.h>
#include <LibWeb/Bindings/GPU.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/WGSLLanguageFeatures.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::WebGPU {

using GPURequestAdapterOptions = Bindings::GPURequestAdapterOptions;

// https://www.w3.org/TR/webgpu/#gpu-interface
class GPU final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPU, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPU);

public:
    static GC::Ref<GPU> create();

    void request_adapter(Optional<GPURequestAdapterOptions> const&, GC::Ref<WebIDL::Promise>);
    String get_preferred_canvas_format();
    GC::Ref<WGSLLanguageFeatures> wgsl_language_features();

private:
    GPU() = default;
    virtual void visit_edges(Cell::Visitor& visitor) override
    {
        Base::visit_edges(visitor);
        visitor.visit(m_wgsl_language_features);
    }
    GC::Ptr<WGSLLanguageFeatures> m_wgsl_language_features;
};

}
