/* Copyright (c) 2026 bhgv
 * EN: Float attachments with common finite binary16 conversion. Admit only
 * statically proven constant replace outputs; other draws use reference CPU.
 * RU: Float-цели с общей упаковкой конечного binary16. Допустить лишь доказанные
 * константные выходы replace; остальные вызовы идут на эталонный CPU.
 */
#include "target_half.hpp"
#include "flashvm/graphics_render_mrt_ex.h"
extern "C"
{
#include "../graphics_program_private.h"
#include "../graphics_half_private.h"
}
#include <cfloat>
#include <cstring>

namespace
{


/* EN: Borrow the optional state override for slot, without remapping holes.
 * RU: Заимствовать необязательные параметры slot без перенумерации. */
const FVM_GraphicsMrtColor *override_color(const FvmDrawTarget *target, unsigned int slot)
{
    return target->mrt && (target->mrt->overrides & (1U << slot)) ? &target->mrt->color[slot] : NULL;
}


/* EN: Exact effective color mask of this slot. / RU: Точная маска выхода. */
unsigned int write_mask(const FvmDrawTarget *target, unsigned int slot)
{
    const FVM_GraphicsMrtColor *color = override_color(target, slot);
    return color ? color->color_mask : target->state.color_mask;
}


/* EN: Require advertised RGBA32F renderability, never infer from a function.
 * RU: Требовать объявленную поддержку RGBA32F, а не только наличие функции. */
bool float_attachment(const FvmGl *gl)
{
    GLint count = 0;
    gl->glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; ++i)
    {
        const GLubyte *bytes = gl->glGetStringi(GL_EXTENSIONS, i);
        if (bytes && !std::strcmp(reinterpret_cast<const char *>(bytes), "GL_EXT_color_buffer_float"))
        {
            return gl->glGetError() == GL_NO_ERROR;
        }
    }
    return false;
}


/* EN: Bound total float staging by the device byte limit before allocation.
 * Each accepted half output must replace without blending.
 * RU: Ограничить суммарный float-буфер лимитом устройства до выделения.
 * Каждый допущенный half-выход должен заменять без смешивания. */
bool replace_slots(const FvmDrawTarget *target)
{
    const size_t count = static_cast<size_t>(target->width) * target->height;
    size_t available = target->device->config.byte_limit;
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        if (!(target->half_color_mask & (1U << slot)))
        {
            continue;
        }
        const FVM_GraphicsMrtColor *color = override_color(target, slot);
        if ((color ? color->blend : target->state.blend) != FVM_GRAPHICS_BLEND_REPLACE ||
            count > available / FVM_GLES_FLOAT_COLOR_BYTES)
        {
            return false;
        }
        available -= count * FVM_GLES_FLOAT_COLOR_BYTES;
    }
    return true;
}

}


/* EN/RU: Contract in target_half.hpp / Контракт в target_half.hpp. */
bool fvm_gles_half_prepare(const FvmGl *gl, const FvmDrawTarget *target, FvmGlesTarget *out)
{
    if (!target->half_color_mask)
    {
        return true;
    }
    FVM_GraphicsHandle handle;
    if (!target->device || !replace_slots(target) || !float_attachment(gl) ||
        fvm_graphics_program_get_bound(target->device, &handle) != FVM_OK)
    {
        return false;
    }
    const DeviceBuffer *entry = fvm_graphics_program_entry(target->device, handle);
    if (!entry)
    {
        return false;
    }
    const GraphicsProgram *pair = static_cast<const GraphicsProgram *>(entry->local);
    const AgalPlan &plan = pair->fragment;
    if (!pair->ready || plan.flow || plan.derivatives)
    {
        return false;
    }
    unsigned int seen[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS] = {};
    for (unsigned int i = 0; i < plan.count; ++i)
    {
        const AgalInstruction &ins = plan.code[i];
        if (ins.type != AGAL_OUTPUT || !(target->half_color_mask & (1U << ins.reg)))
        {
            continue;
        }
        if (ins.opcode != AGAL_MOV || ins.a.type != AGAL_CONSTANT || ins.a.indirect ||
            ins.a.reg >= AGAL_PLAN_FRAGMENT_CONSTANTS(&plan))
        {
            return false;
        }
        for (unsigned int lane = 0; lane < 4U; ++lane)
        {
            if (!(ins.mask & (1U << lane)))
            {
                continue;
            }
            const float value = target->device->fragment_constants[ins.a.reg][(ins.a.swizzle >> (lane * 2U)) & 3U];
            if (!(value >= -FVM_HALF_MAX_FINITE && value <= FVM_HALF_MAX_FINITE) ||
                (value && value > -FLT_MIN && value < FLT_MIN))
            {
                return false;
            }
            out->half_expected[ins.reg][lane] = value;
        }
        seen[ins.reg] |= ins.mask;
    }
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        if ((target->half_color_mask & (1U << slot)) && seen[slot] != AGAL_ALL)
        {
            return false;
        }
    }
    return true;
}


/* EN/RU: Contract in target_half.hpp / Контракт в target_half.hpp. */
bool fvm_gles_half_expand(const FvmDrawTarget *target, unsigned int slot,
    const unsigned char *original, float *staging)
{
    const size_t count = static_cast<size_t>(target->width) * target->height;
    const unsigned int mask = write_mask(target, slot);
    for (size_t pixel = 0; pixel < count; ++pixel)
    {
        const unsigned char *texel = original + pixel * FVM_GRAPHICS_RGBA16F_BYTES;
        double values[4];
        if (fvm_graphics_half_texel(texel, values) != FVM_OK)
        {
            return false;
        }
        for (unsigned int lane = 0; lane < 4U; ++lane)
        {
            if ((mask & (1U << lane)) && !values[lane] &&
                (texel[lane * FVM_HALF_COMPONENT_BYTES + 1U] & (FVM_HALF_SIGN_MASK >> 8U)))
            {
                return false;
            }
            staging[pixel * 4U + lane] = static_cast<float>(values[lane]);
        }
    }
    return true;
}


/* EN/RU: Contract in target_half.hpp / Контракт в target_half.hpp. */
bool fvm_gles_half_compact(const FvmDrawTarget *target, unsigned int slot,
    const unsigned char *original, const float *expected, unsigned char *staging)
{
    const size_t count = static_cast<size_t>(target->width) * target->height;
    const unsigned int mask = write_mask(target, slot);
    for (size_t pixel = 0; pixel < count; ++pixel)
    {
        const unsigned char *texel = original + pixel * FVM_GRAPHICS_RGBA16F_BYTES;
        float readback[4];
        double old[4], values[4];
        std::memcpy(readback, staging + pixel * FVM_GLES_FLOAT_COLOR_BYTES, sizeof(readback));
        if (fvm_graphics_half_texel(texel, old) != FVM_OK)
        {
            return false;
        }
        bool unchanged = true, replaced = true;
        for (unsigned int lane = 0; lane < 4U; ++lane)
        {
            values[lane] = readback[lane];
            if (mask & (1U << lane))
            {
                unchanged = unchanged && values[lane] == old[lane];
                replaced = replaced && values[lane] == expected[lane];
            }
        }
        if (!unchanged && !replaced)
        {
            return false;
        }
        unsigned char *packed = staging + pixel * FVM_GRAPHICS_RGBA16F_BYTES;
        std::memcpy(packed, texel, FVM_GRAPHICS_RGBA16F_BYTES);
        if (replaced && fvm_graphics_half_write(packed, values, mask) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}
