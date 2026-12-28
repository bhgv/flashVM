/* Copyright (c) 2026 bhgv
 * EN: Atomic color reference draw over common indexed geometry and AGAL.
 * RU: Атомарная эталонная отрисовка цвета поверх общей геометрии и AGAL.
 */
#include "graphics_draw_private.h"
#include "graphics_stencil_private.h"
#include "graphics_target_private.h"
#include <stdlib.h>
#include <string.h>


/* EN: Copy three uint16 indices, fetch and run their selected vertex shaders.
 * Borrow target and handle until return; only target scratch can change.
 * RU: Копировать три uint16-индекса, читать и выполнять выбранный вершинный
 * шейдер. Заимствовать target и токен до возврата; менять только scratch. */
static FVM_Result triangle(FvmDrawTarget *target, FVM_GraphicsHandle indices, size_t first)
{
    unsigned char wire[6];
    FVM_GraphicsShaderOutputs vertices[FVM_DRAW_TRIANGLE_VERTICES];
    unsigned int i;
    FVM_Result result = fvm_graphics_buffer_read_elements(target->device, indices,
        first, FVM_DRAW_TRIANGLE_VERTICES, wire, sizeof(wire));
    if (result != FVM_OK)
    {
        return result;
    }
    for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
    {
        size_t index = (size_t)wire[i * 2U] | ((size_t)wire[i * 2U + 1U] << 8);
        vertices[i].struct_size = sizeof(vertices[i]);
        result = fvm_graphics_program_run_bound_vertex(target->device, index, vertices + i);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return fvm_draw_clipped(target, vertices);
}


/* EN/RU: Contract/Договор — graphics_draw.h. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_counted(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    FVM_GraphicsDrawWork work, void *work_state)
{
    const DeviceBuffer *entry;
    FVM_GraphicsHandle program;
    FvmDrawTarget target;
    size_t i;
    size_t bytes;
    size_t depth_bytes;
    unsigned char *attachment;
    unsigned int height;
    int use_depth;
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_device_lookup(device, indices);
    if (!entry || !entry->native || entry->kind != FVM_GRAPHICS_BUFFER_INDEX_U16 ||
        first_index > entry->elements || count > (entry->elements - first_index) / FVM_DRAW_TRIANGLE_VERTICES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!count)
    {
        return FVM_OK;
    }
    if (count > FVM_GRAPHICS_DRAW_MAX_TRIANGLES || !device->draw.read_back ||
        !device->draw.replace_back || !device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    result = fvm_graphics_program_get_bound(device, &program);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_graphics_program_preflight_textures(device, program, &target.texture_reads_per_fragment);
    if (result != FVM_OK)
    {
        return result;
    }
    target.device = device;
    target.work = work;
    target.work_state = work_state;
    fvm_graphics_target_size(device, &target.width, &height);
    target.samples_left = FVM_GRAPHICS_DRAW_MAX_SAMPLES;
    target.texture_reads_left = FVM_GRAPHICS_DRAW_MAX_TEXEL_READS;
    if (device->target.texture.token)
    {
        target.state = device->target.pipeline;
    }
    else if (device->pipeline_valid)
    {
        target.state = device->pipeline_state;
    }
    else
    {
        result = fvm_graphics_pipeline_init(&target.state, target.width, height);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    target.stencil = *fvm_graphics_target_stencil(device);
    use_depth = target.state.depth_test || target.state.depth_write ||
        fvm_draw_stencil_active(&target.stencil.front) || fvm_draw_stencil_active(&target.stencil.back);
    attachment = fvm_graphics_target_depth(device, &depth_bytes);
    if (!use_depth)
    {
        depth_bytes = 0U;
    }
    if (use_depth && !depth_bytes)
    {
        return FVM_UNSUPPORTED;
    }
    target.depth = NULL;
    /* EN: Scratch is bounded by the configured back color and D24S8 sizes.
     * Only the final replacement can affect the provider; earlier errors
     * discard the complete working image, not just the last triangle.
     * RU: Scratch ограничен размерами back color и D24S8.
     * Только последняя замена меняет провайдер; предыдущие ошибки
     * отбрасывают всю рабочую картинку, не только последний треугольник. */
    bytes = (size_t)target.width * height * 4U;
    if (work)
    {
        /* EN: Account for both surface copies before allocation.
         * RU: Учесть обе копии поверхности до выделения. */
        const size_t copy_units = (bytes / 4096U + (bytes % 4096U != 0U) +
            depth_bytes / 4096U + (depth_bytes % 4096U != 0U)) * 2U;
        result = work(work_state, copy_units);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    target.pixels = (unsigned char *)malloc(bytes);
    if (!target.pixels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (depth_bytes)
    {
        target.depth = (unsigned char *)malloc(depth_bytes);
        if (!target.depth)
        {
            free(target.pixels);
            return FVM_OUT_OF_MEMORY;
        }
        memcpy(target.depth, attachment, depth_bytes);
    }
    result = fvm_graphics_target_read(device, target.pixels, bytes);
    for (i = 0; result == FVM_OK && i < count; ++i)
    {
        result = work ? work(work_state, 1U) : FVM_OK;
        if (result == FVM_OK)
        {
            result = triangle(&target, indices, first_index + i * FVM_DRAW_TRIANGLE_VERTICES);
        }
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_target_replace(device, target.pixels, bytes);
        /* EN: Publish color first; the common depth copy cannot fail.
         * RU: Сначала опубликовать цвет; копия общей глубины безошибочна. */
        if (result == FVM_OK && depth_bytes)
        {
            memcpy(attachment, target.depth, depth_bytes);
        }
    }
    free(target.depth);
    free(target.pixels);
    return result;
}

/* EN/RU: Unmetered host entry / Вход хоста без внешнего учёта. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count)
{
    return fvm_graphics_device_draw_triangles_counted(device, indices, first_index, count, NULL, NULL);
}
