/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/HTML/EventLoop/EventLoop.h>
#include <LibWeb/HTML/Scripting/TemporaryExecutionContext.h>
#include <LibWeb/Platform/ThreadPoolWork.h>
#include <LibWeb/WebGPU/Backend.h>
#include <LibWeb/WebGPU/GPU.h>
#include <LibWeb/WebGPU/GPUAdapter.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPU);

GC::Ref<GPU> GPU::create()
{
    return GC::Heap::the().allocate<GPU>();
}

struct AdapterRequestResult {
    WGPUAdapter adapter { nullptr };
    bool done { false };

    AdapterRequestResult() = default;
    AdapterRequestResult(AdapterRequestResult const&) = delete;
    AdapterRequestResult& operator=(AdapterRequestResult const&) = delete;
    AdapterRequestResult(AdapterRequestResult&& other)
        : adapter(exchange(other.adapter, nullptr))
        , done(other.done)
    {
    }
    ~AdapterRequestResult()
    {
        if (adapter)
            wgpuAdapterRelease(adapter);
    }

    WGPUAdapter take_adapter() { return exchange(adapter, nullptr); }
};

// https://www.w3.org/TR/webgpu/#dom-gpu-requestadapter
void GPU::request_adapter(Optional<GPURequestAdapterOptions> const& options, GC::Ref<WebIDL::Promise> promise)
{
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

    Platform::run_on_thread_pool<AdapterRequestResult>([backend_options] {
        auto instance = Backend::instance();
        AdapterRequestResult result;
        WGPURequestAdapterCallbackInfo callback_info = {};
        callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
        callback_info.callback = [](WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView, void* userdata1, void*) {
            auto& result = *static_cast<AdapterRequestResult*>(userdata1);
            if (status == WGPURequestAdapterStatus_Success)
                result.adapter = adapter;
            else if (adapter)
                wgpuAdapterRelease(adapter);
            result.done = true;
        };
        callback_info.userdata1 = &result;

        wgpuInstanceRequestAdapter(instance, &backend_options, callback_info);
        while (!result.done) {
            wgpuInstanceProcessEvents(instance);
            if (!result.done)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return result;
    }, [promise](AdapterRequestResult result) mutable {
        auto& realm = WebIDL::promise_realm(promise);
        auto& global_object = realm.global_object();
        if (auto handle = result.take_adapter()) {
            auto adapter = GPUAdapter::create(handle);
            HTML::queue_global_task(HTML::Task::Source::WebGPU, global_object,
                GC::create_function(GC::Heap::the(), GC::captures(promise, adapter), [](auto& promise, auto& adapter) {
                auto& realm = WebIDL::promise_realm(promise);
                HTML::TemporaryExecutionContext context { realm };
                WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, adapter));
            }));
        } else {
            HTML::queue_global_task(HTML::Task::Source::WebGPU, global_object,
                GC::create_function(GC::Heap::the(), GC::captures(promise), [](auto& promise) {
                    auto& realm = WebIDL::promise_realm(promise);
                    HTML::TemporaryExecutionContext context { realm };
                    WebIDL::resolve_promise(realm, promise, JS::js_null());
                }));
        }
    });
}

// https://www.w3.org/TR/webgpu/#dom-gpu-getpreferredcanvasformat
String GPU::get_preferred_canvas_format()
{
    return "bgra8unorm"_string;
}

GC::Ref<WGSLLanguageFeatures> GPU::wgsl_language_features()
{
    if (m_wgsl_language_features)
        return *m_wgsl_language_features;

    // wgpu-native's Naga frontend implements the packed dot-product builtins,
    // but its corresponding instance feature-query entry points are unimplemented.
    OrderedHashTable<Utf16FlyString> features;
    features.set("packed_4x8_integer_dot_product"_utf16_fly_string);
    features.set("unrestricted_pointer_parameters"_utf16_fly_string);
    // Do not expose buffer_view until bufferView/bufferArrayView pointer
    // lowering and backend validation are implemented. Naga currently only
    // supports the buffer type and bufferLength subset.
    // Naga 29 accepts these WGSL language features and the WebGPU backend lowers
    // their expressions and storage texture access modes.
    features.set("pointer_composite_access"_utf16_fly_string);
    features.set("readonly_and_readwrite_storage_textures"_utf16_fly_string);
    features.set("texture_formats_tier1"_utf16_fly_string);
    features.set("immediate_address_space"_utf16_fly_string);
    features.set("fragment_depth"_utf16_fly_string);
    features.set("subgroup_id"_utf16_fly_string);
    features.set("texture_and_sampler_let"_utf16_fly_string);
    features.set("linear_indexing"_utf16_fly_string);
    features.set("uniform_buffer_standard_layout"_utf16_fly_string);
    features.set("swizzle_assignment"_utf16_fly_string);
    features.set("subgroup_uniformity"_utf16_fly_string);
    m_wgsl_language_features = WGSLLanguageFeatures::create(move(features));
    return *m_wgsl_language_features;
}

}
