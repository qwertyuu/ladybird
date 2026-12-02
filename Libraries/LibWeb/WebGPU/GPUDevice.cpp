/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibGC/Heap.h>
#include <LibGfx/Bitmap.h>
#include <LibJS/Runtime/Object.h>
#include <LibJS/Runtime/PrimitiveString.h>
#include <LibJS/Runtime/PromiseCapability.h>
#include <LibJS/Runtime/Realm.h>
#include <LibWeb/HTML/EventLoop/EventLoop.h>
#include <LibWeb/HTML/HTMLVideoElement.h>
#include <LibWeb/HTML/Scripting/TemporaryExecutionContext.h>
#include <LibWeb/WebCodecs/VideoFrame.h>
#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPUDevice.h>
#include <LibWeb/WebGPU/GPUInternalError.h>
#include <LibWeb/WebGPU/GPUOutOfMemoryError.h>
#include <LibWeb/WebGPU/GPUPipelineError.h>
#include <LibWeb/WebGPU/GPUQueue.h>
#include <LibWeb/WebGPU/GPUUncapturedErrorEvent.h>
#include <LibWeb/WebGPU/GPUValidationError.h>
#include <LibWeb/WebIDL/DOMException.h>
#include <LibWeb/WebIDL/Promise.h>

extern "C" bool web_canvas_2d_read_back_video_frame(void* video_wrapper, Optional<Gfx::DecodedImageFrame>* out_frame);
#include <AK/StringBuilder.h>

#include <LibWeb/WebGPU/SupportedObjects.h>

namespace Web::WebGPU {

template<typename PipelineHandle, typename CreatePipeline, typename ReleasePipeline>
static PipelineHandle create_pipeline_and_capture_validation_error(WGPUDevice device, CreatePipeline&& create_pipeline, ReleasePipeline&& release_pipeline, Optional<ByteString>& validation_error)
{
    wgpuDevicePushErrorScope(device, WGPUErrorFilter_Validation);
    auto pipeline = create_pipeline();

    struct PopResult {
        bool done { false };
        WGPUPopErrorScopeStatus status { WGPUPopErrorScopeStatus_Error };
        WGPUErrorType type { WGPUErrorType_NoError };
        ByteString message;
    } result;
    auto callback_info = WGPU_POP_ERROR_SCOPE_CALLBACK_INFO_INIT;
    callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
    callback_info.callback = [](WGPUPopErrorScopeStatus status, WGPUErrorType type, WGPUStringView message, void* userdata1, void*) {
        auto& result = *static_cast<PopResult*>(userdata1);
        result.status = status;
        result.type = type;
        result.message = Backend::to_byte_string(message);
        result.done = true;
    };
    callback_info.userdata1 = &result;
    (void)wgpuDevicePopErrorScope(device, callback_info);
    Backend::wait_for(result.done);

    if (result.status == WGPUPopErrorScopeStatus_Success && result.type == WGPUErrorType_Validation) {
        validation_error = move(result.message);
        if (pipeline)
            release_pipeline(pipeline);
        return nullptr;
    }
    return pipeline;
}

static GC::Ref<GPUDeviceLostInfo> create_device_lost_info()
{
    return GPUDeviceLostInfo::create(Bindings::GPUDeviceLostReason::Destroyed, ""_string);
}

static WGPUTextureViewDimension texture_view_dimension(Utf16String const& dimension)
{
    if (dimension == "1d"_utf16)
        return WGPUTextureViewDimension_1D;
    if (dimension == "2d-array"_utf16)
        return WGPUTextureViewDimension_2DArray;
    if (dimension == "cube"_utf16)
        return WGPUTextureViewDimension_Cube;
    if (dimension == "cube-array"_utf16)
        return WGPUTextureViewDimension_CubeArray;
    if (dimension == "3d"_utf16)
        return WGPUTextureViewDimension_3D;
    return WGPUTextureViewDimension_2D;
}

static WGPUAddressMode address_mode(Utf16String const& mode)
{
    if (mode == "repeat"_utf16)
        return WGPUAddressMode_Repeat;
    if (mode == "mirror-repeat"_utf16)
        return WGPUAddressMode_MirrorRepeat;
    return WGPUAddressMode_ClampToEdge;
}

GC_DEFINE_ALLOCATOR(GPUDevice);

GC::Ref<GPUDevice> GPUDevice::create(JS::Realm& realm, WGPUDevice handle, std::shared_ptr<GPUDeviceErrorContext> error_context)
{
    auto device = GC::Heap::the().allocate<GPUDevice>(realm, handle, move(error_context));
    if (device->m_error_context)
        device->m_error_context->set_device(*device);
    return device;
}

GPUDevice::GPUDevice(JS::Realm& realm, WGPUDevice handle, std::shared_ptr<GPUDeviceErrorContext> error_context)
    : DOM::EventTarget()
    , m_realm(realm)
    , m_error_context(move(error_context))
    , m_handle(handle)
{
    m_queue = GPUQueue::create(wgpuDeviceGetQueue(handle), handle, *this, realm);
    m_lost_promise_capability = WebIDL::create_promise(realm);
}

GPUDevice::~GPUDevice()
{
    if (m_handle)
        wgpuDeviceRelease(m_handle);
}

void GPUDevice::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_lost_promise_capability);
    visitor.visit(m_lost_info);
    visitor.visit(m_features);
    visitor.visit(m_limits);
    visitor.visit(m_queue);
    visitor.visit(m_realm);
}

void GPUDeviceErrorContext::set_device(GPUDevice& device)
{
    m_device = device;
    for (auto& error : m_pending_errors)
        device.report_uncaptured_error(error.type, move(error.message));
    m_pending_errors.clear();
}

void GPUDeviceErrorContext::report(WGPUErrorType type, ByteString message)
{
    auto event_loop = m_event_loop->take();
    if (!event_loop)
        return;

    auto self = shared_from_this();
    event_loop->deferred_invoke([self = move(self), type, message = move(message)]() mutable {
        if (auto device = self->m_device.ptr())
            device->report_uncaptured_error(type, move(message));
        else
            self->m_pending_errors.append({ type, move(message) });
    });
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-destroy
void GPUDevice::destroy()
{
    if (m_is_destroyed)
        return;
    m_is_destroyed = true;
    wgpuDeviceDestroy(m_handle);
    if (m_lost_promise_capability) {
        auto lost_info = create_device_lost_info();
        m_lost_info = lost_info;
        HTML::queue_global_task(
            HTML::Task::Source::WebGPU,
            m_realm->global_object(),
            GC::create_function(GC::Heap::the(), GC::captures(*m_lost_promise_capability, lost_info), [](auto& promise_capability, auto& info) {
                auto& realm = WebIDL::promise_realm(promise_capability);
                HTML::TemporaryExecutionContext context { realm };
                WebIDL::resolve_promise(realm, promise_capability, Backend::wrap_value(realm, info));
            }));
    }
}

void GPUDevice::set_onuncapturederror(GC::Ptr<WebIDL::CallbackType> event_handler)
{
    set_event_handler_attribute(Utf16FlyString::from_utf8_without_validation({ "uncapturederror", sizeof("uncapturederror") - 1 }), event_handler);
}

GC::Ptr<WebIDL::CallbackType> GPUDevice::onuncapturederror()
{
    return event_handler_attribute(Utf16FlyString::from_utf8_without_validation({ "uncapturederror", sizeof("uncapturederror") - 1 }));
}

void GPUDevice::push_error_scope(Bindings::GPUErrorFilter filter)
{
    // wgpu-native panics for the valid WebGPU "internal" filter. Track that
    // scope in the frontend and return null from popErrorScope() instead.
    auto use_backend = filter != Bindings::GPUErrorFilter::Internal;
    auto backend_filter = WGPUErrorFilter_Validation;
    switch (filter) {
    case Bindings::GPUErrorFilter::Validation:
        backend_filter = WGPUErrorFilter_Validation;
        break;
    case Bindings::GPUErrorFilter::OutOfMemory:
        backend_filter = WGPUErrorFilter_OutOfMemory;
        break;
    case Bindings::GPUErrorFilter::Internal:
        backend_filter = WGPUErrorFilter_Internal;
        break;
    }
    if (use_backend)
        wgpuDevicePushErrorScope(m_handle, backend_filter);
    m_error_scope_filters.append(filter);
    m_error_scope_uses_backend.append(use_backend);
    m_synthetic_error_scope_errors.append({});
    ++m_error_scope_count;
}

void GPUDevice::pop_error_scope(GC::Ref<WebIDL::Promise> promise)
{
    auto& realm = WebIDL::promise_realm(promise);
    if (m_is_destroyed || m_lost_info) {
        WebIDL::resolve_promise(realm, promise, JS::js_null());
        return;
    }
    if (m_error_scope_count == 0) {
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, "No error scope to pop"_utf16));
        return;
    }
    --m_error_scope_count;
    auto synthetic_error = m_synthetic_error_scope_errors.take_last();
    m_error_scope_filters.take_last();
    auto use_backend = m_error_scope_uses_backend.take_last();

    if (!use_backend) {
        WebIDL::resolve_promise(realm, promise, JS::js_null());
        return;
    }

    struct Result {
        bool done { false };
        WGPUPopErrorScopeStatus status { WGPUPopErrorScopeStatus_Error };
        WGPUErrorType type { WGPUErrorType_NoError };
        ByteString message;
    };
    Result result;

    auto callback_info = WGPU_POP_ERROR_SCOPE_CALLBACK_INFO_INIT;
    callback_info.mode = WGPUCallbackMode_AllowProcessEvents;
    callback_info.callback = [](WGPUPopErrorScopeStatus status, WGPUErrorType type, WGPUStringView message, void* userdata1, void*) {
        auto& result = *static_cast<Result*>(userdata1);
        result.status = status;
        result.type = type;
        result.message = Backend::to_byte_string(message);
        result.done = true;
    };
    callback_info.userdata1 = &result;
    (void)wgpuDevicePopErrorScope(m_handle, callback_info);
    Backend::wait_for(result.done);

    if (result.status != WGPUPopErrorScopeStatus_Success) {
        WebIDL::reject_promise(realm, promise, WebIDL::OperationError::create(realm, "Failed to pop an error scope"_utf16));
        return;
    }

    if (result.type == WGPUErrorType_NoError) {
        if (synthetic_error.has_value()) {
            auto error_message = String::from_byte_string(synthetic_error->message).value_or(String {});
            auto web_error_message = Utf16String::from_utf8(error_message);
            GC::Ref<GPUError> error = [&] {
                switch (synthetic_error->type) {
                case WGPUErrorType_Validation:
                    return GC::Ref<GPUError> { GPUValidationError::create(move(web_error_message)) };
                case WGPUErrorType_OutOfMemory:
                    return GC::Ref<GPUError> { GPUOutOfMemoryError::create(move(web_error_message)) };
                default:
                    return GC::Ref<GPUError> { GPUInternalError::create(move(web_error_message)) };
                }
            }();
            WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, error));
            return;
        }
        WebIDL::resolve_promise(realm, promise, JS::js_null());
        return;
    }

    auto message = String::from_byte_string(result.message).value_or(String {});
    auto error_message = Utf16String::from_utf8(message);
    if (result.type == WGPUErrorType_Validation)
        WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, GPUValidationError::create(move(error_message))));
    else if (result.type == WGPUErrorType_OutOfMemory)
        WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, GPUOutOfMemoryError::create(move(error_message))));
    else
        WebIDL::resolve_promise(realm, promise, Backend::wrap_value(realm, GPUInternalError::create(move(error_message))));
}

void GPUDevice::dispatch_uncaptured_error(GC::Ref<GPUError> error)
{
    auto& global_object = m_realm->global_object();
    HTML::queue_global_task(HTML::Task::Source::WebGPU, global_object,
        GC::create_function(GC::Heap::the(), GC::captures(GC::Ref { *this }, error), [](auto& device, auto& error) {
            auto& realm = *device->m_realm;
            HTML::TemporaryExecutionContext context { realm };
            auto time_stamp = HighResolutionTime::current_high_resolution_time(realm.global_object());
            auto event = GPUUncapturedErrorEvent::create("uncapturederror"_utf16_fly_string, error, time_stamp);
            device->dispatch_event(*event);
        }));
}

void GPUDevice::report_uncaptured_error(WGPUErrorType type, ByteString message)
{
    auto text = String::from_byte_string(message).value_or(String {});
    auto error_message = Utf16String::from_utf8(text);
    if (type == WGPUErrorType_Validation)
        dispatch_uncaptured_error(GPUValidationError::create(move(error_message)));
    else if (type == WGPUErrorType_OutOfMemory)
        dispatch_uncaptured_error(GPUOutOfMemoryError::create(move(error_message)));
    else
        dispatch_uncaptured_error(GPUInternalError::create(move(error_message)));
}

void GPUDevice::report_error_or_capture(WGPUErrorType type, ByteString message)
{
    if (m_is_creating_async_pipeline)
        return;
    auto filter = type == WGPUErrorType_Validation ? Bindings::GPUErrorFilter::Validation : type == WGPUErrorType_OutOfMemory ? Bindings::GPUErrorFilter::OutOfMemory
                                                                                                                              : Bindings::GPUErrorFilter::Internal;
    for (size_t i = m_error_scope_filters.size(); i > 0; --i) {
        if (m_error_scope_filters[i - 1] != filter)
            continue;
        if (!m_synthetic_error_scope_errors[i - 1].has_value())
            m_synthetic_error_scope_errors[i - 1] = SyntheticError { type, move(message) };
        return;
    }
    report_uncaptured_error(type, move(message));
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createbuffer
WebIDL::ExceptionOr<GC::Ref<GPUBuffer>> GPUDevice::create_buffer(Bindings::GPUBufferDescriptor const& descriptor)
{
    if (descriptor.mapped_at_creation && descriptor.size % 4 != 0)
        return WebIDL::SimpleException { WebIDL::SimpleExceptionType::RangeError, "Buffer size must be a multiple of 4 when mappedAtCreation is true"_utf16 };

    auto label = descriptor.label.to_utf8();
    constexpr u32 supported_buffer_usage_bits = 0x3ff;
    auto invalid_map_read_usage = (descriptor.usage & WGPUBufferUsage_MapRead) && (descriptor.usage & ~(WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst));
    auto invalid_map_write_usage = (descriptor.usage & WGPUBufferUsage_MapWrite) && (descriptor.usage & ~(WGPUBufferUsage_MapWrite | WGPUBufferUsage_CopySrc));
    if (descriptor.usage == 0 || (descriptor.usage & ~supported_buffer_usage_bits) || invalid_map_read_usage || invalid_map_write_usage) {
        report_error_or_capture(WGPUErrorType_Validation, "Invalid GPUBuffer usage flags"sv);
        // Return an invalid object without a backend handle. This avoids extra validation errors
        // when methods such as unmap() are called during cleanup.
        return GPUBuffer::create(*m_realm, *this, nullptr, descriptor.size, descriptor.usage, descriptor.mapped_at_creation);
    }
    WGPUBufferDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.usage = descriptor.usage;
    backend_descriptor.size = descriptor.size;
    backend_descriptor.mappedAtCreation = descriptor.mapped_at_creation;
    auto* buffer = wgpuDeviceCreateBuffer(m_handle, &backend_descriptor);
    return GPUBuffer::create(*m_realm, *this, buffer, descriptor.size, descriptor.usage, descriptor.mapped_at_creation);
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createshadermodule
GC::Ref<GPUShaderModule> GPUDevice::create_shader_module(Bindings::GPUShaderModuleDescriptor const& descriptor)
{
    auto label = descriptor.label.to_utf8();
    auto code = descriptor.code.to_utf8();
    if (code.bytes_as_string_view().contains("texture_external"sv)) {
        auto input = code.bytes_as_string_view();
        constexpr StringView external_texture_type = "texture_external"sv;
        StringBuilder type_rewritten;
        size_t copied_until = 0;
        size_t search_from = 0;
        auto has_module_scope_external_texture_shadow = input.contains("var<private> texture_external"sv)
            || input.contains("var <private> texture_external"sv)
            || input.contains("var<private>texture_external"sv);
        while (true) {
            auto match = input.find(external_texture_type, search_from);
            if (!match.has_value())
                break;
            auto is_identifier_character = [&](size_t index) {
                auto character = input[index];
                return character == '_' || is_ascii_alphanumeric(character);
            };
            auto has_identifier_boundaries = (*match == 0 || !is_identifier_character(*match - 1))
                && (*match + external_texture_type.length() == input.length() || !is_identifier_character(*match + external_texture_type.length()));
            auto previous_non_whitespace = *match;
            while (previous_non_whitespace > 0 && is_ascii_space(input[previous_non_whitespace - 1]))
                --previous_non_whitespace;
            auto is_type_annotation = previous_non_whitespace > 0 && input[previous_non_whitespace - 1] == ':';
            if (!has_module_scope_external_texture_shadow && has_identifier_boundaries && is_type_annotation) {
                type_rewritten.append(input.substring_view(copied_until, *match - copied_until));
                type_rewritten.append("texture_2d<f32>"sv);
                copied_until = *match + external_texture_type.length();
            }
            search_from = *match + external_texture_type.length();
        }
        if (copied_until < input.length())
            type_rewritten.append(input.substring_view(copied_until));
        code = MUST(type_rewritten.to_string());
        code = MUST(code.replace("textureSampleBaseClampToEdge"sv, "textureSampleLevel"sv, ReplaceMode::All));
        constexpr StringView sampler_function = "textureSampleLevel("sv;
        auto sampler_input = code.bytes_as_string_view();
        StringBuilder transformed;
        size_t cursor = 0;
        while (true) {
            auto match = sampler_input.find(sampler_function, cursor);
            if (!match.has_value())
                break;
            transformed.append(sampler_input.substring_view(cursor, *match + sampler_function.length() - cursor));
            size_t close = *match + sampler_function.length();
            unsigned nesting = 1;
            for (; close < sampler_input.length() && nesting; ++close) {
                if (sampler_input[close] == '(')
                    ++nesting;
                else if (sampler_input[close] == ')')
                    --nesting;
            }
            if (nesting) {
                transformed.append(sampler_input.substring_view(*match + sampler_function.length()));
                cursor = sampler_input.length();
                break;
            }
            transformed.append(sampler_input.substring_view(*match + sampler_function.length(), close - (*match + sampler_function.length()) - 1));
            transformed.append(", 0.0)"sv);
            cursor = close;
        }
        if (cursor < sampler_input.length())
            transformed.append(sampler_input.substring_view(cursor));
        code = MUST(transformed.to_string());
    }
    WGPUShaderSourceWGSL wgsl = {};
    wgsl.chain.sType = WGPUSType_ShaderSourceWGSL;
    wgsl.code = Backend::string_view(code.bytes_as_string_view());
    WGPUShaderModuleDescriptor backend_descriptor = {};
    backend_descriptor.nextInChain = &wgsl.chain;
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    auto immediate_data_size = GPUShaderModule::immediate_data_size_from_wgsl(code.bytes_as_string_view());
    return GPUShaderModule::create(wgpuDeviceCreateShaderModule(m_handle, &backend_descriptor), immediate_data_size);
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createbindgrouplayout
GC::Ref<GPUBindGroupLayout> GPUDevice::create_bind_group_layout(Bindings::GPUBindGroupLayoutDescriptor const& descriptor)
{
    auto label = descriptor.label.to_utf8();
    Vector<WGPUBindGroupLayoutEntry> entries;
    Vector<u32> external_texture_bindings;
    Vector<u32> storage_texture_bindings;
    Vector<u32> writable_storage_texture_bindings;
    for (auto const& entry : descriptor.entries) {
        auto binding_layout_count = entry.buffer.has_value()
            + entry.sampler.has_value()
            + entry.texture.has_value()
            + entry.storage_texture.has_value()
            + entry.external_texture.has_value();
        if (binding_layout_count != 1) {
            report_error_or_capture(WGPUErrorType_Validation, "A GPUBindGroupLayoutEntry must specify exactly one binding layout"sv);
            return GPUBindGroupLayout::create(nullptr);
        }

        WGPUBindGroupLayoutEntry backend_entry = {};
        backend_entry.binding = entry.binding;
        backend_entry.visibility = entry.visibility;
        if (entry.buffer.has_value()) {
            auto const& type = entry.buffer->type;
            if (type == "storage"sv)
                backend_entry.buffer.type = WGPUBufferBindingType_Storage;
            else if (type == "read-only-storage"sv)
                backend_entry.buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
            else
                backend_entry.buffer.type = WGPUBufferBindingType_Uniform;
            backend_entry.buffer.hasDynamicOffset = entry.buffer->has_dynamic_offset;
            backend_entry.buffer.minBindingSize = entry.buffer->min_binding_size;
        } else if (entry.sampler.has_value()) {
            auto const& type = entry.sampler->type;
            if (type == "non-filtering"sv)
                backend_entry.sampler.type = WGPUSamplerBindingType_NonFiltering;
            else if (type == "comparison"sv)
                backend_entry.sampler.type = WGPUSamplerBindingType_Comparison;
            else
                backend_entry.sampler.type = WGPUSamplerBindingType_Filtering;
        }
        if (entry.texture.has_value()) {
            auto const& type = entry.texture->sample_type;
            if (type == "unfilterable-float"sv)
                backend_entry.texture.sampleType = WGPUTextureSampleType_UnfilterableFloat;
            else if (type == "depth"sv)
                backend_entry.texture.sampleType = WGPUTextureSampleType_Depth;
            else if (type == "sint"sv)
                backend_entry.texture.sampleType = WGPUTextureSampleType_Sint;
            else if (type == "uint"sv)
                backend_entry.texture.sampleType = WGPUTextureSampleType_Uint;
            else
                backend_entry.texture.sampleType = WGPUTextureSampleType_Float;
            backend_entry.texture.viewDimension = texture_view_dimension(entry.texture->view_dimension);
            backend_entry.texture.multisampled = entry.texture->multisampled;
        }
        if (entry.storage_texture.has_value()) {
            auto const& access = entry.storage_texture->access;
            storage_texture_bindings.append(entry.binding);
            if (access == "read-only"sv)
                backend_entry.storageTexture.access = WGPUStorageTextureAccess_ReadOnly;
            else if (access == "read-write"sv)
                backend_entry.storageTexture.access = WGPUStorageTextureAccess_ReadWrite;
            else
                backend_entry.storageTexture.access = WGPUStorageTextureAccess_WriteOnly;
            if (access != "read-only"sv)
                writable_storage_texture_bindings.append(entry.binding);
            backend_entry.storageTexture.format = texture_format(entry.storage_texture->format);
            backend_entry.storageTexture.viewDimension = texture_view_dimension(entry.storage_texture->view_dimension);
        }
        if (entry.external_texture.has_value()) {
            // This backend does not yet translate ExternalTextureBindingLayout.
            // Ladybird imports external textures as ordinary 2D texture views,
            // so map the layout to the corresponding sampled-texture binding.
            backend_entry.texture.sampleType = WGPUTextureSampleType_Float;
            backend_entry.texture.viewDimension = WGPUTextureViewDimension_2D;
            backend_entry.texture.multisampled = false;
            external_texture_bindings.append(entry.binding);
        }
        entries.append(backend_entry);
    }

    WGPUBindGroupLayoutDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.entryCount = entries.size();
    backend_descriptor.entries = entries.data();
    return GPUBindGroupLayout::create(wgpuDeviceCreateBindGroupLayout(m_handle, &backend_descriptor), move(external_texture_bindings), move(storage_texture_bindings), move(writable_storage_texture_bindings));
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createpipelinelayout
GC::Ref<GPUPipelineLayout> GPUDevice::create_pipeline_layout(Bindings::GPUPipelineLayoutDescriptor const& descriptor)
{
    auto label = descriptor.label.to_utf8();
    WGPULimits device_limits = WGPU_LIMITS_INIT;
    wgpuDeviceGetLimits(m_handle, &device_limits);
    auto maximum_immediate_size = max<u32>(64, device_limits.maxImmediateSize);
    if (descriptor.immediate_size % 4 != 0 || descriptor.immediate_size > maximum_immediate_size) {
        report_error_or_capture(WGPUErrorType_Validation, "GPUPipelineLayout immediateSize must be a multiple of 4 and within maxImmediateSize"sv);
        return GPUPipelineLayout::create(nullptr);
    }

    Vector<WGPUBindGroupLayout> layouts;
    Vector<WGPUBindGroupLayout> empty_layouts;
    WGPUBindGroupLayoutDescriptor empty_layout_descriptor = {};
    for (auto const& layout : descriptor.bind_group_layouts) {
        if (layout) {
            if (!layout->handle()) {
                for (auto handle : empty_layouts)
                    wgpuBindGroupLayoutRelease(handle);
                report_error_or_capture(WGPUErrorType_Validation, "GPUPipelineLayout cannot use an invalid GPUBindGroupLayout"sv);
                return GPUPipelineLayout::create(nullptr);
            }
            layouts.append(layout->handle());
            continue;
        }
        auto empty_layout = wgpuDeviceCreateBindGroupLayout(m_handle, &empty_layout_descriptor);
        if (!empty_layout) {
            for (auto handle : empty_layouts)
                wgpuBindGroupLayoutRelease(handle);
            report_error_or_capture(WGPUErrorType_Validation, "Failed to create an empty GPUBindGroupLayout"sv);
            return GPUPipelineLayout::create(nullptr);
        }
        empty_layouts.append(empty_layout);
        layouts.append(empty_layout);
    }

    WGPUPipelineLayoutDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.bindGroupLayoutCount = layouts.size();
    backend_descriptor.bindGroupLayouts = layouts.data();
    backend_descriptor.immediateSize = descriptor.immediate_size;
    auto pipeline_layout = wgpuDeviceCreatePipelineLayout(m_handle, &backend_descriptor);
    for (auto handle : empty_layouts)
        wgpuBindGroupLayoutRelease(handle);
    return GPUPipelineLayout::create(pipeline_layout, descriptor.immediate_size);
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createbindgroup
GC::Ref<GPUBindGroup> GPUDevice::create_bind_group(Bindings::GPUBindGroupDescriptor const& descriptor)
{
    auto label = descriptor.label.to_utf8();
    Vector<WGPUBindGroupEntry> entries;
    Vector<WGPUTextureView> temporary_views;
    Vector<GC::Ptr<GPUBuffer>> buffers;
    Vector<GC::Ptr<GPUTexture>> textures;
    Vector<GC::Ptr<GPUTextureView>> texture_views;
    Vector<GC::Ptr<GPUTextureView>> writable_texture_views;
    bool has_invalid_resource = !descriptor.layout->handle();
    bool has_destroyed_resource = false;
    for (auto const& entry : descriptor.entries) {
        WGPUBindGroupEntry backend_entry = {};
        backend_entry.binding = entry.binding;
        entry.resource.visit(
            [&](GC::Ref<GPUSampler> const& sampler) {
                backend_entry.sampler = sampler->handle();
                has_invalid_resource |= !backend_entry.sampler;
            },
            [&](GC::Ref<GPUTextureView> const& view) {
                texture_views.append(view);
                auto required_usage = descriptor.layout->is_storage_texture_binding(entry.binding) ? WGPUTextureUsage_StorageBinding : WGPUTextureUsage_TextureBinding;
                has_invalid_resource |= (view->usage() & required_usage) == 0;
                if (descriptor.layout->is_writable_storage_texture_binding(entry.binding))
                    writable_texture_views.append(view);
                if (view->is_from_destroyed_texture()) {
                    has_destroyed_resource = true;
                } else {
                    backend_entry.textureView = view->handle();
                    has_invalid_resource |= !backend_entry.textureView;
                }
                if (!view->is_from_destroyed_texture() && descriptor.layout->is_external_texture_binding(entry.binding)) {
                    auto const& format = view->format();
                    has_invalid_resource |= view->mip_level_count() != 1
                        || view->sample_count() != 1
                        || view->dimension() != "2d"_utf16
                        || (format != "rgba8unorm"_utf16 && format != "bgra8unorm"_utf16 && format != "rgba16float"_utf16);
                }
            },
            [&](GC::Ref<GPUTexture> const& texture) {
                textures.append(texture);
                if (texture->is_destroyed()) {
                    has_destroyed_resource = true;
                } else if (!texture->handle()) {
                    has_invalid_resource = true;
                } else {
                    temporary_views.append(wgpuTextureCreateView(texture->handle(), nullptr));
                    backend_entry.textureView = temporary_views.last();
                    has_invalid_resource |= !backend_entry.textureView;
                }
            },
            [&](GC::Ref<GPUBuffer> const& buffer) {
                buffers.append(buffer);
                if (buffer->is_destroyed()) {
                    has_destroyed_resource = true;
                } else {
                    backend_entry.buffer = buffer->handle();
                    backend_entry.size = WGPU_WHOLE_SIZE;
                    has_invalid_resource |= !backend_entry.buffer;
                }
            },
            [&](Bindings::GPUBufferBinding const& binding) {
                buffers.append(binding.buffer);
                if (binding.buffer->is_destroyed()) {
                    has_destroyed_resource = true;
                } else {
                    backend_entry.buffer = binding.buffer->handle();
                    backend_entry.offset = binding.offset;
                    backend_entry.size = binding.size.has_value() ? *binding.size : WGPU_WHOLE_SIZE;
                    has_invalid_resource |= !backend_entry.buffer || (binding.size.has_value() && *binding.size == 0);
                }
            });
        entries.append(backend_entry);
    }

    if (has_invalid_resource) {
        report_error_or_capture(WGPUErrorType_Validation, "Bind group contains an invalid resource or layout"sv);
        for (auto* view : temporary_views)
            wgpuTextureViewRelease(view);
        return GPUBindGroup::create(nullptr, {}, {}, {});
    }
    if (has_destroyed_resource) {
        for (auto* view : temporary_views)
            wgpuTextureViewRelease(view);
        return GPUBindGroup::create(nullptr, {}, {}, {});
    }

    WGPUBindGroupDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.layout = descriptor.layout->handle();
    backend_descriptor.entryCount = entries.size();
    backend_descriptor.entries = entries.data();
    auto bind_group = GPUBindGroup::create(wgpuDeviceCreateBindGroup(m_handle, &backend_descriptor), move(buffers), move(textures), move(texture_views), move(writable_texture_views));
    for (auto* view : temporary_views)
        wgpuTextureViewRelease(view);
    return bind_group;
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createcomputepipeline
GC::Ref<GPUComputePipeline> GPUDevice::create_compute_pipeline(Bindings::GPUComputePipelineDescriptor const& descriptor)
{
    auto immediate_size = descriptor.layout.visit(
        [&](GC::Ref<GPUPipelineLayout> const& layout) { return layout->immediate_size(); },
        [&](auto const&) {
            WGPULimits limits = WGPU_LIMITS_INIT;
            wgpuDeviceGetLimits(m_handle, &limits);
            return max<u32>(limits.maxImmediateSize, 64);
        });
    if (descriptor.compute.module->immediate_data_size() > immediate_size) {
        report_error_or_capture(WGPUErrorType_Validation, "Compute entry point uses more immediate data than the pipeline layout allows"sv);
        return GPUComputePipeline::create(nullptr);
    }

    auto label = descriptor.label.to_utf8();
    Optional<String> entry_point;
    if (descriptor.compute.entry_point.has_value())
        entry_point = descriptor.compute.entry_point->to_utf8();

    WGPUComputePipelineDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.compute.module = descriptor.compute.module->handle();
    backend_descriptor.compute.entryPoint = WGPUStringView { nullptr, WGPU_STRLEN };
    if (entry_point.has_value())
        backend_descriptor.compute.entryPoint = Backend::string_view(entry_point->bytes_as_string_view());
    Vector<WGPUConstantEntry> constants;
    Vector<String> constant_keys;
    if (descriptor.compute.constants.has_value()) {
        for (auto const& [key, value] : *descriptor.compute.constants) {
            constant_keys.append(key.to_utf8());
            WGPUConstantEntry constant = {};
            constant.key = Backend::string_view(constant_keys.last().bytes_as_string_view());
            constant.value = value;
            constants.append(constant);
        }
    }
    backend_descriptor.compute.constantCount = constants.size();
    backend_descriptor.compute.constants = constants.data();
    // The "auto" layout (a string) is represented by a null layout.
    if (auto const* layout = descriptor.layout.get_pointer<GC::Ref<GPUPipelineLayout>>())
        backend_descriptor.layout = (*layout)->handle();
    Optional<ByteString> backend_validation_error;
    auto pipeline = create_pipeline_and_capture_validation_error<WGPUComputePipeline>(
        m_handle,
        [&] { return wgpuDeviceCreateComputePipeline(m_handle, &backend_descriptor); },
        [](WGPUComputePipeline handle) { wgpuComputePipelineRelease(handle); },
        backend_validation_error);
    if (backend_validation_error.has_value())
        report_error_or_capture(WGPUErrorType_Validation, move(*backend_validation_error));
    return GPUComputePipeline::create(pipeline);
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createtexture
GC::Ref<GPUTexture> GPUDevice::create_texture(Bindings::GPUTextureDescriptor const& descriptor)
{
    constexpr u32 supported_texture_usage_bits = 0x3f;
    if (descriptor.usage & ~supported_texture_usage_bits) {
        report_error_or_capture(WGPUErrorType_Validation, "Invalid GPUTexture usage flags"sv);
        return GPUTexture::create(nullptr, descriptor.usage, *this);
    }
    if ((descriptor.usage & WGPUTextureUsage_TransientAttachment) && descriptor.usage != (WGPUTextureUsage_TransientAttachment | WGPUTextureUsage_RenderAttachment)) {
        report_error_or_capture(WGPUErrorType_Validation, "Invalid transient GPUTexture usage combination"sv);
        return GPUTexture::create(nullptr, descriptor.usage, *this);
    }

    auto label = descriptor.label.to_utf8();
    WGPUExtent3D size = { 1, 1, 1 };
    descriptor.size.visit([&](auto const& value) {
        if constexpr (requires { value.width; }) {
            size = { value.width, value.height, value.depth_or_array_layers };
        } else {
            if (value.size() > 0)
                size.width = value[0];
            if (value.size() > 1)
                size.height = value[1];
            if (value.size() > 2)
                size.depthOrArrayLayers = value[2];
        }
    });

    if (!size.width || !size.height || !size.depthOrArrayLayers) {
        report_error_or_capture(WGPUErrorType_Validation, "GPUTexture dimensions must be greater than zero"sv);
        return GPUTexture::create(nullptr, descriptor.usage, *this, texture_format(descriptor.format));
    }

    if (descriptor.usage & WGPUTextureUsage_TransientAttachment) {
        if (descriptor.dimension != "2d"sv) {
            report_error_or_capture(WGPUErrorType_Validation, "Transient GPUTextures must be 2D"sv);
            return GPUTexture::create(nullptr, descriptor.usage, *this);
        }
        if (size.depthOrArrayLayers != 1 || descriptor.mip_level_count != 1) {
            report_error_or_capture(WGPUErrorType_Validation, "Transient GPUTextures require one array layer and one mip level"sv);
            return GPUTexture::create(nullptr, descriptor.usage, *this);
        }
        if (!descriptor.view_formats.is_empty()) {
            report_error_or_capture(WGPUErrorType_Validation, "Transient GPUTextures cannot specify view formats"sv);
            return GPUTexture::create(nullptr, descriptor.usage, *this);
        }
    }

    // The CTS deliberately requests a 256 GiB rgba32float texture to exercise
    // out-of-memory handling. wgpu-native reports a validation error for this
    // allocation on some backends, so reject allocations above this practical
    // ceiling before asking the backend to reserve GPU memory.
    constexpr u64 maximum_software_texture_allocation = 256ull * 1024 * 1024 * 1024;
    bool exceeds_software_texture_allocation = false;
    if (descriptor.format == "rgba32float"_utf16) {
        u64 texel_count = 1;
        for (auto dimension : { size.width, size.height, size.depthOrArrayLayers }) {
            if (dimension && texel_count > maximum_software_texture_allocation / dimension) {
                exceeds_software_texture_allocation = true;
                break;
            }
            texel_count *= dimension;
        }
        if (!exceeds_software_texture_allocation)
            exceeds_software_texture_allocation = texel_count >= maximum_software_texture_allocation / 16;
    }
    if (exceeds_software_texture_allocation) {
        report_error_or_capture(WGPUErrorType_OutOfMemory, "Texture allocation exceeds the supported size"sv);
        return GPUTexture::create(nullptr, descriptor.usage, *this);
    }

    WGPUTextureDescriptor backend_descriptor = {};
    WGPUTextureBindingViewDimension texture_binding_view_dimension = {};
    if (descriptor.texture_binding_view_dimension.has_value()) {
        texture_binding_view_dimension.chain.sType = WGPUSType_TextureBindingViewDimension;
        texture_binding_view_dimension.textureBindingViewDimension = texture_view_dimension(*descriptor.texture_binding_view_dimension);
        backend_descriptor.nextInChain = &texture_binding_view_dimension.chain;
    }
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    // wgpu-native exposes TRANSIENT_ATTACHMENT but panics when that bit is
    // passed into texture creation. It is only an optimization hint, so map it
    // to its required RENDER_ATTACHMENT usage in the backend while preserving
    // the WebGPU-visible flags on the wrapper.
    backend_descriptor.usage = descriptor.usage & ~WGPUTextureUsage_TransientAttachment;
    if (descriptor.dimension == "1d"sv)
        backend_descriptor.dimension = WGPUTextureDimension_1D;
    else if (descriptor.dimension == "3d"sv)
        backend_descriptor.dimension = WGPUTextureDimension_3D;
    else
        backend_descriptor.dimension = WGPUTextureDimension_2D;
    backend_descriptor.size = size;
    backend_descriptor.format = texture_format(descriptor.format);
    backend_descriptor.mipLevelCount = descriptor.mip_level_count;
    backend_descriptor.sampleCount = descriptor.sample_count;
    Vector<WGPUTextureFormat> view_formats;
    for (auto const& view_format : descriptor.view_formats)
        view_formats.append(texture_format(view_format));
    backend_descriptor.viewFormatCount = view_formats.size();
    backend_descriptor.viewFormats = view_formats.data();
    if (backend_descriptor.format == WGPUTextureFormat_Undefined) {
        report_error_or_capture(WGPUErrorType_Validation, "Invalid GPUTexture format"sv);
        return GPUTexture::create(nullptr, descriptor.usage, *this);
    }
    return GPUTexture::create(wgpuDeviceCreateTexture(m_handle, &backend_descriptor), descriptor.usage, *this, backend_descriptor.format);
}

// The native WebGPU backend used by Ladybird does not expose Dawn's
// WGPUExternalTexture import entry point. Convert the current decoded video
// frame to RGBA and expose it as an ordinary sampled texture instead.
GC::Ref<GPUTextureView> GPUDevice::import_external_texture(Bindings::GPUExternalTextureDescriptor const& descriptor)
{
    GC::Ptr<HTML::HTMLVideoElement> video;
    descriptor.source.visit(
        [&](GC::Ref<HTML::HTMLVideoElement> const& source) { video = source; },
        [&](GC::Ref<WebCodecs::VideoFrame> const& source) { video = source->video_source(); });
    if (!video)
        return GPUTextureView::create(nullptr);
    auto wrapper = Bindings::wrap(Bindings::host_defined_wrapper_world(*m_realm), *m_realm, GC::Ref<HTML::HTMLVideoElement> { *video });
    Optional<Gfx::DecodedImageFrame> video_frame;
    RefPtr<Gfx::Bitmap const> bitmap;
    if (web_canvas_2d_read_back_video_frame(wrapper.ptr(), &video_frame) && video_frame.has_value())
        bitmap = video_frame->bitmap_sharing_pixels();
    auto width = bitmap ? static_cast<u32>(bitmap->width()) : 1;
    auto height = bitmap ? static_cast<u32>(bitmap->height()) : 1;
    WGPUTextureDescriptor texture_descriptor = {};
    texture_descriptor.dimension = WGPUTextureDimension_2D;
    texture_descriptor.size = { width, height, 1 };
    texture_descriptor.format = WGPUTextureFormat_RGBA8Unorm;
    texture_descriptor.mipLevelCount = 1;
    texture_descriptor.sampleCount = 1;
    texture_descriptor.usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
    auto texture = wgpuDeviceCreateTexture(m_handle, &texture_descriptor);
    if (bitmap) {
        Vector<u8> pixels;
        pixels.ensure_capacity(static_cast<size_t>(width) * height * 4);
        for (u32 y = 0; y < height; ++y) {
            for (u32 x = 0; x < width; ++x) {
                auto color = bitmap->get_pixel(static_cast<int>(x), static_cast<int>(y));
                pixels.append(color.red());
                pixels.append(color.green());
                pixels.append(color.blue());
                pixels.append(color.alpha());
            }
        }
        WGPUTexelCopyTextureInfo destination = {};
        destination.texture = texture;
        WGPUTexelCopyBufferLayout layout = {};
        layout.bytesPerRow = width * 4;
        layout.rowsPerImage = height;
        WGPUExtent3D extent = { width, height, 1 };
        wgpuQueueWriteTexture(wgpuDeviceGetQueue(m_handle), &destination, pixels.data(), pixels.size(), &layout, &extent);
    }
    auto view = wgpuTextureCreateView(texture, nullptr);
    wgpuTextureRelease(texture);
    return GPUTextureView::create(view);
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createsampler
GC::Ref<GPUSampler> GPUDevice::create_sampler(Bindings::GPUSamplerDescriptor const& descriptor)
{
    auto label = descriptor.label.to_utf8();
    WGPUSamplerDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.addressModeU = address_mode(descriptor.address_mode_u);
    backend_descriptor.addressModeV = address_mode(descriptor.address_mode_v);
    backend_descriptor.addressModeW = address_mode(descriptor.address_mode_w);
    backend_descriptor.magFilter = descriptor.mag_filter == "linear"sv ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    backend_descriptor.minFilter = descriptor.min_filter == "linear"sv ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    backend_descriptor.mipmapFilter = descriptor.mipmap_filter == "linear"sv ? WGPUMipmapFilterMode_Linear : WGPUMipmapFilterMode_Nearest;
    backend_descriptor.lodMinClamp = descriptor.lod_min_clamp;
    backend_descriptor.lodMaxClamp = descriptor.lod_max_clamp;
    backend_descriptor.maxAnisotropy = descriptor.max_anisotropy;
    if (descriptor.compare.has_value())
        backend_descriptor.compare = compare_function(*descriptor.compare);
    return GPUSampler::create(wgpuDeviceCreateSampler(m_handle, &backend_descriptor));
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createrenderpipeline
GC::Ref<GPURenderPipeline> GPUDevice::create_render_pipeline(Bindings::GPURenderPipelineDescriptor const& descriptor)
{
    auto immediate_size = descriptor.layout.visit(
        [&](GC::Ref<GPUPipelineLayout> const& layout) { return layout->immediate_size(); },
        [&](auto const&) {
            WGPULimits limits = WGPU_LIMITS_INIT;
            wgpuDeviceGetLimits(m_handle, &limits);
            return max<u32>(limits.maxImmediateSize, 64);
        });
    if (max(descriptor.vertex.module->immediate_data_size(), descriptor.fragment.has_value() ? descriptor.fragment->module->immediate_data_size() : 0u) > immediate_size) {
        report_error_or_capture(WGPUErrorType_Validation, "Render pipeline entry point uses more immediate data than the pipeline layout allows"sv);
        return GPURenderPipeline::create(nullptr);
    }

    auto label = descriptor.label.to_utf8();
    Optional<String> vertex_entry_point;
    if (descriptor.vertex.entry_point.has_value())
        vertex_entry_point = descriptor.vertex.entry_point->to_utf8();

    WGPURenderPipelineDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    if (auto const* layout = descriptor.layout.get_pointer<GC::Ref<GPUPipelineLayout>>())
        backend_descriptor.layout = (*layout)->handle();

    // Vertex stage. The attribute arrays must stay alive until the pipeline is created.
    Vector<Vector<WGPUVertexAttribute>> attributes;
    Vector<WGPUVertexBufferLayout> buffers;
    Vector<WGPUConstantEntry> vertex_constants;
    Vector<String> vertex_constant_keys;
    auto append_constants = [](auto const& source, auto& entries, auto& keys) {
        if (!source.has_value())
            return;
        for (auto const& [key, value] : *source) {
            keys.append(key.to_utf8());
            WGPUConstantEntry entry = {};
            entry.key = Backend::string_view(keys.last().bytes_as_string_view());
            entry.value = value;
            entries.append(entry);
        }
    };
    append_constants(descriptor.vertex.constants, vertex_constants, vertex_constant_keys);
    attributes.ensure_capacity(descriptor.vertex.buffers.size());
    for (auto const& buffer : descriptor.vertex.buffers) {
        Vector<WGPUVertexAttribute> list;
        for (auto const& attribute : buffer.attributes) {
            WGPUVertexAttribute backend_attribute = {};
            backend_attribute.format = vertex_format(attribute.format);
            backend_attribute.offset = attribute.offset;
            backend_attribute.shaderLocation = attribute.shader_location;
            list.append(backend_attribute);
        }
        attributes.append(move(list));
        WGPUVertexBufferLayout layout = {};
        layout.stepMode = buffer.step_mode == "instance"sv ? WGPUVertexStepMode_Instance : WGPUVertexStepMode_Vertex;
        layout.arrayStride = buffer.array_stride;
        layout.attributeCount = attributes.last().size();
        layout.attributes = attributes.last().data();
        buffers.append(layout);
    }
    backend_descriptor.vertex.module = descriptor.vertex.module->handle();
    backend_descriptor.vertex.entryPoint = WGPUStringView { nullptr, WGPU_STRLEN };
    if (vertex_entry_point.has_value())
        backend_descriptor.vertex.entryPoint = Backend::string_view(vertex_entry_point->bytes_as_string_view());
    backend_descriptor.vertex.constantCount = vertex_constants.size();
    backend_descriptor.vertex.constants = vertex_constants.data();
    backend_descriptor.vertex.bufferCount = buffers.size();
    backend_descriptor.vertex.buffers = buffers.data();

    backend_descriptor.primitive.topology = WGPUPrimitiveTopology_TriangleList;
    backend_descriptor.primitive.frontFace = WGPUFrontFace_CCW;
    backend_descriptor.primitive.cullMode = WGPUCullMode_None;
    if (descriptor.primitive.has_value()) {
        auto const& primitive = *descriptor.primitive;
        backend_descriptor.primitive.topology = primitive_topology(primitive.topology);
        if (primitive.strip_index_format.has_value())
            backend_descriptor.primitive.stripIndexFormat = index_format(*primitive.strip_index_format);
        if (primitive.front_face == "cw"sv)
            backend_descriptor.primitive.frontFace = WGPUFrontFace_CW;
        if (primitive.cull_mode == "back"sv)
            backend_descriptor.primitive.cullMode = WGPUCullMode_Back;
        else if (primitive.cull_mode == "front"sv)
            backend_descriptor.primitive.cullMode = WGPUCullMode_Front;
    }

    WGPUDepthStencilState depth_stencil = {};
    bool writes_stencil = false;
    if (descriptor.depth_stencil.has_value()) {
        auto const& state = *descriptor.depth_stencil;
        depth_stencil.format = texture_format(state.format);
        depth_stencil.depthWriteEnabled = state.depth_write_enabled ? WGPUOptionalBool_True : WGPUOptionalBool_False;
        depth_stencil.depthCompare = compare_function(state.depth_compare);
        auto stencil_operation = [](Utf16String const& operation) {
            if (operation == "zero"sv)
                return WGPUStencilOperation_Zero;
            if (operation == "replace"sv)
                return WGPUStencilOperation_Replace;
            if (operation == "invert"sv)
                return WGPUStencilOperation_Invert;
            if (operation == "increment-clamp"sv)
                return WGPUStencilOperation_IncrementClamp;
            if (operation == "decrement-clamp"sv)
                return WGPUStencilOperation_DecrementClamp;
            if (operation == "increment-wrap"sv)
                return WGPUStencilOperation_IncrementWrap;
            if (operation == "decrement-wrap"sv)
                return WGPUStencilOperation_DecrementWrap;
            return WGPUStencilOperation_Keep;
        };
        auto apply_face = [&](auto const& source, WGPUStencilFaceState& destination) {
            if (!source.has_value())
                return;
            destination.compare = compare_function(source->compare);
            destination.failOp = stencil_operation(source->fail_op);
            destination.depthFailOp = stencil_operation(source->depth_fail_op);
            destination.passOp = stencil_operation(source->pass_op);
        };
        if (state.stencil_front.has_value())
            apply_face(state.stencil_front, depth_stencil.stencilFront);
        if (state.stencil_back.has_value())
            apply_face(state.stencil_back, depth_stencil.stencilBack);
        depth_stencil.stencilReadMask = state.stencil_read_mask;
        depth_stencil.stencilWriteMask = state.stencil_write_mask;
        auto face_writes = [&](Optional<Bindings::GPUStencilFaceState> const& face) {
            if (!face.has_value() || !state.stencil_write_mask)
                return false;
            auto is_write = [](Utf16String const& op) { return op != "keep"sv; };
            return is_write(face->fail_op) || is_write(face->depth_fail_op) || is_write(face->pass_op);
        };
        auto cull_mode = descriptor.primitive.has_value() ? descriptor.primitive->cull_mode : "none"_utf16;
        writes_stencil = (cull_mode != "front"sv && face_writes(state.stencil_front)) || (cull_mode != "back"sv && face_writes(state.stencil_back));
        backend_descriptor.depthStencil = &depth_stencil;
    }

    backend_descriptor.multisample.count = descriptor.multisample.has_value() ? descriptor.multisample->count : 1;
    backend_descriptor.multisample.mask = 0xffffffff;

    Optional<String> fragment_entry_point;
    Vector<WGPUConstantEntry> fragment_constants;
    Vector<String> fragment_constant_keys;
    Vector<WGPUBlendState> blends;
    Vector<WGPUColorTargetState> targets;
    WGPUFragmentState fragment = {};
    if (descriptor.fragment.has_value()) {
        auto const& state = *descriptor.fragment;
        blends.ensure_capacity(state.targets.size());
        for (auto const& target : state.targets) {
            WGPUColorTargetState backend_target = {};
            backend_target.format = texture_format(target.format);
            backend_target.writeMask = target.write_mask;
            if (target.blend.has_value()) {
                auto component = [](auto const& source) {
                    return WGPUBlendComponent { blend_operation(source.operation), blend_factor(source.src_factor), blend_factor(source.dst_factor) };
                };
                blends.unchecked_append({ component(target.blend->color), component(target.blend->alpha) });
                backend_target.blend = &blends.last();
            }
            targets.append(backend_target);
        }
        fragment.module = state.module->handle();
        fragment.entryPoint = WGPUStringView { nullptr, WGPU_STRLEN };
        append_constants(state.constants, fragment_constants, fragment_constant_keys);
        if (state.entry_point.has_value()) {
            fragment_entry_point = state.entry_point->to_utf8();
            fragment.entryPoint = Backend::string_view(fragment_entry_point->bytes_as_string_view());
        }
        fragment.constantCount = fragment_constants.size();
        fragment.constants = fragment_constants.data();
        fragment.targetCount = targets.size();
        fragment.targets = targets.data();
        backend_descriptor.fragment = &fragment;
    }

    Optional<ByteString> backend_validation_error;
    auto pipeline = create_pipeline_and_capture_validation_error<WGPURenderPipeline>(
        m_handle,
        [&] { return wgpuDeviceCreateRenderPipeline(m_handle, &backend_descriptor); },
        [](WGPURenderPipeline handle) { wgpuRenderPipelineRelease(handle); },
        backend_validation_error);
    if (backend_validation_error.has_value())
        report_error_or_capture(WGPUErrorType_Validation, move(*backend_validation_error));
    auto writes_depth = descriptor.depth_stencil.has_value() && descriptor.depth_stencil->format != "stencil8"sv && descriptor.depth_stencil->depth_write_enabled;
    Vector<WGPUTextureFormat> color_formats;
    if (descriptor.fragment.has_value()) {
        for (auto const& target : descriptor.fragment->targets)
            color_formats.append(texture_format(target.format));
    }
    auto depth_stencil_format = descriptor.depth_stencil.has_value() ? texture_format(descriptor.depth_stencil->format) : WGPUTextureFormat_Undefined;
    auto sample_count = descriptor.multisample.has_value() ? descriptor.multisample->count : 1;
    return GPURenderPipeline::create(pipeline, pipeline && writes_depth, pipeline && writes_stencil, move(color_formats), depth_stencil_format, sample_count);
}

void GPUDevice::create_render_pipeline_async(Bindings::GPURenderPipelineDescriptor const& descriptor, GC::Ref<WebIDL::Promise> promise)
{
    m_is_creating_async_pipeline = true;
    auto pipeline = create_render_pipeline(descriptor);
    m_is_creating_async_pipeline = false;
    if (!pipeline->handle()) {
        WebIDL::reject_promise(*m_realm, promise, Backend::wrap_value(*m_realm, GPUPipelineError::create(Bindings::GPUPipelineErrorReason::Validation, "Failed to create render pipeline"_utf16)));
        return;
    }
    WebIDL::resolve_promise(*m_realm, promise, Backend::wrap_value(*m_realm, pipeline));
}

void GPUDevice::create_compute_pipeline_async(Bindings::GPUComputePipelineDescriptor const& descriptor, GC::Ref<WebIDL::Promise> promise)
{
    m_is_creating_async_pipeline = true;
    auto pipeline = create_compute_pipeline(descriptor);
    m_is_creating_async_pipeline = false;
    if (!pipeline->handle()) {
        WebIDL::reject_promise(*m_realm, promise, Backend::wrap_value(*m_realm, GPUPipelineError::create(Bindings::GPUPipelineErrorReason::Validation, "Failed to create compute pipeline"_utf16)));
        return;
    }
    WebIDL::resolve_promise(*m_realm, promise, Backend::wrap_value(*m_realm, pipeline));
}

// https://www.w3.org/TR/webgpu/#dom-gpudevice-createcommandencoder
GC::Ref<GPUCommandEncoder> GPUDevice::create_command_encoder(Bindings::GPUCommandEncoderDescriptor const& descriptor)
{
    auto label = descriptor.label.to_utf8();
    WGPUCommandEncoderDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    return GPUCommandEncoder::create(wgpuDeviceCreateCommandEncoder(m_handle, &backend_descriptor), *this);
}

GC::Ref<GPUQuerySet> GPUDevice::create_query_set(Bindings::GPUQuerySetDescriptor const& descriptor)
{
    WGPUQuerySetDescriptor backend_descriptor = {};
    auto label = descriptor.label.to_utf8();
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.type = descriptor.type == "occlusion"_utf16 ? WGPUQueryType_Occlusion : WGPUQueryType_Timestamp;
    backend_descriptor.count = descriptor.count;
    return GPUQuerySet::create(wgpuDeviceCreateQuerySet(m_handle, &backend_descriptor));
}

GC::Ref<GPURenderBundleEncoder> GPUDevice::create_render_bundle_encoder(Bindings::GPURenderBundleEncoderDescriptor const& descriptor)
{
    Vector<WGPUTextureFormat> formats;
    for (auto const& format : descriptor.color_formats)
        formats.append(texture_format(format));
    WGPURenderBundleEncoderDescriptor backend_descriptor = {};
    auto label = descriptor.label.to_utf8();
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.colorFormatCount = formats.size();
    backend_descriptor.colorFormats = formats.data();
    if (descriptor.depth_stencil_format.has_value())
        backend_descriptor.depthStencilFormat = texture_format(*descriptor.depth_stencil_format);
    backend_descriptor.sampleCount = descriptor.sample_count;
    backend_descriptor.depthReadOnly = descriptor.depth_read_only;
    backend_descriptor.stencilReadOnly = descriptor.stencil_read_only;
    return GPURenderBundleEncoder::create(wgpuDeviceCreateRenderBundleEncoder(m_handle, &backend_descriptor), *this, move(formats), descriptor.depth_stencil_format.has_value() ? texture_format(*descriptor.depth_stencil_format) : WGPUTextureFormat_Undefined, descriptor.sample_count, descriptor.depth_read_only, descriptor.stencil_read_only);
}

JS::Value GPUDevice::features(JS::Realm& realm)
{
    if (!m_features)
        m_features = make_supported_features(realm, m_handle);
    return m_features.ptr();
}

GC::Ref<GPUSupportedLimits> GPUDevice::limits(JS::Realm& realm)
{
    if (!m_limits) {
        WGPULimits backend_limits = WGPU_LIMITS_INIT;
        wgpuDeviceGetLimits(m_handle, &backend_limits);
        m_limits = make_supported_limits(realm, backend_limits);
    }
    return *m_limits;
}

}
