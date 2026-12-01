/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUCompilationInfo.h>
#include <LibWeb/WebGPU/GPUCompilationMessage.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUCompilationInfo);

GC::Ref<GPUCompilationInfo> GPUCompilationInfo::create(GC::RootVector<GC::Ref<GPUCompilationMessage>> messages)
{
    return GC::Heap::the().allocate<GPUCompilationInfo>(move(messages));
}

GPUCompilationInfo::GPUCompilationInfo(GC::RootVector<GC::Ref<GPUCompilationMessage>> messages)
{
    m_messages.ensure_capacity(messages.size());
    for (auto& message : messages)
        m_messages.append(message);
}

GC::RootVector<GC::Ref<GPUCompilationMessage>> GPUCompilationInfo::messages() const
{
    GC::RootVector<GC::Ref<GPUCompilationMessage>> messages;
    messages.ensure_capacity(m_messages.size());
    for (auto message : m_messages)
        messages.append(*message);
    return messages;
}

void GPUCompilationInfo::visit_edges(GC::Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    for (auto message : m_messages)
        visitor.visit(message);
}

}
