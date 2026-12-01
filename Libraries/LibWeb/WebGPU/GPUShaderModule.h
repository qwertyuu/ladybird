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

class GPUShaderModule final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUShaderModule, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUShaderModule);

public:
    static GC::Ref<GPUShaderModule> create(WGPUShaderModule, u32 immediate_data_size);
    virtual ~GPUShaderModule() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPUShaderModule handle() const { return m_handle; }
    u32 immediate_data_size() const { return m_immediate_data_size; }
    static u32 immediate_data_size_from_wgsl(StringView);
    void get_compilation_info(GC::Ref<WebIDL::Promise>);

private:
    GPUShaderModule(WGPUShaderModule handle, u32 immediate_data_size)
        : m_handle(handle)
        , m_immediate_data_size(immediate_data_size)
    {
    }

    WGPUShaderModule m_handle { nullptr };
    u32 m_immediate_data_size { 0 };
    Utf16String m_label;
};

}
