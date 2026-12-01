/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Utf16String.h>
#include <LibWeb/Bindings/GPUError.h>
#include <LibWeb/Bindings/Wrappable.h>

namespace Web::WebGPU {

class GPUError : public Bindings::GCAllocatedWrappable {
    WEB_WRAPPABLE(GPUError, Bindings::GCAllocatedWrappable);
    GC_DECLARE_ALLOCATOR(GPUError);

public:
    virtual ~GPUError() override;
    Utf16String message() const { return m_message; }

protected:
    explicit GPUError(Utf16String message)
        : m_message(move(message))
    {
    }

private:
    Utf16String m_message;
};

}
