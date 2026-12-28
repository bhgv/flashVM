/* Copyright (c) 2026 bhgv
 * EN: Validate portable pipeline state and publish only accepted snapshots.
 * RU: Проверить переносимое состояние pipeline и публиковать только принятые снимки.
 */
#include "graphics_device_internal.h"
#include "graphics_target_private.h"
#include <string.h>


/* EN: Check a positive rectangle using subtraction to avoid unsigned overflow.
 * RU: Проверить положительный прямоугольник вычитанием без переполнения. */
static int inside(const FVM_GraphicsRect *rect, unsigned int width, unsigned int height)
{
    return rect->width && rect->height && rect->x < width && rect->y < height &&
        rect->width <= width - rect->x && rect->height <= height - rect->y;
}


/* EN: Admit exact boolean values across the C ABI.
 * RU: Допускать точные булевы значения через C ABI. */
static int valid_flag(int value)
{
    return value == 0 || value == 1;
}


/* EN: Validate all closed selectors before entering the provider.
 * RU: Проверить все закрытые селекторы до вызова провайдера. */
static int valid_state(const FVM_GraphicsDevice *device, const FVM_GraphicsPipelineState *state)
{
    unsigned int width;
    unsigned int height;
    fvm_graphics_target_size(device, &width, &height);
    return state && state->struct_size == sizeof(*state) &&
        inside(&state->viewport, width, height) &&
        valid_flag(state->scissor_enabled) &&
        (!state->scissor_enabled || inside(&state->scissor, width, height) ||
            (!state->scissor.x && !state->scissor.y && !state->scissor.width && !state->scissor.height)) &&
        (unsigned int)state->cull <= FVM_GRAPHICS_CULL_FRONT_AND_BACK &&
        (unsigned int)state->blend <= FVM_GRAPHICS_BLEND_FACTORS_LAST &&
        valid_flag(state->depth_test) && valid_flag(state->depth_write) &&
        (unsigned int)state->compare <= FVM_GRAPHICS_COMPARE_ALWAYS &&
        !(state->color_mask & ~FVM_GRAPHICS_WRITE_ALL);
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_pipeline_init(FVM_GraphicsPipelineState *out,
    unsigned int width, unsigned int height)
{
    FVM_GraphicsPipelineState state;
    if (!out || !width || !height || width > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        height > FVM_GRAPHICS_DEVICE_MAX_DIM)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(&state, 0, sizeof(state));
    state.struct_size = sizeof(state);
    state.viewport.width = width;
    state.viewport.height = height;
    state.scissor = state.viewport;
    state.cull = FVM_GRAPHICS_CULL_NONE;
    state.blend = FVM_GRAPHICS_BLEND_REPLACE;
    state.compare = FVM_GRAPHICS_COMPARE_ALWAYS;
    state.color_mask = FVM_GRAPHICS_WRITE_ALL;
    *out = state;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_set_pipeline(FVM_GraphicsDevice *device,
    const FVM_GraphicsPipelineState *state)
{
    FVM_Result result;
    FVM_GraphicsPipelineState next;
    FVM_GraphicsPipelineState provider_state;
    size_t depth_bytes;
    if (!device || !state || state->struct_size != sizeof(*state))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!device->pipeline.configure_state)
    {
        return FVM_UNSUPPORTED;
    }
    result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!valid_state(device, state))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: A reference renderer owns its attachment in the common device.
     * Other provider ABIs retain their existing depth admission.
     * RU: Эталон хранит depth в общем устройстве; прочие ABI сохраняют допуск. */
    if (device->draw.read_back && (state->depth_test || state->depth_write) &&
        !fvm_graphics_target_depth(device, &depth_bytes))
    {
        return FVM_UNSUPPORTED;
    }
    if (state->blend >= FVM_GRAPHICS_BLEND_FACTORS_BASE && !device->draw.read_back)
    {
        return FVM_UNSUPPORTED;
    }
    next = *state;
    if (!next.scissor_enabled)
    {
        next.scissor = next.viewport;
    }
    if (device->target.texture.token)
    {
        /* EN: Keep the provider's backbuffer state unchanged in this scope.
         * RU: Сохранять состояние backbuffer провайдера в этой области. */
        device->target.pipeline = next;
        return FVM_OK;
    }
    provider_state = next;
    /* EN: Factor arithmetic belongs to the common reference draw. Legacy
     * callbacks receive only their original blend selectors.
     * RU: Множители применяет общий reference draw; callback видит старый enum. */
    if (provider_state.blend >= FVM_GRAPHICS_BLEND_FACTORS_BASE)
    {
        provider_state.blend = FVM_GRAPHICS_BLEND_REPLACE;
    }
    result = device->pipeline.configure_state(device->state, &provider_state);
    if (result == FVM_OK)
    {
        device->pipeline_state = next;
        device->pipeline_valid = 1;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_get_pipeline(const FVM_GraphicsDevice *device,
    FVM_GraphicsPipelineState *out)
{
    if (!device || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!device->pipeline.configure_state)
    {
        return FVM_UNSUPPORTED;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (device->target.texture.token)
    {
        *out = device->target.pipeline;
        return FVM_OK;
    }
    if (!device->pipeline_valid)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->pipeline_state;
    return FVM_OK;
}
