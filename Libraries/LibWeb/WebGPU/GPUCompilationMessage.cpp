/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibWeb/WebGPU/GPUCompilationMessage.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUCompilationMessage);

GC::Ref<GPUCompilationMessage> GPUCompilationMessage::create(String message, Bindings::GPUCompilationMessageType type, u32 line_num, u32 line_pos, u32 offset, u32 length)
{
    return GC::Heap::the().allocate<GPUCompilationMessage>(move(message), type, line_num, line_pos, offset, length);
}

}
