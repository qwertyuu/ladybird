/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/StringBuilder.h>
#include <AK/Vector.h>
#include <LibJS/Runtime/Array.h>
#include <LibJS/Runtime/Object.h>
#include <LibJS/Runtime/PrimitiveString.h>
#include <LibWeb/WebGPU/GPUShaderModule.h>
#include <LibWeb/WebIDL/DOMException.h>
#include <LibWeb/WebIDL/Promise.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUShaderModule);

GC::Ref<GPUShaderModule> GPUShaderModule::create(WGPUShaderModule handle, u32 immediate_data_size)
{
    return GC::Heap::the().allocate<GPUShaderModule>(handle, immediate_data_size);
}

GPUShaderModule::~GPUShaderModule()
{
    if (m_handle)
        wgpuShaderModuleRelease(m_handle);
}

static u32 align_to(u32 value, u32 alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}

// wgpu-native 29 does not validate an entry point's immediate-data footprint
// against the selected pipeline layout. Recover the common WGSL scalar/vector
// and struct footprints here so pipeline creation can enforce that invariant.
// Unsupported type forms return zero and remain subject to backend validation.
u32 GPUShaderModule::immediate_data_size_from_wgsl(StringView source)
{
    auto declaration = source.find("var<immediate>"sv);
    if (!declaration.has_value())
        return 0;
    auto colon = source.find(':', *declaration);
    if (!colon.has_value())
        return 0;
    auto type_start = *colon + 1;
    while (type_start < source.length() && is_ascii_space(source[type_start]))
        ++type_start;
    auto type_end = type_start;
    while (type_end < source.length() && source[type_end] != ';' && !is_ascii_space(source[type_end]))
        ++type_end;
    auto type_name = source.substring_view(type_start, type_end - type_start);

    auto scalar_size = [](StringView type) -> u32 {
        if (type == "f16"sv)
            return 2;
        if (type == "f32"sv || type == "i32"sv || type == "u32"sv)
            return 4;
        return 0;
    };
    if (auto size = scalar_size(type_name); size)
        return size;

    auto vector_or_matrix_size = [&](StringView type) -> u32 {
        if (type.length() < 7 || !type.starts_with("vec"sv))
            return 0;
        auto dimension = type[3] - '0';
        if (dimension < 2 || dimension > 4 || type[4] != '<' || type[type.length() - 1] != '>')
            return 0;
        auto component_size = scalar_size(type.substring_view(5, type.length() - 6));
        if (!component_size)
            return 0;
        return dimension * component_size;
    };
    if (auto size = vector_or_matrix_size(type_name); size)
        return size;

    StringBuilder struct_prefix;
    struct_prefix.append("struct "sv);
    struct_prefix.append(type_name);
    auto struct_start = source.find(struct_prefix.string_view());
    if (!struct_start.has_value())
        return 0;
    auto open = source.find('{', *struct_start);
    if (!open.has_value())
        return 0;
    auto close = source.find('}', *open);
    if (!close.has_value())
        return 0;

    u32 offset = 0;
    u32 structure_alignment = 1;
    auto members = source.substring_view(*open + 1, *close - *open - 1);
    size_t cursor = 0;
    while (cursor < members.length()) {
        auto comma = members.find(',', cursor);
        auto member_end = comma.value_or(members.length());
        auto member = members.substring_view(cursor, member_end - cursor);
        auto member_colon = member.find(':');
        if (!member_colon.has_value())
            return 0;
        auto member_type_start = *member_colon + 1;
        while (member_type_start < member.length() && is_ascii_space(member[member_type_start]))
            ++member_type_start;
        auto member_type = member.substring_view(member_type_start).trim(" \t\r\n"sv);
        u32 size = scalar_size(member_type);
        u32 alignment = size;
        if (!size) {
            size = vector_or_matrix_size(member_type);
            if (size) {
                auto dimension = member_type[3] - '0';
                auto component_size = scalar_size(member_type.substring_view(5, member_type.length() - 6));
                alignment = (dimension == 2 ? 2 : 4) * component_size;
            }
        }
        if (!size || !alignment)
            return 0;
        offset = align_to(offset, alignment) + size;
        structure_alignment = max(structure_alignment, alignment);
        cursor = member_end + 1;
    }
    return align_to(offset, structure_alignment);
}

void GPUShaderModule::get_compilation_info(GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);
    struct CompilationInfoResult {
        struct Message {
            ByteString text;
            u64 line_num { 0 };
            u64 line_pos { 0 };
            u64 offset { 0 };
            u64 length { 0 };
        };
        bool done { false };
        Vector<Message> messages;
    } result;
    WGPUCompilationInfoCallbackInfo callback_info {};
    callback_info.mode = WGPUCallbackMode_AllowSpontaneous;
    callback_info.userdata1 = &result;
    callback_info.callback = [](WGPUCompilationInfoRequestStatus status, WGPUCompilationInfo const* info, void* userdata1, void*) {
        auto& result = *static_cast<CompilationInfoResult*>(userdata1);
        if (status == WGPUCompilationInfoRequestStatus_Success && info) {
            for (size_t i = 0; i < info->messageCount; ++i) {
                auto const& native_message = info->messages[i];
                result.messages.append({
                    Backend::to_byte_string(native_message.message),
                    native_message.lineNum,
                    native_message.linePos,
                    native_message.offset,
                    native_message.length,
                });
            }
        }
        result.done = true;
    };
    wgpuShaderModuleGetCompilationInfo(m_handle, callback_info);
    Backend::wait_for(result.done);

    Vector<JS::Value> message_values;
    for (size_t i = 0; i < result.messages.size(); ++i) {
        auto message = JS::Object::create(realm, realm.intrinsics().object_prototype());
        auto const& compilation_message = result.messages[i];
        auto text = JS::PrimitiveString::create(realm.vm(), Utf16String::from_utf8(compilation_message.text));
        message->define_direct_property(Utf16FlyString::from_utf8("message"sv), text, JS::default_attributes);
        message->define_direct_property(Utf16FlyString::from_utf8("type"sv), JS::PrimitiveString::create(realm.vm(), "error"_utf16), JS::default_attributes);
        message->define_direct_property(Utf16FlyString::from_utf8("lineNum"sv), JS::Value(static_cast<double>(compilation_message.line_num)), JS::default_attributes);
        message->define_direct_property(Utf16FlyString::from_utf8("linePos"sv), JS::Value(static_cast<double>(compilation_message.line_pos)), JS::default_attributes);
        message->define_direct_property(Utf16FlyString::from_utf8("offset"sv), JS::Value(static_cast<double>(compilation_message.offset)), JS::default_attributes);
        message->define_direct_property(Utf16FlyString::from_utf8("length"sv), JS::Value(static_cast<double>(compilation_message.length)), JS::default_attributes);
        message_values.append(message);
    }
    auto messages = JS::Array::create_from(realm, message_values);
    MUST(messages->set_integrity_level(JS::Object::IntegrityLevel::Frozen));
    auto info = JS::Object::create(realm, realm.intrinsics().object_prototype());
    info->define_direct_property(Utf16FlyString::from_utf8("messages"sv), messages, JS::default_attributes);
    WebIDL::resolve_promise(realm, promise, info);
}

}
