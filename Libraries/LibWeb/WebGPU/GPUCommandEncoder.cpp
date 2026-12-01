/*
 * Copyright (c) 2026, Ladybird Windows WebGPU port
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibWeb/WebGPU/Formats.h>
#include <LibWeb/WebGPU/GPUBindGroup.h>
#include <LibWeb/WebGPU/GPUCommandEncoder.h>
#include <LibWeb/WebGPU/GPUDevice.h>

namespace Web::WebGPU {

GC_DEFINE_ALLOCATOR(GPUCommandEncoder);

GC::Ref<GPUCommandEncoder> GPUCommandEncoder::create(WGPUCommandEncoder handle, GPUDevice& device)
{
    return GC::Heap::the().allocate<GPUCommandEncoder>(handle, device);
}

void GPUCommandEncoder::visit_edges(Cell::Visitor& visitor)
{
    Base::visit_edges(visitor);
    visitor.visit(m_device);
    for (auto& view : m_attachment_views)
        visitor.visit(view);
    for (auto& texture : m_attachment_textures)
        visitor.visit(texture);
    for (auto& buffer : m_used_buffers)
        visitor.visit(buffer);
}

GPUCommandEncoder::~GPUCommandEncoder()
{
    if (m_handle)
        wgpuCommandEncoderRelease(m_handle);
}

void GPUCommandEncoder::push_debug_group(Utf16String const& label)
{
    if (!m_handle || m_has_validation_error)
        return;
    ++m_debug_group_depth;
    auto utf8 = label.to_utf8();
    wgpuCommandEncoderPushDebugGroup(m_handle, Backend::string_view(utf8.bytes_as_string_view()));
}

void GPUCommandEncoder::pop_debug_group()
{
    if (m_debug_group_depth == 0) {
        m_has_validation_error = true;
        if (m_device)
            m_device->report_validation_error("Cannot pop a debug group when none are pushed"sv);
        return;
    }
    --m_debug_group_depth;
    if (!m_handle || m_has_validation_error)
        return;
    wgpuCommandEncoderPopDebugGroup(m_handle);
}

void GPUCommandEncoder::insert_debug_marker(Utf16String const& label)
{
    auto utf8 = label.to_utf8();
    wgpuCommandEncoderInsertDebugMarker(m_handle, Backend::string_view(utf8.bytes_as_string_view()));
}

void GPUCommandEncoder::clear_buffer(GC::Ref<GPUBuffer> buffer, u64 offset, Optional<u64> size)
{
    if (!buffer->handle()) {
        m_has_validation_error = true;
        if (m_device)
            m_device->report_validation_error("clearBuffer uses an invalid or mapped buffer"sv);
        return;
    }
    m_used_buffers.append(buffer);
    wgpuCommandEncoderClearBuffer(m_handle, buffer->handle(), offset, size.value_or(WGPU_WHOLE_SIZE));
}

// https://www.w3.org/TR/webgpu/#dom-gpucommandencoder-begincomputepass
GC::Ref<GPUComputePassEncoder> GPUCommandEncoder::begin_compute_pass(GPUComputePassDescriptor const& descriptor)
{
    WGPUComputePassDescriptor backend_descriptor = {};
    auto label = descriptor.label.to_utf8();
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    Optional<WGPUPassTimestampWrites> timestamp_writes;
    if (descriptor.timestamp_writes.has_value()) {
        auto const& source = *descriptor.timestamp_writes;
        timestamp_writes = WGPU_PASS_TIMESTAMP_WRITES_INIT;
        timestamp_writes->querySet = source.query_set->handle();
        if (source.beginning_of_pass_write_index.has_value())
            timestamp_writes->beginningOfPassWriteIndex = *source.beginning_of_pass_write_index;
        if (source.end_of_pass_write_index.has_value())
            timestamp_writes->endOfPassWriteIndex = *source.end_of_pass_write_index;
        backend_descriptor.timestampWrites = &*timestamp_writes;
    }
    return GPUComputePassEncoder::create(wgpuCommandEncoderBeginComputePass(m_handle, &backend_descriptor), *this);
}

void GPUCommandEncoder::track_bind_group(GPUBindGroup const& bind_group)
{
    for (auto const& buffer : bind_group.buffers())
        track_buffer(buffer);
    for (auto const& texture : bind_group.textures())
        track_texture(texture);
    for (auto const& view : bind_group.texture_views())
        track_texture_view(view);
}

static WGPULoadOp load_op(Utf16String const& string)
{
    return string == "load"sv ? WGPULoadOp_Load : WGPULoadOp_Clear;
}

static WGPUStoreOp store_op(Utf16String const& string)
{
    return string == "discard"sv ? WGPUStoreOp_Discard : WGPUStoreOp_Store;
}

// Attachments accept either a view or a texture; for a texture, a default view is created for the call.
template<typename ViewOrTexture>
static WGPUTextureView view_of(ViewOrTexture const& value, Vector<WGPUTextureView>& temporary_views)
{
    return value.visit(
        [](GC::Ref<GPUTextureView> const& view) -> WGPUTextureView { return view->handle(); },
        [&](GC::Ref<GPUTexture> const& texture) -> WGPUTextureView {
            temporary_views.append(wgpuTextureCreateView(texture->handle(), nullptr));
            return temporary_views.last();
        });
}

template<typename ViewOrTexture>
static bool is_invalid_attachment(ViewOrTexture const& value, u32 required_usage)
{
    return value.visit(
        [&](GC::Ref<GPUTextureView> const& view) { return !view->handle() || view->is_from_destroyed_texture() || (view->usage() & required_usage) == 0; },
        [&](GC::Ref<GPUTexture> const& texture) { return !texture->handle() || texture->is_destroyed() || (texture->usage() & required_usage) == 0; });
}

template<typename ViewOrTexture>
static bool has_transient_attachment_usage(ViewOrTexture const& value)
{
    return value.visit(
        [](GC::Ref<GPUTextureView> const& view) { return view->usage() & WGPUTextureUsage_TransientAttachment; },
        [](GC::Ref<GPUTexture> const& texture) { return texture->usage() & WGPUTextureUsage_TransientAttachment; });
}

// https://www.w3.org/TR/webgpu/#dom-gpucommandencoder-beginrenderpass
GC::Ref<GPURenderPassEncoder> GPUCommandEncoder::begin_render_pass(Bindings::GPURenderPassDescriptor const& descriptor)
{
    auto label = descriptor.label.to_utf8();
    Vector<WGPURenderPassColorAttachment> colors;
    Vector<WGPUTextureView> temporary_views;
    for (auto const& attachment : descriptor.color_attachments) {
        WGPURenderPassColorAttachment color = {};
        color.view = view_of(attachment.view, temporary_views);
        if (attachment.resolve_target.has_value())
            color.resolveTarget = view_of(*attachment.resolve_target, temporary_views);
        color.depthSlice = attachment.depth_slice.value_or(WGPU_DEPTH_SLICE_UNDEFINED);
        color.loadOp = load_op(attachment.load_op);
        color.storeOp = store_op(attachment.store_op);
        if (attachment.clear_value.has_value()) {
            attachment.clear_value->visit([&](auto const& value) {
                if constexpr (requires { value.r; }) {
                    color.clearValue = { value.r, value.g, value.b, value.a };
                } else {
                    if (value.size() == 4)
                        color.clearValue = { value[0], value[1], value[2], value[3] };
                }
            });
        }
        colors.append(color);
    }

    WGPURenderPassDescriptor backend_descriptor = {};
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    backend_descriptor.colorAttachmentCount = colors.size();
    backend_descriptor.colorAttachments = colors.data();
    if (descriptor.occlusion_query_set)
        backend_descriptor.occlusionQuerySet = descriptor.occlusion_query_set->handle();

    Optional<WGPUPassTimestampWrites> timestamp_writes;
    if (descriptor.timestamp_writes.has_value()) {
        auto const& source = *descriptor.timestamp_writes;
        timestamp_writes = WGPU_PASS_TIMESTAMP_WRITES_INIT;
        timestamp_writes->querySet = source.query_set->handle();
        if (source.beginning_of_pass_write_index.has_value())
            timestamp_writes->beginningOfPassWriteIndex = *source.beginning_of_pass_write_index;
        if (source.end_of_pass_write_index.has_value())
            timestamp_writes->endOfPassWriteIndex = *source.end_of_pass_write_index;
        backend_descriptor.timestampWrites = &*timestamp_writes;
    }

    WGPURenderPassDepthStencilAttachment depth = {};
    if (descriptor.depth_stencil_attachment.has_value()) {
        auto const& attachment = *descriptor.depth_stencil_attachment;
        depth.view = view_of(attachment.view, temporary_views);
        depth.depthClearValue = attachment.depth_clear_value;
        if (attachment.depth_load_op.has_value())
            depth.depthLoadOp = load_op(*attachment.depth_load_op);
        if (attachment.depth_store_op.has_value())
            depth.depthStoreOp = store_op(*attachment.depth_store_op);
        if (attachment.stencil_load_op.has_value())
            depth.stencilLoadOp = load_op(*attachment.stencil_load_op);
        if (attachment.stencil_store_op.has_value())
            depth.stencilStoreOp = store_op(*attachment.stencil_store_op);
        depth.depthReadOnly = attachment.depth_read_only;
        depth.stencilReadOnly = attachment.stencil_read_only;
        backend_descriptor.depthStencilAttachment = &depth;
    }

    bool has_invalid_attachment = false;
    for (auto const& attachment : descriptor.color_attachments) {
        has_invalid_attachment |= is_invalid_attachment(attachment.view, WGPUTextureUsage_RenderAttachment);
        has_invalid_attachment |= attachment.depth_slice.has_value() && *attachment.depth_slice == WGPU_DEPTH_SLICE_UNDEFINED;
        if (has_transient_attachment_usage(attachment.view))
            has_invalid_attachment |= attachment.load_op != "clear"sv || attachment.store_op != "discard"sv;
        if (attachment.resolve_target.has_value()) {
            has_invalid_attachment |= is_invalid_attachment(*attachment.resolve_target, WGPUTextureUsage_RenderAttachment);
            has_invalid_attachment |= has_transient_attachment_usage(*attachment.resolve_target);
        }
    }
    if (descriptor.depth_stencil_attachment.has_value()) {
        has_invalid_attachment |= is_invalid_attachment(descriptor.depth_stencil_attachment->view, WGPUTextureUsage_RenderAttachment);
        auto const& attachment = *descriptor.depth_stencil_attachment;
        auto const format = attachment.view.visit(
            [](GC::Ref<GPUTextureView> const& view) { return texture_format(view->format()); },
            [](GC::Ref<GPUTexture> const& texture) { return texture->native_format(); });
        bool const has_depth = format != WGPUTextureFormat_Stencil8;
        bool const has_stencil = format == WGPUTextureFormat_Stencil8 || format == WGPUTextureFormat_Depth24PlusStencil8 || format == WGPUTextureFormat_Depth32FloatStencil8;
        auto const transient = has_transient_attachment_usage(attachment.view);
        auto validate_aspect_ops = [&](bool has_aspect, bool read_only, Optional<Utf16String> const& load_op, Optional<Utf16String> const& store_op) {
            auto const both_present = load_op.has_value() && store_op.has_value();
            auto const neither_present = !load_op.has_value() && !store_op.has_value();
            if (!has_aspect || read_only)
                has_invalid_attachment |= !neither_present;
            else
                has_invalid_attachment |= !both_present;
            if (transient && has_aspect)
                has_invalid_attachment |= !both_present || *load_op != "clear"sv || *store_op != "discard"sv;
        };
        validate_aspect_ops(has_depth, attachment.depth_read_only, attachment.depth_load_op, attachment.depth_store_op);
        validate_aspect_ops(has_stencil, attachment.stencil_read_only, attachment.stencil_load_op, attachment.stencil_store_op);
    }

    auto retain_attachment = [&](auto const& value) {
        value.visit(
            [&](GC::Ref<GPUTextureView> const& view) { m_attachment_views.append(view); },
            [&](GC::Ref<GPUTexture> const& texture) { m_attachment_textures.append(texture); });
    };
    for (auto const& attachment : descriptor.color_attachments) {
        retain_attachment(attachment.view);
        if (attachment.resolve_target.has_value())
            retain_attachment(*attachment.resolve_target);
    }
    if (descriptor.depth_stencil_attachment.has_value())
        retain_attachment(descriptor.depth_stencil_attachment->view);

    if (has_invalid_attachment) {
        mark_validation_error("Render pass attachment views must have RENDER_ATTACHMENT usage"sv);
        for (auto* view : temporary_views)
            wgpuTextureViewRelease(view);
        return GPURenderPassEncoder::create(nullptr, *this);
    }

    auto pass = GPURenderPassEncoder::create(wgpuCommandEncoderBeginRenderPass(m_handle, &backend_descriptor), *this);
    for (auto* view : temporary_views)
        wgpuTextureViewRelease(view);
    return pass;
}

// https://www.w3.org/TR/webgpu/#dom-gpucommandencoder-copybuffertobuffer
void GPUCommandEncoder::copy_buffer_to_buffer(GC::Ref<GPUBuffer> source, u64 source_offset, GC::Ref<GPUBuffer> destination, u64 destination_offset, u64 size)
{
    if (!source->handle() || !destination->handle()) {
        m_has_validation_error = true;
        if (m_device)
            m_device->report_validation_error("copyBufferToBuffer uses an invalid or mapped buffer"sv);
        return;
    }
    m_used_buffers.append(source);
    m_used_buffers.append(destination);
    wgpuCommandEncoderCopyBufferToBuffer(m_handle, source->handle(), source_offset, destination->handle(), destination_offset, size);
}

void GPUCommandEncoder::copy_buffer_to_buffer(GC::Ref<GPUBuffer> source, GC::Ref<GPUBuffer> destination)
{
    if (!source->handle() || !destination->handle()) {
        m_has_validation_error = true;
        if (m_device)
            m_device->report_validation_error("copyBufferToBuffer uses an invalid or mapped buffer"sv);
        return;
    }
    m_used_buffers.append(source);
    m_used_buffers.append(destination);
    auto size = min(source->size(), destination->size());
    wgpuCommandEncoderCopyBufferToBuffer(m_handle, source->handle(), 0, destination->handle(), 0, size);
}

void GPUCommandEncoder::resolve_query_set(GC::Ref<GPUQuerySet> query_set, u32 first_query, u32 query_count, GC::Ref<GPUBuffer> destination, u64 destination_offset)
{
    m_used_buffers.append(destination);
    wgpuCommandEncoderResolveQuerySet(m_handle, query_set->handle(), first_query, query_count, destination->handle(), destination_offset);
}

void GPUCommandEncoder::write_timestamp(GC::Ref<GPUQuerySet> query_set, u32 query_index)
{
    wgpuCommandEncoderWriteTimestamp(m_handle, query_set->handle(), query_index);
}

void GPUCommandEncoder::copy_texture_to_texture(Bindings::GPUImageCopyTexture const& source, Bindings::GPUImageCopyTexture const& destination, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const& copy_size)
{
    if (!source.texture->handle() || !destination.texture->handle() || source.texture->device() != m_device.ptr() || destination.texture->device() != m_device.ptr()) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToTexture uses an invalid or incompatible texture";
        return;
    }
    m_attachment_textures.append(source.texture);
    if (destination.texture.ptr() != source.texture.ptr())
        m_attachment_textures.append(destination.texture);
    if (source.texture->is_destroyed() || destination.texture->is_destroyed())
        return;
    WGPUOrigin3D source_origin = {};
    source.origin.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0)
                source_origin.x = values[0];
            if (values.size() > 1)
                source_origin.y = values[1];
            if (values.size() > 2)
                source_origin.z = values[2];
        },
        [&](Bindings::GPUOrigin3DDict const& value) { source_origin = { value.x, value.y, value.z }; });
    WGPUOrigin3D destination_origin = {};
    destination.origin.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0)
                destination_origin.x = values[0];
            if (values.size() > 1)
                destination_origin.y = values[1];
            if (values.size() > 2)
                destination_origin.z = values[2];
        },
        [&](Bindings::GPUOrigin3DDict const& value) { destination_origin = { value.x, value.y, value.z }; });
    WGPUExtent3D extent = { 1, 1, 1 };
    copy_size.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0)
                extent.width = values[0];
            if (values.size() > 1)
                extent.height = values[1];
            if (values.size() > 2)
                extent.depthOrArrayLayers = values[2];
        },
        [&](Bindings::GPUCopyExtent3DDict const& value) { extent = { value.width, value.height, value.depth_or_array_layers }; });

    if (!texture_copy_aspect_is_valid(source.texture->native_format(), source.aspect, false)
        || !texture_copy_aspect_is_valid(destination.texture->native_format(), destination.aspect, true)
        || !source.texture->is_valid_copy_region(source.mip_level, source_origin, extent, WGPUTextureUsage_CopySrc)
        || !destination.texture->is_valid_copy_region(destination.mip_level, destination_origin, extent, WGPUTextureUsage_CopyDst)) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToTexture uses an invalid copy region or texture usage";
        return;
    }
    if (!extent.width || !extent.height || !extent.depthOrArrayLayers)
        return;
    WGPUTexelCopyTextureInfo source_info = {};
    source_info.texture = source.texture->handle();
    source_info.mipLevel = source.mip_level;
    source_info.origin = source_origin;
    source_info.aspect = texture_copy_aspect(source.aspect);
    WGPUTexelCopyTextureInfo destination_info = {};
    destination_info.texture = destination.texture->handle();
    destination_info.mipLevel = destination.mip_level;
    destination_info.origin = destination_origin;
    destination_info.aspect = texture_copy_aspect(destination.aspect);
    wgpuCommandEncoderCopyTextureToTexture(m_handle, &source_info, &destination_info, &extent);
}

void GPUCommandEncoder::copy_texture_to_buffer(Bindings::GPUImageCopyTexture const& source, Bindings::GPUImageCopyBuffer const& destination, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const& copy_size)
{
    if (!source.texture->handle() || source.texture->device() != m_device.ptr() || !destination.buffer->handle() || destination.buffer->device() != m_device.ptr()) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToBuffer uses an invalid or incompatible resource";
        return;
    }
    m_attachment_textures.append(source.texture);
    if (source.texture->is_destroyed())
        return;
    m_used_buffers.append(destination.buffer);
    WGPUOrigin3D origin = {};
    source.origin.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0)
                origin.x = values[0];
            if (values.size() > 1)
                origin.y = values[1];
            if (values.size() > 2)
                origin.z = values[2];
        },
        [&](Bindings::GPUOrigin3DDict const& value) { origin = { value.x, value.y, value.z }; });
    WGPUExtent3D extent = { 1, 1, 1 };
    copy_size.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0)
                extent.width = values[0];
            if (values.size() > 1)
                extent.height = values[1];
            if (values.size() > 2)
                extent.depthOrArrayLayers = values[2];
        },
        [&](Bindings::GPUCopyExtent3DDict const& value) { extent = { value.width, value.height, value.depth_or_array_layers }; });

    if (!texture_copy_aspect_is_valid(source.texture->native_format(), source.aspect, false)
        || !source.texture->is_valid_copy_region(source.mip_level, origin, extent, WGPUTextureUsage_CopySrc)) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToBuffer uses an invalid copy region or texture usage";
        return;
    }
    if (!(destination.buffer->usage() & WGPUBufferUsage_CopyDst)) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToBuffer destination buffer lacks COPY_DST usage";
        return;
    }
    if (destination.offset > destination.buffer->size()) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToBuffer offset exceeds the destination buffer size";
        return;
    }
    if (!texture_copy_layout_is_valid(source.texture->native_format(), destination.bytes_per_row, destination.rows_per_image, extent, true, source.aspect)) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToBuffer has an invalid bytesPerRow or rowsPerImage layout";
        return;
    }
    if (texture_copy_required_bytes(source.texture->native_format(), destination.bytes_per_row, destination.rows_per_image, extent, destination.offset, source.aspect) > destination.buffer->size()) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyTextureToBuffer destination buffer is too small for the copy";
        return;
    }
    if (!extent.width || !extent.height || !extent.depthOrArrayLayers)
        return;
    if ((destination.bytes_per_row.has_value() && *destination.bytes_per_row == 0) || (destination.rows_per_image.has_value() && *destination.rows_per_image == 0)) {
        m_has_validation_error = true;
        if (m_device)
            m_device->report_validation_error("copyTextureToBuffer has a zero copy stride"sv);
        return;
    }

    WGPUTexelCopyTextureInfo source_info = {};
    source_info.texture = source.texture->handle();
    source_info.mipLevel = source.mip_level;
    source_info.origin = origin;
    source_info.aspect = texture_copy_aspect(source.aspect);
    WGPUTexelCopyBufferInfo destination_info = {};
    destination_info.buffer = destination.buffer->handle();
    destination_info.layout.offset = destination.offset;
    destination_info.layout.bytesPerRow = destination.bytes_per_row.value_or(WGPU_COPY_STRIDE_UNDEFINED);
    destination_info.layout.rowsPerImage = destination.rows_per_image.value_or(WGPU_COPY_STRIDE_UNDEFINED);
    wgpuCommandEncoderCopyTextureToBuffer(m_handle, &source_info, &destination_info, &extent);
}

void GPUCommandEncoder::copy_buffer_to_texture(Bindings::GPUImageCopyBuffer const& source, Bindings::GPUImageCopyTexture const& destination, Variant<Vector<WebIDL::UnsignedLong>, Bindings::GPUCopyExtent3DDict> const& copy_size)
{
    if (!source.buffer->handle() || source.buffer->device() != m_device.ptr() || !destination.texture->handle() || destination.texture->device() != m_device.ptr()) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyBufferToTexture uses an invalid or incompatible resource";
        return;
    }
    m_attachment_textures.append(destination.texture);
    if (destination.texture->is_destroyed())
        return;
    m_used_buffers.append(source.buffer);
    WGPUOrigin3D origin = {};
    destination.origin.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0)
                origin.x = values[0];
            if (values.size() > 1)
                origin.y = values[1];
            if (values.size() > 2)
                origin.z = values[2];
        },
        [&](Bindings::GPUOrigin3DDict const& value) { origin = { value.x, value.y, value.z }; });
    WGPUExtent3D extent = { 1, 1, 1 };
    copy_size.visit(
        [&](Vector<WebIDL::UnsignedLong> const& values) {
            if (values.size() > 0)
                extent.width = values[0];
            if (values.size() > 1)
                extent.height = values[1];
            if (values.size() > 2)
                extent.depthOrArrayLayers = values[2];
        },
        [&](Bindings::GPUCopyExtent3DDict const& value) { extent = { value.width, value.height, value.depth_or_array_layers }; });

    if (!texture_copy_aspect_is_valid(destination.texture->native_format(), destination.aspect, true)
        || !destination.texture->is_valid_copy_region(destination.mip_level, origin, extent, WGPUTextureUsage_CopyDst)) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyBufferToTexture uses an invalid copy region or texture usage";
        return;
    }
    if (!(source.buffer->usage() & WGPUBufferUsage_CopySrc)) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyBufferToTexture source buffer lacks COPY_SRC usage";
        return;
    }
    if (source.offset > source.buffer->size()) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyBufferToTexture offset exceeds the source buffer size";
        return;
    }
    if (!texture_copy_layout_is_valid(destination.texture->native_format(), source.bytes_per_row, source.rows_per_image, extent, true, destination.aspect)) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyBufferToTexture has an invalid bytesPerRow or rowsPerImage layout";
        return;
    }
    auto required_copy_bytes = texture_copy_required_bytes(destination.texture->native_format(), source.bytes_per_row, source.rows_per_image, extent, source.offset, destination.aspect);
    if (required_copy_bytes > source.buffer->size()) {
        m_has_validation_error = true;
        m_pending_validation_error_message = "copyBufferToTexture source buffer is too small for the copy";
        return;
    }
    if (!extent.width || !extent.height || !extent.depthOrArrayLayers)
        return;
    if ((source.bytes_per_row.has_value() && *source.bytes_per_row == 0) || (source.rows_per_image.has_value() && *source.rows_per_image == 0)) {
        m_has_validation_error = true;
        if (m_device)
            m_device->report_validation_error("copyBufferToTexture has a zero copy stride"sv);
        return;
    }

    WGPUTexelCopyBufferInfo source_info = {};
    source_info.buffer = source.buffer->handle();
    source_info.layout.offset = source.offset;
    source_info.layout.bytesPerRow = source.bytes_per_row.value_or(WGPU_COPY_STRIDE_UNDEFINED);
    source_info.layout.rowsPerImage = source.rows_per_image.value_or(WGPU_COPY_STRIDE_UNDEFINED);
    WGPUTexelCopyTextureInfo destination_info = {};
    destination_info.texture = destination.texture->handle();
    destination_info.mipLevel = destination.mip_level;
    destination_info.origin = origin;
    destination_info.aspect = texture_copy_aspect(destination.aspect);
    wgpuCommandEncoderCopyBufferToTexture(m_handle, &source_info, &destination_info, &extent);
}

// https://www.w3.org/TR/webgpu/#dom-gpucommandencoder-finish
GC::Ref<GPUCommandBuffer> GPUCommandEncoder::finish(GPUCommandBufferDescriptor const& descriptor)
{
    if (m_debug_group_depth != 0) {
        m_has_validation_error = true;
        if (m_device)
            m_device->report_validation_error("Command encoder has unclosed debug groups"sv);
    }
    if (m_pending_validation_error_message.has_value() && m_device)
        m_device->report_validation_error(m_pending_validation_error_message.release_value());
    if (m_has_validation_error)
        return GPUCommandBuffer::create(nullptr, *m_device);
    WGPUCommandBufferDescriptor backend_descriptor = {};
    auto label = descriptor.label.to_utf8();
    backend_descriptor.label = Backend::string_view(label.bytes_as_string_view());
    return GPUCommandBuffer::create(wgpuCommandEncoderFinish(m_handle, &backend_descriptor), *m_device, move(m_attachment_views), move(m_attachment_textures), move(m_used_buffers));
}

}
