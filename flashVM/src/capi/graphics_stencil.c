/* Copyright (c) 2026 bhgv
 * EN: Common D24S8 face state and eight-bit stencil arithmetic.
 * RU: Общее состояние граней D24S8 и восьмибитная арифметика stencil.
 */
#include "graphics_device_internal.h"
#include "graphics_depth_private.h"
#include "graphics_target_private.h"
#include "graphics_stencil_private.h"
#include <string.h>


/* EN/RU: Contract/Договор — graphics_stencil_private.h. */
void fvm_draw_stencil_reset(FVM_GraphicsStencilState *state)
{
    memset(state, 0, sizeof(*state));
    state->struct_size = sizeof(*state);
    state->read_mask = FVM_GRAPHICS_STENCIL_MASK;
    state->write_mask = FVM_GRAPHICS_STENCIL_MASK;
    state->front.compare = FVM_GRAPHICS_COMPARE_ALWAYS;
    state->back.compare = FVM_GRAPHICS_COMPARE_ALWAYS;
}


/* EN/RU: Contract/Договор — graphics_stencil_private.h. */
int fvm_draw_stencil_active(const FVM_GraphicsStencilFaceState *face)
{
    return face->compare != FVM_GRAPHICS_COMPARE_ALWAYS ||
        face->both_pass != FVM_GRAPHICS_STENCIL_KEEP ||
        face->depth_fail != FVM_GRAPHICS_STENCIL_KEEP ||
        face->stencil_fail != FVM_GRAPHICS_STENCIL_KEEP;
}


/* EN/RU: Contract/Договор — graphics_stencil_private.h. */
int fvm_draw_stencil_compare(const FVM_GraphicsStencilState *state,
    FVM_GraphicsCompare compare, unsigned char stored)
{
    return fvm_draw_depth_compare(compare, state->reference & state->read_mask,
        (unsigned int)stored & state->read_mask);
}


/* EN/RU: Contract/Договор — graphics_stencil_private.h. */
void fvm_draw_stencil_update(const FVM_GraphicsStencilState *state,
    FVM_GraphicsStencilAction action, unsigned char *stored)
{
    unsigned int next = *stored;
    switch (action)
    {
        case FVM_GRAPHICS_STENCIL_ZERO:
            next = 0;
            break;
        case FVM_GRAPHICS_STENCIL_SET:
            next = state->reference;
            break;
        case FVM_GRAPHICS_STENCIL_INVERT:
            next ^= FVM_GRAPHICS_STENCIL_MASK;
            break;
        case FVM_GRAPHICS_STENCIL_INCREMENT_SATURATE:
            if (next != FVM_GRAPHICS_STENCIL_MASK)
            {
                ++next;
            }
            break;
        case FVM_GRAPHICS_STENCIL_DECREMENT_SATURATE:
            if (next)
            {
                --next;
            }
            break;
        case FVM_GRAPHICS_STENCIL_INCREMENT_WRAP:
            next = (next + 1U) & FVM_GRAPHICS_STENCIL_MASK;
            break;
        case FVM_GRAPHICS_STENCIL_DECREMENT_WRAP:
            next = (next - 1U) & FVM_GRAPHICS_STENCIL_MASK;
            break;
        default:
            return;
    }
    *stored = (unsigned char)((*stored & ~state->write_mask) | (next & state->write_mask));
}


/* EN: Reject lost/unconfigured devices and devices without common D24S8.
 * RU: Отклонить потерянные/ненастроенные устройства и устройства без D24S8. */
static FVM_Result ready(const FVM_GraphicsDevice *device)
{
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    return fvm_graphics_device_has_reference_depth(device) ? FVM_OK : FVM_UNSUPPORTED;
}


/* EN/RU: Contract/Договор — graphics_stencil.h. */
FVM_API FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction both_pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail)
{
    FVM_GraphicsStencilFaceState face;
    FVM_Result result;
    if ((unsigned int)faces > FVM_GRAPHICS_CULL_FRONT_AND_BACK ||
        (unsigned int)compare > FVM_GRAPHICS_COMPARE_ALWAYS ||
        (unsigned int)both_pass > FVM_GRAPHICS_STENCIL_DECREMENT_WRAP ||
        (unsigned int)depth_fail > FVM_GRAPHICS_STENCIL_DECREMENT_WRAP ||
        (unsigned int)stencil_fail > FVM_GRAPHICS_STENCIL_DECREMENT_WRAP)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = ready(device);
    if (result != FVM_OK)
    {
        return result;
    }
    face.compare = compare;
    face.both_pass = both_pass;
    face.depth_fail = depth_fail;
    face.stencil_fail = stencil_fail;
    if (faces == FVM_GRAPHICS_CULL_FRONT || faces == FVM_GRAPHICS_CULL_FRONT_AND_BACK)
    {
        fvm_graphics_target_stencil(device)->front = face;
    }
    if (faces == FVM_GRAPHICS_CULL_BACK || faces == FVM_GRAPHICS_CULL_FRONT_AND_BACK)
    {
        fvm_graphics_target_stencil(device)->back = face;
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_stencil.h. */
FVM_API FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask)
{
    FVM_Result result = ready(device);
    if (result == FVM_OK)
    {
        fvm_graphics_target_stencil(device)->reference = reference & FVM_GRAPHICS_STENCIL_MASK;
        fvm_graphics_target_stencil(device)->read_mask = read_mask & FVM_GRAPHICS_STENCIL_MASK;
        fvm_graphics_target_stencil(device)->write_mask = write_mask & FVM_GRAPHICS_STENCIL_MASK;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_stencil.h. */
FVM_API FVM_Result fvm_graphics_device_get_stencil(const FVM_GraphicsDevice *device,
    FVM_GraphicsStencilState *out)
{
    FVM_Result result;
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = ready(device);
    if (result == FVM_OK)
    {
        *out = device->target.texture.token ? device->target.stencil : device->stencil_state;
    }
    return result;
}
