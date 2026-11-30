/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibJS/Runtime/PrimitiveString.h>
#include <LibJS/Runtime/Set.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPU.h>
#include <LibWeb/WebGPU/GPUAdapter.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPU);

GC::Ref<GPU> GPU::create()
{
    return GC::Heap::the().allocate<GPU>();
}

struct AdapterRequestResult {
    WGPUAdapter adapter { nullptr };
    bool done { false };
};

// https://www.w3.org/TR/webgpu/#dom-gpu-requestadapter
void GPU::request_adapter(Optional<GPURequestAdapterOptions> const& options, GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);

    WGPURequestAdapterOptions backend_options = {};
    backend_options.featureLevel = WGPUFeatureLevel_Core;
    backend_options.powerPreference = WGPUPowerPreference_Undefined;
    if (options.has_value()) {
        if (options->power_preference.has_value()) {
            if (options->power_preference.value() == "high-performance"sv)
                backend_options.powerPreference = WGPUPowerPreference_HighPerformance;
            else if (options->power_preference.value() == "low-power"sv)
                backend_options.powerPreference = WGPUPowerPreference_LowPower;
        }
        backend_options.forceFallbackAdapter = options->force_fallback_adapter ? 1 : 0;
    }

    AdapterRequestResult result;
    WGPURequestAdapterCallbackInfo callback_info = {};
    callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
    callback_info.callback = [](WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView, void* userdata1, void*) {
        auto* result = static_cast<AdapterRequestResult*>(userdata1);
        if (status == WGPURequestAdapterStatus_Success)
            result->adapter = adapter;
        result->done = true;
    };
    callback_info.userdata1 = &result;

    wgpuInstanceRequestAdapter(Backend::instance(), &backend_options, callback_info);
    Backend::wait_for(result.done);

    // https://www.w3.org/TR/webgpu/#dom-gpu-requestadapter step: no adapter available resolves with null.
    if (!result.adapter) {
        WebIDL::resolve_promise(realm, promise, JS::js_null());
        return;
    }

    WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, GPUAdapter::create(result.adapter)));
}

// https://www.w3.org/TR/webgpu/#dom-gpu-getpreferredcanvasformat
String GPU::get_preferred_canvas_format()
{
    return "bgra8unorm"_string;
}

JS::Value GPU::wgsl_language_features(JS::Realm& realm)
{
    if (!m_wgsl_language_features) {
        auto features = JS::Set::create(realm);
        // wgpu-native's Naga frontend implements the packed dot-product builtins,
        // but the corresponding instance feature-query entry points are unimplemented.
        features->set_add(JS::PrimitiveString::create(realm.vm(), "packed_4x8_integer_dot_product"_utf16));
        m_wgsl_language_features = features;
    }
    return m_wgsl_language_features.ptr();
}

}
