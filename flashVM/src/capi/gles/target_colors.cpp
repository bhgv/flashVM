/* Copyright (c) 2026 bhgv
 * EN: Attach and read RGBA8 and proven half surfaces without compacting sparse AGAL2 outputs.
 * Every plane stays private until all color and D24S8 transfers succeed.
 * RU: Подключение и чтение RGBA8 и проверенных half-целей без перенумерации разреженных выходов AGAL2.
 * Плоскости закрыты до успешного переноса всех цветов и D24S8.
 */
#include "target_colors.hpp"
#include "target_half.hpp"
#include "flashvm/graphics_render_mrt_ex.h"
extern "C"
{
#include "../graphics_multisample_private.h"
}
#include <cstdlib>
#include <cstring>

namespace
{


/* EN: Borrow the scratch plane for output slot, including sparse holes.
 * RU: Заимствовать рабочую плоскость выхода slot, включая пустые позиции. */
unsigned char *plane(const FvmDrawTarget *target, unsigned int slot)
{
    return slot ? target->extra_pixels[slot - 1U] : target->pixels;
}

}


/* EN/RU: Contract in target_colors.hpp / Контракт в target_colors.hpp. */
bool fvm_gles_colors_supported(const FvmGl *gl, const FvmDrawTarget *target)
{
    const unsigned int mask = target->color_mask;
    if (!(mask & 1U) || mask >> FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS ||
        (target->half_color_mask & ~mask))
    {
        return false;
    }
    unsigned int slots = 0;
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        const bool active = (mask & (1U << slot)) != 0;
        if (active != (plane(target, slot) != NULL))
        {
            return false;
        }
        if (active)
        {
            slots = slot + 1U;
        }
    }
    GLint draws = 0, attachments = 0;
    gl->glGetIntegerv(GL_MAX_DRAW_BUFFERS, &draws);
    gl->glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &attachments);
    return gl->glGetError() == GL_NO_ERROR &&
        static_cast<GLint>(slots) <= draws && static_cast<GLint>(slots) <= attachments;
}


/* EN/RU: Contract in target_colors.hpp / Контракт в target_colors.hpp. */
bool fvm_gles_attach_image(const FvmGl *gl, const FvmDrawTarget *target, GLuint &name,
    GLenum attachment, GLint storage, GLenum format, GLenum type, const void *pixels)
{
    gl->glGenTextures(1, &name);
    if (!name)
    {
        return false;
    }
    gl->glBindTexture(GL_TEXTURE_2D, name);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, storage, target->width, target->height, 0, format, type, pixels);
    if (attachment != GL_NONE)
    {
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, name, 0);
        gl->glBindTexture(GL_TEXTURE_2D, 0);
    }
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN/RU: Contract in target_colors.hpp / Контракт в target_colors.hpp. */
bool fvm_gles_attach_colors(const FvmGl *gl, FvmDrawTarget *target, FvmGlesTarget *out)
{
    GLenum buffers[FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS];
    GLsizei slots = 0;
    const size_t count = static_cast<size_t>(target->width) * target->height;
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        buffers[slot] = GL_NONE;
        unsigned char *pixels = plane(target, slot);
        if (!pixels)
        {
            continue;
        }
        const bool half = (target->half_color_mask & (1U << slot)) != 0;
        const size_t bytes = count * (half ? FVM_GLES_FLOAT_COLOR_BYTES : FVM_REFERENCE_RGBA_BYTES);
        out->rgba[slot] = static_cast<unsigned char *>(std::malloc(bytes));
        if (!out->rgba[slot] || (half && !fvm_gles_half_expand(target, slot, pixels,
                reinterpret_cast<float *>(out->rgba[slot]))) ||
            !fvm_gles_attach_image(gl, target, out->color[slot], GL_COLOR_ATTACHMENT0 + slot,
                half ? GL_RGBA32F : GL_RGBA8, GL_RGBA, half ? GL_FLOAT : GL_UNSIGNED_BYTE,
                half ? out->rgba[slot] : pixels))
        {
            return false;
        }
        buffers[slot] = GL_COLOR_ATTACHMENT0 + slot;
        slots = static_cast<GLsizei>(slot + 1U);
    }
    gl->glDrawBuffers(slots, buffers);
    gl->glReadBuffer(GL_COLOR_ATTACHMENT0);
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN/RU: Contract in target_colors.hpp / Контракт в target_colors.hpp. */
bool fvm_gles_read_colors(const FvmGl *gl, const FvmDrawTarget *target, FvmGlesTarget *state)
{
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        if (!state->rgba[slot])
        {
            continue;
        }
        const bool half = (target->half_color_mask & (1U << slot)) != 0;
        gl->glReadBuffer(GL_COLOR_ATTACHMENT0 + slot);
        gl->glReadPixels(0, 0, target->width, target->height, GL_RGBA,
            half ? GL_FLOAT : GL_UNSIGNED_BYTE, state->rgba[slot]);
        if (gl->glGetError() != GL_NO_ERROR ||
            (half && !fvm_gles_half_compact(target, slot, plane(target, slot),
                state->half_expected[slot], state->rgba[slot])))
        {
            return false;
        }
    }
    const GLenum first = GL_COLOR_ATTACHMENT0;
    gl->glDrawBuffers(1, &first);
    gl->glReadBuffer(first);
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN/RU: Contract in target_colors.hpp / Контракт в target_colors.hpp. */
void fvm_gles_commit_colors(FvmDrawTarget *target, const FvmGlesTarget *state)
{
    const size_t count = static_cast<size_t>(target->width) * target->height;
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        if (state->rgba[slot])
        {
            const bool half = (target->half_color_mask & (1U << slot)) != 0;
            const size_t bytes = count * (half ? FVM_GRAPHICS_RGBA16F_BYTES : FVM_REFERENCE_RGBA_BYTES);
            std::memcpy(plane(target, slot), state->rgba[slot], bytes);
        }
    }
}


/* EN/RU: Contract in target_colors.hpp / Контракт в target_colors.hpp. */
void fvm_gles_release_colors(const FvmGl *gl, FvmGlesTarget *state)
{
    gl->glDeleteTextures(FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS, state->color);
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        std::free(state->rgba[slot]);
    }
}
