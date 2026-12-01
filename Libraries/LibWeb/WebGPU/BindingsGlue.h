/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibGC/Forward.h>
#include <LibJS/Forward.h>
#include <LibJS/Runtime/Value.h>
#include <LibWeb/Export.h>
#include <LibWeb/Forward.h>

namespace Web::WebGPU {
class WGSLLanguageFeatures;
}

namespace Web::Bindings {

WEB_API GC::Ref<JS::Set> setlike_entries(JS::Realm&, WrapperWorld const&, WebGPU::WGSLLanguageFeatures const&);
WEB_API bool setlike_has(WebGPU::WGSLLanguageFeatures const&, JS::Value);

}
