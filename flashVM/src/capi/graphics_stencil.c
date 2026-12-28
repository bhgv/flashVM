/* Copyright (c) 2026 bhgv
 * EN: Shared 8-bit stencil state and operations for reference indexed draw.
 * RU: Общие состояния и операции 8-битного stencil эталонного draw.
 */
#include "graphics_device_internal.h"
#include "graphics_depth_private.h"
#include <string.h>


void fvm_graphics_stencil_reset(FvmStencilState *state)
{
    memset(state, 0, sizeof(*state));
    state->read_mask = 255U;
    state->write_mask = 255U;
    state->front.compare = FVM_GRAPHICS_COMPARE_ALWAYS;
    state->back.compare = FVM_GRAPHICS_COMPARE_ALWAYS;
}


static FVM_Result ready(FVM_GraphicsDevice *device)
{
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    return device->reference_depth ? FVM_OK : FVM_UNSUPPORTED;
}


static int valid_action(FVM_GraphicsStencilAction action)
{
    return action >= FVM_GRAPHICS_STENCIL_KEEP && action <= FVM_GRAPHICS_STENCIL_DECREMENT_WRAP;
}


/* EN/RU: Contract/Договор — graphics_stencil.h. */
FVM_API FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail)
{
    FvmStencilFace state;
    FVM_Result result = ready(device);
    if (result != FVM_OK)
    {
        return result;
    }
    if (faces < FVM_GRAPHICS_CULL_FRONT || faces > FVM_GRAPHICS_CULL_FRONT_AND_BACK ||
        compare < FVM_GRAPHICS_COMPARE_NEVER || compare > FVM_GRAPHICS_COMPARE_ALWAYS ||
        !valid_action(pass) || !valid_action(depth_fail) || !valid_action(stencil_fail))
    {
        return FVM_INVALID_ARGUMENT;
    }
    state.compare = compare;
    state.pass = pass;
    state.depth_fail = depth_fail;
    state.stencil_fail = stencil_fail;
    if (faces == FVM_GRAPHICS_CULL_FRONT || faces == FVM_GRAPHICS_CULL_FRONT_AND_BACK)
    {
        device->stencil.front = state;
    }
    if (faces == FVM_GRAPHICS_CULL_BACK || faces == FVM_GRAPHICS_CULL_FRONT_AND_BACK)
    {
        device->stencil.back = state;
    }
    device->stencil.enabled = 1;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_stencil.h. */
FVM_API FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask)
{
    FVM_Result result = ready(device);
    if (result != FVM_OK)
    {
        return result;
    }
    if (reference > 255U || read_mask > 255U || write_mask > 255U)
    {
        return FVM_INVALID_ARGUMENT;
    }
    device->stencil.reference = reference;
    device->stencil.read_mask = read_mask;
    device->stencil.write_mask = write_mask;
    return FVM_OK;
}


int fvm_graphics_stencil_pass(const FvmStencilState *state, const FvmStencilFace *face,
    unsigned int stored)
{
    return fvm_draw_depth_compare(face->compare, state->reference & state->read_mask,
        stored & state->read_mask);
}


unsigned char fvm_graphics_stencil_apply(const FvmStencilState *state,
    FVM_GraphicsStencilAction action, unsigned char stored)
{
    unsigned int value = stored;
    switch (action)
    {
        case FVM_GRAPHICS_STENCIL_KEEP: break;
        case FVM_GRAPHICS_STENCIL_ZERO: value = 0; break;
        case FVM_GRAPHICS_STENCIL_SET: value = state->reference; break;
        case FVM_GRAPHICS_STENCIL_INVERT: value ^= 255U; break;
        case FVM_GRAPHICS_STENCIL_INCREMENT_SATURATE: if (value < 255U) ++value; break;
        case FVM_GRAPHICS_STENCIL_DECREMENT_SATURATE: if (value > 0U) --value; break;
        case FVM_GRAPHICS_STENCIL_INCREMENT_WRAP: value = (value + 1U) & 255U; break;
        case FVM_GRAPHICS_STENCIL_DECREMENT_WRAP: value = (value + 255U) & 255U; break;
    }
    return (unsigned char)((value & state->write_mask) | (stored & ~state->write_mask));
}
