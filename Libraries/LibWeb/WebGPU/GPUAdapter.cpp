/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibJS/Runtime/Realm.h>
#include <LibWeb/HTML/EventLoop/EventLoop.h>
#include <LibWeb/HTML/Scripting/TemporaryExecutionContext.h>
#include <LibWeb/Platform/ThreadPoolWork.h>
#include <LibWeb/WebGPU/GPUAdapter.h>
#include <LibWeb/WebGPU/GPUDevice.h>
#include <LibWeb/WebIDL/DOMException.h>

#include <LibWeb/WebGPU/SupportedObjects.h>

#include <AK/Format.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUAdapter);

GC::Ref<GPUAdapter> GPUAdapter::create(WGPUAdapter handle)
{
    return GC::Heap::the().allocate<GPUAdapter>(handle);
}

GPUAdapter::GPUAdapter(WGPUAdapter handle)
    : m_handle(handle)
{
    WGPUAdapterInfo info = {};
    wgpuAdapterGetInfo(m_handle, &info);
    auto to_string = [](WGPUStringView view) {
        return String::from_byte_string(Backend::to_byte_string(view)).value_or(String {});
    };
    m_info = GPUAdapterInfo::create(to_string(info.vendor), to_string(info.architecture), to_string(info.device), to_string(info.description));
    m_is_fallback = info.adapterType == WGPUAdapterType_CPU;
    wgpuAdapterInfoFreeMembers(info);
}

GPUAdapter::~GPUAdapter()
{
    if (m_handle)
        wgpuAdapterRelease(m_handle);
}

void GPUAdapter::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_features);
    visitor.visit(m_limits);
    visitor.visit(m_info);
}

struct DeviceRequestResult {
    bool done { false };
    WGPUDevice device { nullptr };
    ByteString message;
    std::shared_ptr<GPUDeviceErrorContext> error_context;

    DeviceRequestResult() = default;
    DeviceRequestResult(DeviceRequestResult const&) = delete;
    DeviceRequestResult& operator=(DeviceRequestResult const&) = delete;
    DeviceRequestResult(DeviceRequestResult&& other)
        : done(other.done)
        , device(exchange(other.device, nullptr))
        , message(move(other.message))
        , error_context(move(other.error_context))
    {
    }
    ~DeviceRequestResult()
    {
        if (device)
            wgpuDeviceRelease(device);
    }

    WGPUDevice take_device() { return exchange(device, nullptr); }
};

static bool set_required_limit(WGPULimits& limits, Utf16String const& key, u64 value)
{
#define GPU_LIMIT_U32(name, default_value)                                        \
    if (key == Utf16String::from_utf8(StringView { #name, sizeof(#name) - 1 })) { \
        if (value >= NumericLimits<u32>::max())                                   \
            return false;                                                         \
        limits.name = static_cast<u32>(max<u64>(value, default_value));           \
        return true;                                                              \
    }
#define GPU_LIMIT_U64(name, default_value)                                        \
    if (key == Utf16String::from_utf8(StringView { #name, sizeof(#name) - 1 })) { \
        if (value >= NumericLimits<u64>::max())                                   \
            return false;                                                         \
        limits.name = max<u64>(value, default_value);                             \
        return true;                                                              \
    }
#define GPU_ALIGNMENT_LIMIT(name, default_value)                                            \
    if (key == Utf16String::from_utf8(StringView { #name, sizeof(#name) - 1 })) {           \
        if (value >= NumericLimits<u32>::max() || value == 0 || (value & (value - 1)) != 0) \
            return false;                                                                   \
        limits.name = static_cast<u32>(min<u64>(value, default_value));                     \
        return true;                                                                        \
    }
#define GPU_STAGE_LIMIT(name, backend_name, default_value)                        \
    if (key == Utf16String::from_utf8(StringView { #name, sizeof(#name) - 1 })) { \
        if (value >= NumericLimits<u32>::max())                                   \
            return false;                                                         \
        limits.backend_name = static_cast<u32>(max<u64>(value, default_value));   \
        return true;                                                              \
    }

    GPU_LIMIT_U32(maxTextureDimension1D, 8192)
    GPU_LIMIT_U32(maxTextureDimension2D, 8192)
    GPU_LIMIT_U32(maxTextureDimension3D, 2048)
    GPU_LIMIT_U32(maxTextureArrayLayers, 256)
    GPU_LIMIT_U32(maxBindGroups, 4)
    GPU_LIMIT_U32(maxBindGroupsPlusVertexBuffers, 24)
    GPU_LIMIT_U32(maxBindingsPerBindGroup, 1000)
    GPU_LIMIT_U32(maxDynamicUniformBuffersPerPipelineLayout, 8)
    GPU_LIMIT_U32(maxDynamicStorageBuffersPerPipelineLayout, 4)
    GPU_LIMIT_U32(maxSampledTexturesPerShaderStage, 16)
    GPU_LIMIT_U32(maxSamplersPerShaderStage, 16)
    GPU_LIMIT_U32(maxStorageBuffersPerShaderStage, 8)
    GPU_STAGE_LIMIT(maxStorageBuffersInVertexStage, maxStorageBuffersPerShaderStage, 8)
    GPU_STAGE_LIMIT(maxStorageBuffersInFragmentStage, maxStorageBuffersPerShaderStage, 8)
    GPU_LIMIT_U32(maxStorageTexturesPerShaderStage, 4)
    GPU_STAGE_LIMIT(maxStorageTexturesInVertexStage, maxStorageTexturesPerShaderStage, 4)
    GPU_STAGE_LIMIT(maxStorageTexturesInFragmentStage, maxStorageTexturesPerShaderStage, 4)
    GPU_LIMIT_U32(maxUniformBuffersPerShaderStage, 12)
    GPU_LIMIT_U64(maxUniformBufferBindingSize, 65536)
    GPU_LIMIT_U64(maxStorageBufferBindingSize, 134217728)
    GPU_ALIGNMENT_LIMIT(minUniformBufferOffsetAlignment, 256)
    GPU_ALIGNMENT_LIMIT(minStorageBufferOffsetAlignment, 256)
    GPU_LIMIT_U32(maxVertexBuffers, 8)
    GPU_LIMIT_U64(maxBufferSize, 268435456)
    GPU_LIMIT_U32(maxVertexAttributes, 16)
    GPU_LIMIT_U32(maxVertexBufferArrayStride, 2048)
    GPU_LIMIT_U32(maxInterStageShaderVariables, 16)
    GPU_LIMIT_U32(maxColorAttachments, 8)
    GPU_LIMIT_U32(maxColorAttachmentBytesPerSample, 32)
    GPU_LIMIT_U32(maxComputeWorkgroupStorageSize, 16384)
    GPU_LIMIT_U32(maxComputeInvocationsPerWorkgroup, 256)
    GPU_LIMIT_U32(maxComputeWorkgroupSizeX, 256)
    GPU_LIMIT_U32(maxComputeWorkgroupSizeY, 256)
    GPU_LIMIT_U32(maxComputeWorkgroupSizeZ, 64)
    GPU_LIMIT_U32(maxComputeWorkgroupsPerDimension, 65535)
    GPU_LIMIT_U32(maxImmediateSize, 64)

#undef GPU_LIMIT_U32
#undef GPU_LIMIT_U64
#undef GPU_ALIGNMENT_LIMIT
#undef GPU_STAGE_LIMIT
    return false;
}

// https://www.w3.org/TR/webgpu/#dom-gpuadapter-requestdevice
void GPUAdapter::request_device(Optional<GPUDeviceDescriptor> const& descriptor, GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);

    ByteString label;
    if (descriptor.has_value() && !descriptor->label.is_empty()) {
        label = descriptor->label.to_byte_string();
    }

    Vector<WGPUFeatureName> required_features;
    if (descriptor.has_value()) {
        for (auto const& feature : descriptor->required_features) {
            if (feature == "core-features-and-limits"_utf16)
                continue;
            auto backend_feature = backend_feature_name(feature);

            // WebGPU rejects a device request when it asks for a feature that
            // the adapter does not advertise. Silently dropping unknown or
            // unavailable features creates a device with weaker capabilities
            // than the page requested.
            if (!backend_feature.has_value() || !wgpuAdapterHasFeature(m_handle, *backend_feature)) {
                auto name = feature.to_utf8();
                WebIDL::reject_promise(realm, promise, JS::TypeError::create(realm, Utf16String::formatted("Unsupported feature: {}", name)));
                return;
            }
            required_features.append(*backend_feature);
        }
    }
    // WebGPU exposes maxImmediateSize as a core limit. wgpu-native gates the
    // corresponding pipeline-layout field behind this native feature.
    required_features.append(static_cast<WGPUFeatureName>(WGPUNativeFeature_Immediates));

    WGPULimits required_limits = WGPU_LIMITS_INIT;
    // Keep the device's default at the WebGPU minimum until oversized buffer
    // allocations can be handled without wgpu-native reporting false validation
    // errors for its advertised 1 TiB maximum.
    required_limits.maxBufferSize = 268435456;
    required_limits.maxStorageBufferBindingSize = 134217728;
    // The current WebGPU specification defines a 64-byte default for
    // maxImmediateSize. wgpu-native still defaults this limit to zero, so
    // request the required WebGPU default explicitly for every device.
    required_limits.maxImmediateSize = 64;
    if (descriptor.has_value() && descriptor->required_limits.has_value()) {
        for (auto const& [key, limit] : *descriptor->required_limits) {
            if (limit.has<Empty>())
                continue;
            auto value = limit.get<WebIDL::UnsignedLongLong>();
            bool exceeds_webgpu_binding_limit =
                (key == "maxSampledTexturesPerShaderStage"_utf16 && value > 16)
                || (key == "maxSamplersPerShaderStage"_utf16 && value > 16)
                || (key == "maxStorageBuffersPerShaderStage"_utf16 && value > 8)
                || (key == "maxStorageBuffersInVertexStage"_utf16 && value > 8)
                || (key == "maxStorageBuffersInFragmentStage"_utf16 && value > 8)
                || (key == "maxStorageTexturesPerShaderStage"_utf16 && value > 4)
                || (key == "maxStorageTexturesInVertexStage"_utf16 && value > 4)
                || (key == "maxStorageTexturesInFragmentStage"_utf16 && value > 4)
                || (key == "maxUniformBuffersPerShaderStage"_utf16 && value > 12);
            if (((key == "maxBufferSize"_utf16 && value > 268435456)
                    || (key == "maxStorageBufferBindingSize"_utf16 && value > 134217728))
                || exceeds_webgpu_binding_limit
                || !set_required_limit(required_limits, key, value)) {
                WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, Utf16String::formatted("Invalid required limit: {} ({})", key, limit.get<WebIDL::UnsignedLongLong>())));
                return;
            }
        }
    }

    if (m_is_consumed || m_device_request_pending) {
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, "Adapter has already been used to create a device"_utf16));
        return;
    }
    m_device_request_pending = true;

    auto adapter = m_handle;
    wgpuAdapterAddRef(adapter);
    auto error_context = std::make_shared<GPUDeviceErrorContext>(Core::EventLoop::current_weak());
    Platform::run_on_thread_pool<DeviceRequestResult>([adapter, label = move(label), required_features = move(required_features), required_limits, error_context]() mutable {
        ScopeGuard release_adapter = [&] { wgpuAdapterRelease(adapter); };
        WGPUDeviceDescriptor backend_descriptor = {};
        if (!label.is_empty())
            backend_descriptor.label = Backend::string_view(label);
        backend_descriptor.requiredFeatureCount = required_features.size();
        backend_descriptor.requiredFeatures = required_features.data();
        backend_descriptor.requiredLimits = &required_limits;
        backend_descriptor.uncapturedErrorCallbackInfo.callback = [](WGPUDevice const*, WGPUErrorType type, WGPUStringView message, void* userdata1, void*) {
            auto& context = *static_cast<GPUDeviceErrorContext*>(userdata1);
            context.report(type, Backend::to_byte_string(message));
        };
        backend_descriptor.uncapturedErrorCallbackInfo.userdata1 = error_context.get();

        DeviceRequestResult result;
        result.error_context = error_context;
        WGPURequestDeviceCallbackInfo callback_info = {};
        callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
        callback_info.callback = [](WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void* userdata1, void*) {
            auto& result = *static_cast<DeviceRequestResult*>(userdata1);
            result.done = true;
            if (status == WGPURequestDeviceStatus_Success)
                result.device = device;
            else {
                if (device)
                    wgpuDeviceRelease(device);
                result.message = Backend::to_byte_string(message);
            }
        };
        callback_info.userdata1 = &result;

        auto instance = Backend::instance();
        wgpuAdapterRequestDevice(adapter, &backend_descriptor, callback_info);
        while (!result.done) {
            wgpuInstanceProcessEvents(instance);
            if (!result.done)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return result; }, [promise, adapter_object = GC::Ref { *this }](DeviceRequestResult result) mutable {
        adapter_object->m_device_request_pending = false;
        if (result.device)
            adapter_object->m_is_consumed = true;
        auto& realm = WebIDL::promise_realm(promise);
        HTML::TemporaryExecutionContext context { realm };
        GC::Ptr<GPUDevice> device;
        if (result.device)
            device = GPUDevice::create(realm, result.take_device(), move(result.error_context));
        auto error_message = move(result.message);
        auto& global_object = realm.global_object();
        HTML::queue_global_task(HTML::Task::Source::WebGPU, global_object,
            GC::create_function(GC::Heap::the(), GC::captures(promise, device, move(error_message)), [](auto& promise, auto& device, auto& error_message) {
                auto& realm = WebIDL::promise_realm(promise);
                HTML::TemporaryExecutionContext context { realm };
                if (!device) {
                    auto message = String::from_byte_string(error_message).value_or("Failed to create device"_string);
                    WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, Utf16String::from_utf8(message)));
                    return;
                }
                WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, GC::Ref { *device }));
            })); });
}

JS::Value GPUAdapter::features(JS::Realm& realm)
{
    if (!m_features)
        m_features = make_supported_features(realm, m_handle);
    return m_features.ptr();
}

GC::Ref<GPUSupportedLimits> GPUAdapter::limits(JS::Realm& realm)
{
    if (!m_limits) {
        WGPULimits backend_limits = WGPU_LIMITS_INIT;
        wgpuAdapterGetLimits(m_handle, &backend_limits);
        m_limits = make_supported_limits(realm, backend_limits);
    }
    return *m_limits;
}

}
