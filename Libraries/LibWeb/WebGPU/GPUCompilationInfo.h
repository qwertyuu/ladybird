/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>
#include <LibGC/Cell.h>
#include <LibGC/Ptr.h>
#include <LibGC/RootVector.h>
#include <LibWeb/Bindings/GPUCompilationInfo.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

class GPUCompilationMessage;

class GPUCompilationInfo final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUCompilationInfo, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUCompilationInfo);

public:
    static GC::Ref<GPUCompilationInfo> create(GC::RootVector<GC::Ref<GPUCompilationMessage>>);

    GC::RootVector<GC::Ref<GPUCompilationMessage>> messages() const;

private:
    explicit GPUCompilationInfo(GC::RootVector<GC::Ref<GPUCompilationMessage>> messages);
    virtual void visit_edges(GC::Cell::Visitor&) override;

    Vector<GC::Ptr<GPUCompilationMessage>> m_messages;
};

}
