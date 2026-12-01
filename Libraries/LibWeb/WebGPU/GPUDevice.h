/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/NonnullRefPtr.h>
#include <AK/String.h>
#include <AK/Vector.h>
#include <LibCore/EventLoop.h>
#include <LibGC/Ptr.h>
#include <LibGC/Weak.h>
#include <LibWeb/Bindings/GPUDevice.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/DOM/EventTarget.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPUBindGroup.h>
#include <LibWeb/WebGPU/GPUBindGroupLayout.h>
#include <LibWeb/WebGPU/GPUBuffer.h>
#include <LibWeb/WebGPU/GPUCommandEncoder.h>
#include <LibWeb/WebGPU/GPUComputePipeline.h>
#include <LibWeb/WebGPU/GPUDeviceLostInfo.h>
#include <LibWeb/WebGPU/GPUPipelineLayout.h>
#include <LibWeb/WebGPU/GPUSupportedLimits.h>
#include <LibWeb/WebGPU/GPUQuerySet.h>
#include <LibWeb/WebGPU/GPURenderBundleEncoder.h>
#include <LibWeb/WebGPU/GPURenderPipeline.h>
#include <LibWeb/WebGPU/GPUSampler.h>
#include <LibWeb/WebGPU/GPUShaderModule.h>
#include <LibWeb/WebGPU/GPUTexture.h>
#include <LibWeb/WebGPU/GPUTextureView.h>
#include <LibWeb/WebIDL/ExceptionOr.h>
#include <LibWeb/WebIDL/Promise.h>
#include <memory>

namespace Web::WebGPU {

class GPUQueue;
class GPUError;
class GPUDevice;

class GPUDeviceErrorContext final : public std::enable_shared_from_this<GPUDeviceErrorContext> {
public:
    explicit GPUDeviceErrorContext(NonnullRefPtr<Core::WeakEventLoopReference> event_loop)
        : m_event_loop(move(event_loop))
    {
    }

    void set_device(GPUDevice&);
    void report(WGPUErrorType, ByteString);

private:
    struct PendingError {
        WGPUErrorType type;
        ByteString message;
    };

    NonnullRefPtr<Core::WeakEventLoopReference> m_event_loop;
    GC::Weak<GPUDevice> m_device;
    Vector<PendingError> m_pending_errors;
};

// https://www.w3.org/TR/webgpu/#gpudevice
class GPUDevice final : public DOM::EventTarget {
    WEB_WRAPPABLE(GPUDevice, DOM::EventTarget);
    GC_DECLARE_ALLOCATOR(GPUDevice);

public:
    GC::Ref<WebIDL::Promise> lost() const { return *m_lost_promise_capability; }
    void set_onuncapturederror(GC::Ptr<WebIDL::CallbackType>);
    GC::Ptr<WebIDL::CallbackType> onuncapturederror();

    JS::Value features(JS::Realm&);
    GC::Ref<GPUSupportedLimits> limits(JS::Realm&);

    static GC::Ref<GPUDevice> create(JS::Realm&, WGPUDevice, std::shared_ptr<GPUDeviceErrorContext>);
    virtual ~GPUDevice() override;

    Utf16String label() const { return m_label; }
    void set_label(Utf16String label) { m_label = move(label); }
    GC::Ref<GPUQueue> queue() const { return *m_queue; }
    void destroy();
    void push_error_scope(Bindings::GPUErrorFilter filter);
    void pop_error_scope(GC::Ref<WebIDL::Promise>);
    void dispatch_uncaptured_error(GC::Ref<GPUError>);
    void report_uncaptured_error(WGPUErrorType, ByteString);

    WebIDL::ExceptionOr<GC::Ref<GPUBuffer>> create_buffer(Bindings::GPUBufferDescriptor const&);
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
    bool is_destroyed() const { return m_is_destroyed; }
    void report_validation_error(ByteString message) { report_error_or_capture(WGPUErrorType_Validation, move(message)); }

private:
    struct SyntheticError {
        WGPUErrorType type;
        ByteString message;
    };

    GPUDevice(JS::Realm&, WGPUDevice, std::shared_ptr<GPUDeviceErrorContext>);
    virtual void visit_edges(Cell::Visitor&) override;
    void report_error_or_capture(WGPUErrorType, ByteString);

    GC::Ptr<JS::Realm> m_realm;
    std::shared_ptr<GPUDeviceErrorContext> m_error_context;
    WGPUDevice m_handle { nullptr };
    Utf16String m_label;
    GC::Ptr<GPUQueue> m_queue;
    GC::Ptr<WebIDL::Promise> m_lost_promise_capability;
    GC::Ptr<GPUDeviceLostInfo> m_lost_info;
    size_t m_error_scope_count { 0 };
    Vector<Bindings::GPUErrorFilter> m_error_scope_filters;
    Vector<bool> m_error_scope_uses_backend;
    Vector<Optional<SyntheticError>> m_synthetic_error_scope_errors;
    bool m_is_destroyed { false };
    bool m_is_creating_async_pipeline { false };
    GC::Ptr<JS::Object> m_features;
    GC::Ptr<GPUSupportedLimits> m_limits;
};

}
