/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/String.h>
#include <LibGC/Ptr.h>
#include <LibWeb/Bindings/GPUDevice.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBindGroup.h>
#include <LibWeb/WebGPU/GPUBindGroupLayout.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUCommandEncoder.h>
#include <LibWeb/WebGPU/GPUComputePipeline.h>
#include <LibWeb/WebGPU/GPUPipelineLayout.h>
#include <LibWeb/WebGPU/GPURenderPipeline.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUDeviceLostInfo.h>
#include <LibWeb/WebGPU/GPUSampler.h>
#include <LibWeb/WebGPU/GPUShaderModule.h>
#include <LibWeb/WebGPU/GPUTextureView.h>
#include <LibWeb/WebGPU/GPUQuerySet.h>
#include <LibWeb/WebGPU/GPURenderBundleEncoder.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::WebGPU {

class GPUQueue;

// https://www.w3.org/TR/webgpu/#gpudevice
class GPUDevice final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUDevice, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUDevice);

public:
    // FIXME: Make GPUDevice a real EventTarget. For now listeners are accepted and ignored, and uncaptured errors are
    //        only logged.
    GC::Ref<WebIDL::Promise> lost() const { return *m_lost_promise_capability; }
    void add_event_listener(Utf16String const&, JS::Value, Optional<JS::Value> const&) { }
    void remove_event_listener(Utf16String const&, JS::Value, Optional<JS::Value> const&) { }

    JS::Value features(JS::Realm&);
    JS::Value limits(JS::Realm&);

    static GC::Ref<GPUDevice> create(JS::Realm&, WGPUDevice);
    virtual ~GPUDevice() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    GC::Ref<GPUQueue> queue() const { return *m_queue; }
    void destroy();
    void push_error_scope(Utf16String const& filter);
    void pop_error_scope(GC::Ref<WebIDL::Promise>);

    GC::Ref<GPUBuffer> create_buffer(Bindings::GPUBufferDescriptor const&);
    GC::Ref<GPUShaderModule> create_shader_module(Bindings::GPUShaderModuleDescriptor const&);
    GC::Ref<GPUBindGroupLayout> create_bind_group_layout(Bindings::GPUBindGroupLayoutDescriptor const&);
    GC::Ref<GPUPipelineLayout> create_pipeline_layout(Bindings::GPUPipelineLayoutDescriptor const&);
    GC::Ref<GPUBindGroup> create_bind_group(Bindings::GPUBindGroupDescriptor const&);
    GC::Ref<GPUComputePipeline> create_compute_pipeline(Bindings::GPUComputePipelineDescriptor const&);
    GC::Ref<GPUTexture> create_texture(Bindings::GPUTextureDescriptor const&);
    GC::Ref<GPUTextureView> import_external_texture(Bindings::GPUExternalTextureDescriptor const&);
    GC::Ref<GPUSampler> create_sampler(Bindings::GPUSamplerDescriptor const&);
    GC::Ref<GPURenderPipeline> create_render_pipeline(Bindings::GPURenderPipelineDescriptor const&);
    void create_render_pipeline_async(Bindings::GPURenderPipelineDescriptor const&, GC::Ref<WebIDL::Promise>);
    void create_compute_pipeline_async(Bindings::GPUComputePipelineDescriptor const&, GC::Ref<WebIDL::Promise>);
    GC::Ref<GPUCommandEncoder> create_command_encoder(Bindings::GPUCommandEncoderDescriptor const&);
    GC::Ref<GPUQuerySet> create_query_set(Bindings::GPUQuerySetDescriptor const&);
    GC::Ref<GPURenderBundleEncoder> create_render_bundle_encoder(Bindings::GPURenderBundleEncoderDescriptor const&);

    WGPUDevice handle() const { return m_handle; }

private:
    GPUDevice(JS::Realm&, WGPUDevice);
    virtual void visit_edges(Cell::Visitor&) override;

    GC::Ptr<JS::Realm> m_realm;
    WGPUDevice m_handle { nullptr };
    Utf16String m_label;
    GC::Ptr<GPUQueue> m_queue;
    GC::Ptr<WebIDL::Promise> m_lost_promise_capability;
    GC::Ptr<GPUDeviceLostInfo> m_lost_info;
    bool m_is_destroyed { false };
    GC::Ptr<JS::Object> m_features;
    GC::Ptr<JS::Object> m_limits;
};

}
