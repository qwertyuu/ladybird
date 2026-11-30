/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/ByteString.h>
#include <AK/StringView.h>
#include <LibJS/Runtime/Value.h>
#include <LibWeb/Bindings/HostDefined.h>
#include <LibWeb/Bindings/Wrappable.h>
#include <LibWeb/Bindings/WrapperWorld.h>
#include <chrono>
#include <thread>
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

namespace Web::WebGPU::Backend {

// The process-wide wgpu-native instance. All WebGPU objects of this process share it.
WGPUInstance instance();

inline WGPUStringView string_view(StringView view)
{
    return WGPUStringView { view.characters_without_null_termination(), view.length() };
}

inline ByteString to_byte_string(WGPUStringView view)
{
    if (!view.data)
        return {};
    if (view.length == WGPU_STRLEN)
        return ByteString(StringView { view.data, __builtin_strlen(view.data) });
    return ByteString(StringView { view.data, view.length });
}

// wgpu-native does not implement wgpuInstanceWaitAny, so process events until the callback has run.
inline void wait_for(bool const& done)
{
    while (!done) {
        wgpuInstanceProcessEvents(instance());
        if (!done)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

template<typename T>
JS::Value wrap_value(JS::Realm& realm, GC::Ref<T> object)
{
    return Bindings::wrap(Bindings::host_defined_wrapper_world(realm), realm, object);
}

}

// Boilerplate for the many WebGPU objects that only own one reference-counted wgpu-native handle and a label.
#define WEBGPU_HANDLE_CLASS(Name, HandleType, Extra)                                  \
    class Name final : public Bindings::GCAllocatedWrappable {                        \
        WEB_WRAPPABLE(Name, Bindings::GCAllocatedWrappable);                          \
        GC_DECLARE_ALLOCATOR(Name);                                                   \
                                                                                      \
    public:                                                                           \
        static GC::Ref<Name> create(HandleType handle);                               \
        virtual ~Name() override;                                                     \
        Utf16String label() const { return m_label; }                                 \
        void set_label(Utf16String label) { m_label = move(label); }                  \
        HandleType handle() const { return m_handle; }                                \
        Extra                                                                         \
                                                                                      \
    private:                                                                          \
        explicit Name(HandleType handle)                                              \
            : m_handle(handle)                                                        \
        {                                                                             \
        }                                                                             \
        HandleType m_handle { nullptr };                                              \
        Utf16String m_label;                                                          \
    }

#define WEBGPU_HANDLE_CLASS_IMPL(Name, ReleaseFunction)           \
    GC_DEFINE_ALLOCATOR(Name);                                    \
    GC::Ref<Name> Name::create(decltype(Name::m_handle) handle)   \
    {                                                             \
        return GC::Heap::the().allocate<Name>(handle);            \
    }                                                             \
    Name::~Name()                                                 \
    {                                                             \
        if (m_handle)                                             \
            ReleaseFunction(m_handle);                            \
    }
