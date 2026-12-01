/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/HashTable.h>
#include <AK/Utf16FlyString.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

class WGSLLanguageFeatures final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(WGSLLanguageFeatures, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(WGSLLanguageFeatures);

public:
    static GC::Ref<WGSLLanguageFeatures> create(OrderedHashTable<Utf16FlyString>);

    OrderedHashTable<Utf16FlyString> const& features() const { return m_features; }
    bool has_feature(Utf16FlyString const& feature) const { return m_features.contains(feature); }

private:
    explicit WGSLLanguageFeatures(OrderedHashTable<Utf16FlyString> features)
        : m_features(move(features))
    {
    }

    virtual void visit_edges(Cell::Visitor& visitor) override { Base::visit_edges(visitor); }

    OrderedHashTable<Utf16FlyString> m_features;
};

}
