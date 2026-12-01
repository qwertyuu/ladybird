/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibJS/Runtime/Realm.h>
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
};

// https://www.w3.org/TR/webgpu/#dom-gpuadapter-requestdevice
void GPUAdapter::request_device(Optional<GPUDeviceDescriptor> const& descriptor, GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);

    WGPUDeviceDescriptor backend_descriptor = {};
    ByteString label;
    if (descriptor.has_value() && !descriptor->label.is_empty()) {
        label = descriptor->label.to_byte_string();
        backend_descriptor.label = Backend::string_view(label);
    }

    Vector<WGPUFeatureName> required_features;
    if (descriptor.has_value()) {
        for (auto const& feature : descriptor->required_features) {
            Optional<WGPUFeatureName> backend_feature;
            if (feature == "timestamp-query"_utf16)
                backend_feature = WGPUFeatureName_TimestampQuery;
            else if (feature == "primitive-index"_utf16)
                backend_feature = WGPUFeatureName_PrimitiveIndex;
            else if (feature == "core-features-and-limits"_utf16)
                continue;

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
    backend_descriptor.requiredFeatureCount = required_features.size();
    backend_descriptor.requiredFeatures = required_features.data();

    DeviceRequestResult result;
    WGPULimits required_limits = {};
    if (wgpuAdapterGetLimits(m_handle, &required_limits) == WGPUStatus_Success)
        backend_descriptor.requiredLimits = &required_limits;

    backend_descriptor.uncapturedErrorCallbackInfo.callback = [](WGPUDevice const*, WGPUErrorType, WGPUStringView message, void*, void*) {
        warnln("WebGPU error: {}", Backend::to_byte_string(message));
    };

    WGPURequestDeviceCallbackInfo callback_info = {};
    callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
    callback_info.callback = [](WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void* userdata1, void*) {
        auto* result = static_cast<DeviceRequestResult*>(userdata1);
        result->done = true;
        if (status == WGPURequestDeviceStatus_Success)
            result->device = device;
        else
            result->message = Backend::to_byte_string(message);
    };
    callback_info.userdata1 = &result;

    wgpuAdapterRequestDevice(m_handle, &backend_descriptor, callback_info);
    Backend::wait_for(result.done);

    if (!result.device) {
        auto message = String::from_byte_string(result.message).value_or("Failed to create device"_string);
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, Utf16String::from_utf8(message)));
        return;
    }

    WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, GPUDevice::create(realm, result.device)));
}

JS::Value GPUAdapter::features(JS::Realm& realm)
{
    if (!m_features)
        m_features = make_supported_features(realm, m_handle);
    return m_features.ptr();
}

JS::Value GPUAdapter::limits(JS::Realm& realm)
{
    if (!m_limits) {
        WGPULimits backend_limits = {};
        wgpuAdapterGetLimits(m_handle, &backend_limits);
        m_limits = make_supported_limits(realm, backend_limits);
    }
    return m_limits.ptr();
}

}
