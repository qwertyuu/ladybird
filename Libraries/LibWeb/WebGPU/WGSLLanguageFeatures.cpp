/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibJS/Runtime/PrimitiveString.h>
#include <LibJS/Runtime/Set.h>
#include <LibWeb/Bindings/WrapperWorld.h>
#include <LibWeb/WebGPU/BindingsGlue.h>
#include <LibWeb/WebGPU/WGSLLanguageFeatures.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(WGSLLanguageFeatures);

GC::Ref<WGSLLanguageFeatures> WGSLLanguageFeatures::create(OrderedHashTable<Utf16FlyString> features)
{
    return GC::Heap::the().allocate<WGSLLanguageFeatures>(move(features));
}

}

namespace Web::Bindings {

GC::Ref<JS::Set> setlike_entries(JS::Realm& realm, WrapperWorld const&, WebGPU::WGSLLanguageFeatures const& features)
{
    auto set = GC::make_root(JS::Set::create(realm));
    for (auto const& feature : features.features()) {
        auto value = GC::make_root(JS::PrimitiveString::create(realm.vm(), feature));
        set->set_add(JS::Value { value.ptr() });
    }
    return *set;
}

bool setlike_has(WebGPU::WGSLLanguageFeatures const& features, JS::Value value)
{
    VERIFY(value.is_string());
    return features.has_feature(Utf16FlyString::from_utf16(value.as_string().utf16_string_view()));
}

}
