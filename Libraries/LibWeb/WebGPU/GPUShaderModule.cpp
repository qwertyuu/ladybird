/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/GPUShaderModule.h>
#include <LibJS/Runtime/Array.h>
#include <LibJS/Runtime/Object.h>
#include <LibJS/Runtime/PrimitiveString.h>
#include <LibWeb/WebIDL/DOMException.h>
#include <LibWeb/WebIDL/Promise.h>
#include <AK/Vector.h>

namespace Web::WebGPU {

WEBGPU_HANDLE_CLASS_IMPL(GPUShaderModule, wgpuShaderModuleRelease)

void GPUShaderModule::get_compilation_info(GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);
    // wgpu-native declares this API in webgpu.h but its implementation currently panics.
    // Return the empty message list for shader modules accepted by this backend until
    // wgpu-native provides compilation diagnostics through its C API.
    auto messages = MUST(JS::Array::create(realm, 0));
    MUST(messages->set_integrity_level(JS::Object::IntegrityLevel::Frozen));
    auto info = JS::Object::create(realm, realm.intrinsics().object_prototype());
    info->define_direct_property(Utf16FlyString::from_utf8("messages"sv), messages, JS::default_attributes);
    WebIDL::resolve_promise(realm, promise, info);
}

}
