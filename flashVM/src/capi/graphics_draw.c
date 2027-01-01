/* Copyright (c) 2026 bhgv
 * EN: Atomic color reference draw over common indexed geometry and AGAL.
 * RU: Атомарная эталонная отрисовка цвета поверх общей геометрии и AGAL.
 */
#include "graphics_draw_private.h"
#include "graphics_preview_draw.h"
#include <stdint.h>
#include <float.h>
#include "graphics_program_private.h"
#include "graphics_acceleration.h"
#include <limits.h>
#include "graphics_multisample_private.h"
#include "flashvm/graphics_multisample.h"
#include "flashvm/graphics_render_texture_depth.h"
#include "graphics_stencil_private.h"
#include <stdlib.h>
#include <string.h>


/* EN: Copy three uint16 indices, fetch and run their selected vertex shaders.
 * paid skips prepaid vertex charges. Borrow target and handle until return; only target scratch can change.
 * RU: Копировать три uint16-индекса, читать и выполнять выбранный вершинный
 * шейдер. При paid вершины уже учтены. Заимствовать target и токен до возврата; менять только scratch. */
static FVM_Result triangle(FvmDrawTarget *target, FVM_GraphicsHandle indices, size_t first, int paid)
{
    unsigned char wire[6];
    FVM_GraphicsShaderOutputs2 vertices[FVM_DRAW_TRIANGLE_VERTICES];
    unsigned int i;
    FVM_Result result = paid ? FVM_OK :
        fvm_draw_charge_shader(target, target->vertex_steps * FVM_DRAW_TRIANGLE_VERTICES, 0, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_graphics_buffer_read_elements(target->device, indices,
        first, FVM_DRAW_TRIANGLE_VERTICES, wire, sizeof(wire));
    if (result != FVM_OK)
    {
        return result;
    }
    for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
    {
        size_t index = (size_t)wire[i * 2U] | ((size_t)wire[i * 2U + 1U] << 8);
        vertices[i].struct_size = sizeof(vertices[i]);
        result = fvm_graphics_program_run_bound_vertex2(target->device, index, vertices + i);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return fvm_draw_clipped(target, vertices);
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_validate_indices(FVM_GraphicsDevice *device, FVM_GraphicsHandle indices,
    size_t first, size_t count)
{
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, indices);
    if (!entry || !entry->native || entry->kind != FVM_GRAPHICS_BUFFER_INDEX_U16 ||
        first > entry->elements || count > (entry->elements - first) / FVM_DRAW_TRIANGLE_VERTICES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_prepare(FvmDrawTarget *target, FVM_GraphicsDevice *device, size_t count,
    unsigned long forbidden_texture, FVM_GraphicsDrawWork work, void *work_state)
{
    return fvm_draw_prepare_targets(target, device, count, &forbidden_texture,
        forbidden_texture ? 1U : 0U, 1U, work, work_state);
}


/* EN: Match the complete fragment shader once per draw. Other varying
 * registers must be unwritten so skipping them cannot hide an overflow.
 * RU: Проверить всю программу фрагмента один раз на вызов. Другие varying
 * должны оставаться нулевыми, чтобы их пропуск не скрыл переполнение. */
static int direct_color_program(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    const DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program = entry ? (const GraphicsProgram *)entry->local : NULL;
    const AgalInstruction *op;
    unsigned int i;
    if (!program || !program->ready || program->fragment.count != 1U)
    {
        return 0;
    }
    op = program->fragment.code;
    if (op->opcode != AGAL_MOV || op->type != AGAL_OUTPUT || op->reg || op->mask != AGAL_ALL ||
        op->a.type != AGAL_VARYING || op->a.reg || op->a.indirect || op->a.swizzle != FVM_DRAW_XYZW)
    {
        return 0;
    }
    for (i = 1; i < FVM_GRAPHICS_AGAL2_VARYINGS; ++i)
    {
        if (program->vertex.may_write[i])
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_prepare_targets(FvmDrawTarget *target, FVM_GraphicsDevice *device, size_t count,
    const unsigned long *tokens, unsigned int token_count, unsigned int color_mask,
    FVM_GraphicsDrawWork work, void *work_state)
{
    FVM_GraphicsHandle program;
    FVM_Result result;
    if (count > FVM_GRAPHICS_DRAW_MAX_TRIANGLES || !device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    result = fvm_graphics_program_get_bound(device, &program);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_graphics_program_preflight_textures(device, program, tokens, token_count,
        &target->texture_reads_per_fragment, &target->helper_steps, &target->derivative_quad);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_graphics_program_draw_steps(device, program, &target->vertex_steps, &target->fragment_steps, &target->shader_depth, color_mask);
    if (result != FVM_OK)
    {
        return result;
    }
    memset(target->extra_pixels, 0, sizeof(target->extra_pixels));
    target->direct_color = color_mask == 1U && !target->shader_depth && !target->helper_steps &&
        !target->derivative_quad && direct_color_program(device, program);
    target->measure = 0;
    target->mrt = NULL;
    target->half_color_mask = 0U;
    target->color_mask = color_mask;
    target->shader_steps_left = FVM_GRAPHICS_DRAW_MAX_AGAL2_STEPS;
    target->device = device;
    target->sample_count = FVM_GRAPHICS_REFERENCE_SAMPLE_1;
    target->work = work;
    target->work_state = work_state;
    target->samples_left = FVM_GRAPHICS_DRAW_MAX_SAMPLES;
    target->texture_reads_left = FVM_GRAPHICS_DRAW_MAX_TEXEL_READS;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_charge_copies(FvmDrawTarget *target, size_t color_bytes, size_t depth_bytes)
{
    const size_t copy_units = (color_bytes / 4096U + (color_bytes % 4096U != 0U) +
        depth_bytes / 4096U + (depth_bytes % 4096U != 0U)) * 2U;
    return target->work ? target->work(target->work_state, copy_units) : FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_charge_shader(FvmDrawTarget *target, unsigned int primary,
    unsigned int helpers, unsigned int reads)
{
    const unsigned long steps = primary ? (unsigned long)primary + helpers : 0UL;
    const size_t units = (size_t)primary + helpers + reads;
    if (steps > target->shader_steps_left || reads > target->texture_reads_left)
    {
        return FVM_UNSUPPORTED;
    }
    if (units && target->work)
    {
        const FVM_Result result = target->work(target->work_state, units);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    target->shader_steps_left -= steps;
    target->texture_reads_left -= reads;
    return FVM_OK;
}


/* EN: Visit count triangles at first, including all index/slot checks.
 * paid preserves prior vertex charges. Measurement follows identical clipping and skips fragment execution.
 * RU: Обойти count треугольников от first со всеми проверками индексов и
 * слотов. При paid вершины уже учтены. При измерении отсечение сохраняется, фрагменты не исполняются. */
static FVM_Result visit_triangles(FvmDrawTarget *target, FVM_GraphicsHandle indices,
    size_t first, size_t count, int paid)
{
    size_t i;
    FVM_Result result = FVM_OK;
    for (i = 0; result == FVM_OK && i < count; ++i)
    {
        result = !paid && target->work ? target->work(target->work_state, 1U) : FVM_OK;
        if (result == FVM_OK)
        {
            result = triangle(target, indices, first + i * FVM_DRAW_TRIANGLE_VERTICES, paid);
        }
    }
    return result;
}


/* EN: Bound both paths before driver submission. Charge a conservative
 * fragment per bounding-box sample on GLES. If the bound alone exceeds
 * the caps, use exact reference coverage instead. No work is charged twice.
 * RU: Проверить оба пути до отправки драйверу. Для GLES учесть фрагмент на
 * каждую пробу ограничивающего прямоугольника. При превышении оценки считать
 * точное покрытие на CPU. Повторно бюджет не расходуется. */
static FVM_Result accelerated(FvmDrawTarget *target, FVM_GraphicsHandle indices,
    size_t first, size_t count, int *completed)
{
    FvmDrawTarget check = *target;
    unsigned long samples;
    unsigned long per_fragment;
    size_t units;
    FVM_Result result;
    check.measure = 1;
    result = visit_triangles(&check, indices, first, count, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    samples = target->samples_left - check.samples_left;
    per_fragment = (unsigned long)check.fragment_steps + check.helper_steps;
    target->shader_steps_left = check.shader_steps_left;
    if ((check.texture_reads_per_fragment &&
            samples > check.texture_reads_left / check.texture_reads_per_fragment) ||
        (per_fragment && samples > check.shader_steps_left / per_fragment) ||
        !fvm_graphics_accelerator_draw(target, indices, first, count))
    {
        /* EN: CPU retry keeps row and fragment cancellation polls. Only vertex
         * work was already charged when checking indices and clipped bounds.
         * RU: При повторе на CPU сохраняются проверки отмены по строкам и
         * фрагментам. Учтена лишь работа проверки вершин и границ. */
        *completed = 0;
        return FVM_OK;
    }
    /* EN: The driver wrote private scratch only. Refusal here discards it
     * before any upload, present or successful draw counter increment.
     * RU: Драйвер записал закрытые копии. Отказ отбрасывает их до загрузки,
     * показа и увеличения счётчика успешных вызовов. */
    *completed = 1;
    units = samples * (1UL + per_fragment + check.texture_reads_per_fragment);
    if (target->work && units)
    {
        return target->work(target->work_state, units);
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_draw_private.h. */
FVM_Result fvm_draw_triangles_scratch(FvmDrawTarget *target, FVM_GraphicsHandle indices,
    size_t first, size_t count)
{
    FVM_GraphicsDevice *device = target->device;
    int completed = 0;
    int paid = 0;
    FVM_Result result = FVM_OK;
    if (device->accelerator && target->sample_count == FVM_GRAPHICS_REFERENCE_SAMPLE_1)
    {
        result = accelerated(target, indices, first, count, &completed);
        paid = 1;
    }
    if (result == FVM_OK && !completed)
    {
        result = visit_triangles(target, indices, first, count, paid);
    }
    if (result == FVM_OK)
    {
        unsigned long *counter = completed ? &device->renderer.gles_draws : &device->renderer.cpu_draws;
        if (*counter != ULONG_MAX)
        {
            ++*counter;
        }
    }
    return result;
}


#include "graphics_preview_draw.inc"


/* EN: Draw count triangles from indices starting at first_index, or a checked
 * private packed span. Both paths use the same device scratch and work callback.
 * RU: Вывести count треугольников по indices с first_index либо из проверенного
 * packed. Оба пути используют общие буферы устройства и учёт work с work_state. */
static FVM_Result draw_surface(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    FVM_GraphicsDrawWork work, void *work_state, const unsigned char *packed)
{
    FvmDrawTarget target;
    size_t bytes;
    size_t resolved_bytes;
    size_t depth_bytes;
    unsigned char *resolved = NULL;
    int use_depth;
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    if (device->target.texture.token)
    {
        const FvmTextureTarget *selected = &device->target;
        if (selected->aux_mask)
        {
            return fvm_draw_scoped_mrt(device, indices, first_index, count, work, work_state);
        }
        if (selected->colors)
        {
            return fvm_draw_multisample_texture(device, indices, first_index, count, work, work_state);
        }
        if (selected->depth)
        {
            return fvm_graphics_device_draw_triangles_to_texture_depth(device,
                selected->texture, selected->face, 0, indices, first_index, count,
                &selected->pipeline, &selected->stencil, selected->depth,
                selected->depth_bytes, work, work_state);
        }
        return fvm_graphics_device_draw_triangles_to_texture(device,
            selected->texture, selected->face, 0, indices, first_index, count,
            &selected->pipeline, work, work_state);
    }
    result = packed ? FVM_OK : fvm_draw_validate_indices(device, indices, first_index, count);
    if (result != FVM_OK || !count)
    {
        return result;
    }
    if (!device->draw.read_back || !device->draw.replace_back)
    {
        return FVM_UNSUPPORTED;
    }
    result = fvm_draw_prepare(&target, device, count, 0, work, work_state);
    if (result != FVM_OK)
    {
        return result;
    }
    target.width = device->info.width;
    target.height = device->info.height;
    target.sample_count = device->reference_sample_count;
    if (device->pipeline_valid)
    {
        target.state = device->pipeline_state;
    }
    else
    {
        result = fvm_graphics_pipeline_init(&target.state, device->info.width, device->info.height);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    target.stencil = device->stencil_state;
    use_depth = target.state.depth_test || target.state.depth_write ||
        fvm_draw_stencil_active(&target.stencil.front) || fvm_draw_stencil_active(&target.stencil.back);
    depth_bytes = use_depth ? (size_t)device->depth_bytes : 0U;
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
    resolved_bytes = (size_t)(device->surface_bytes / 2UL);
    bytes = device->reference_colors ? (size_t)device->sample_color_bytes : resolved_bytes;
    result = fvm_draw_charge_copies(&target, bytes + (device->reference_colors ? resolved_bytes : 0U), depth_bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    target.pixels = (unsigned char *)malloc(bytes);
    if (!target.pixels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (device->reference_colors)
    {
        resolved = (unsigned char *)malloc(resolved_bytes);
        if (!resolved)
        {
            free(target.pixels);
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (depth_bytes)
    {
        target.depth = (unsigned char *)malloc(depth_bytes);
        if (!target.depth)
        {
            free(resolved);
            free(target.pixels);
            return FVM_OUT_OF_MEMORY;
        }
        memcpy(target.depth, device->reference_depth, depth_bytes);
    }
    if (resolved)
    {
        memcpy(target.pixels, device->reference_colors, bytes);
    }
    else
    {
        result = device->draw.read_back(device->state, target.pixels, bytes);
    }
    if (result == FVM_OK)
    {
        result = packed ? preview_triangles(&target, packed, count) :
            fvm_draw_triangles_scratch(&target, indices, first_index, count);
    }
    if (result == FVM_OK && resolved)
    {
        /* EN: Charge every resolve sample before publication; retained samples
         * survive cancellation just as they survive invalid geometry.
         * RU: Учесть каждую пробу resolve до публикации; постоянные пробы
         * сохраняются и при остановке, и при неверной геометрии. */
        result = work ? work(work_state, bytes / FVM_REFERENCE_RGBA_BYTES) : FVM_OK;
        if (result == FVM_OK)
        {
            fvm_graphics_multisample_resolve(target.pixels, resolved,
                resolved_bytes / FVM_REFERENCE_RGBA_BYTES, target.sample_count);
        }
    }
    if (result == FVM_OK)
    {
        result = device->draw.replace_back(device->state, resolved ? resolved : target.pixels, resolved_bytes);
        /* EN: Publish resolved color first; the retained copies cannot fail.
         * RU: Сначала общий разрешённый цвет; постоянные копии безошибочны. */
        if (result == FVM_OK)
        {
            if (resolved)
            {
                memcpy(device->reference_colors, target.pixels, bytes);
            }
            if (depth_bytes)
            {
                memcpy(device->reference_depth, target.depth, depth_bytes);
            }
        }
    }
    free(resolved);
    free(target.depth);
    free(target.pixels);
    return result;
}


/* EN/RU: Contract/Договор — graphics_draw.h. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles_counted(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    FVM_GraphicsDrawWork work, void *work_state)
{
    return draw_surface(device, indices, first_index, count, work, work_state, NULL);
}


/* EN/RU: Contract/Договор — graphics_preview_draw.h. */
FVM_Result fvm_draw_preview_packed(FVM_GraphicsDevice *device, const unsigned char *packed,
    size_t bytes, size_t count, FVM_GraphicsDrawWork work, void *state)
{
    FVM_GraphicsHandle unused = {0};
    const size_t stride = FVM_PREVIEW_PACKED_BYTES * FVM_DRAW_TRIANGLE_VERTICES;
    if (!device || !packed || !count || bytes % stride || bytes / stride != count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->accelerator || device->target.texture.token || sizeof(float) != FVM_PREVIEW_LANE_BYTES ||
        FLT_RADIX != 2 || FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128 || !preview_program(device))
    {
        return FVM_UNSUPPORTED;
    }
    return draw_surface(device, unused, 0, count, work, state, packed);
}


/* EN/RU: Unmetered host entry / Вход хоста без внешнего учёта. */
FVM_API FVM_Result fvm_graphics_device_draw_triangles(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count)
{
    return fvm_graphics_device_draw_triangles_counted(device, indices, first_index, count, NULL, NULL);
}
