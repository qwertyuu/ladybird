/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Vector.h>
#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUBindGroupLayout.h>
#include <LibWeb/WebGPU/Backend.h>

namespace Web::WebGPU {

class GPUBindGroupLayout final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUBindGroupLayout, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUBindGroupLayout);

public:
    static GC::Ref<GPUBindGroupLayout> create(WGPUBindGroupLayout, Vector<u32> external_texture_bindings = {}, Vector<u32> storage_texture_bindings = {}, Vector<u32> writable_storage_texture_bindings = {});
    virtual ~GPUBindGroupLayout() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPUBindGroupLayout handle() const { return m_handle; }
    bool is_external_texture_binding(u32 binding) const { return m_external_texture_bindings.find(binding) != m_external_texture_bindings.end(); }
    bool is_writable_storage_texture_binding(u32 binding) const { return m_writable_storage_texture_bindings.find(binding) != m_writable_storage_texture_bindings.end(); }
    bool is_storage_texture_binding(u32 binding) const { return m_storage_texture_bindings.find(binding) != m_storage_texture_bindings.end(); }

private:
    explicit GPUBindGroupLayout(WGPUBindGroupLayout handle, Vector<u32> external_texture_bindings, Vector<u32> storage_texture_bindings, Vector<u32> writable_storage_texture_bindings)
        : m_handle(handle)
        , m_external_texture_bindings(move(external_texture_bindings))
        , m_writable_storage_texture_bindings(move(writable_storage_texture_bindings))
        , m_storage_texture_bindings(move(storage_texture_bindings))
    {
    }

    WGPUBindGroupLayout m_handle { nullptr };
    Vector<u32> m_external_texture_bindings;
    Vector<u32> m_writable_storage_texture_bindings;
    Vector<u32> m_storage_texture_bindings;
    Utf16String m_label;
};

}
