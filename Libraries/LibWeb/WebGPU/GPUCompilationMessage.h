/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/String.h>
#include <LibWeb/Bindings/GPUCompilationMessage.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

class GPUCompilationMessage final : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUCompilationMessage, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUCompilationMessage);

public:
    static GC::Ref<GPUCompilationMessage> create(String, Bindings::GPUCompilationMessageType, u32 line_num, u32 line_pos, u32 offset, u32 length);

    String const& message() const { return m_message; }
    Bindings::GPUCompilationMessageType type() const { return m_type; }
    u32 line_num() const { return m_line_num; }
    u32 line_pos() const { return m_line_pos; }
    u32 offset() const { return m_offset; }
    u32 length() const { return m_length; }

private:
    GPUCompilationMessage(String message, Bindings::GPUCompilationMessageType type, u32 line_num, u32 line_pos, u32 offset, u32 length)
        : m_message(move(message))
        , m_type(type)
        , m_line_num(line_num)
        , m_line_pos(line_pos)
        , m_offset(offset)
        , m_length(length)
    {
    }

    String m_message;
    Bindings::GPUCompilationMessageType m_type;
    u32 m_line_num;
    u32 m_line_pos;
    u32 m_offset;
    u32 m_length;
};

}
