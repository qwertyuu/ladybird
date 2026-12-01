/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Heap.h>
#include <LibWeb/Bindings/GPUTextureView.h>
#include <LibWeb/WebGPU/Backend.h>

namespace Web::WebGPU {

class GPUTexture;

class GPUTextureView final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUTextureView, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUTextureView);

public:
    static GC::Ref<GPUTextureView> create(WGPUTextureView, u32 mip_level_count = 0, u32 sample_count = 0, Utf16String format = {}, Utf16String dimension = {}, bool from_destroyed_texture = false, GC::Ptr<GPUTexture> texture = {}, u32 base_mip_level = 0, u32 base_array_layer = 0, u32 array_layer_count = 1, Utf16String aspect = "all"_utf16, u32 usage = 0);
    virtual ~GPUTextureView() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    WGPUTextureView handle() const { return m_handle; }
    u32 mip_level_count() const { return m_mip_level_count; }
    u32 sample_count() const { return m_sample_count; }
    Utf16String format() const { return m_format; }
    Utf16String dimension() const { return m_dimension; }
    bool is_from_destroyed_texture() const;
    GC::Ptr<GPUTexture> texture() const { return m_texture; }
    u32 base_mip_level() const { return m_base_mip_level; }
    u32 base_array_layer() const { return m_base_array_layer; }
    u32 array_layer_count() const { return m_array_layer_count; }
    Utf16String const& aspect() const { return m_aspect; }
    u32 usage() const;

private:
    explicit GPUTextureView(WGPUTextureView handle, u32 mip_level_count, u32 sample_count, Utf16String format, Utf16String dimension, bool from_destroyed_texture, GC::Ptr<GPUTexture> texture, u32 base_mip_level, u32 base_array_layer, u32 array_layer_count, Utf16String aspect, u32 usage)
        : m_handle(handle)
        , m_mip_level_count(mip_level_count)
        , m_sample_count(sample_count)
        , m_format(move(format))
        , m_dimension(move(dimension))
        , m_from_destroyed_texture(from_destroyed_texture)
        , m_texture(texture)
        , m_base_mip_level(base_mip_level)
        , m_base_array_layer(base_array_layer)
        , m_array_layer_count(array_layer_count)
        , m_aspect(move(aspect))
        , m_usage(usage)
    {
    }
    virtual void visit_edges(Cell::Visitor&) override;

    WGPUTextureView m_handle { nullptr };
    u32 m_mip_level_count { 0 };
    u32 m_sample_count { 0 };
    Utf16String m_format;
    Utf16String m_dimension;
    bool m_from_destroyed_texture { false };
    GC::Ptr<GPUTexture> m_texture;
    u32 m_base_mip_level { 0 };
    u32 m_base_array_layer { 0 };
    u32 m_array_layer_count { 1 };
    Utf16String m_aspect;
    u32 m_usage { 0 };
    Utf16String m_label;
};

}
