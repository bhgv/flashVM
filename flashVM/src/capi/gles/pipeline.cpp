/* Copyright (c) 2026 bhgv
 * EN: Common fixed-function state for RGBA8 attachments with optional D24S8.
 * RU: Общие фиксированные операции для RGBA8 и необязательной D24S8.
 */
#include "pipeline.hpp"
#include "flashvm/graphics_render_mrt_ex.h"

namespace
{


/* EN: Map the already validated reference or depth comparison to GLES.
 * RU: Преобразовать проверенный режим сравнения трафарета или глубины в GLES. */
GLenum comparison(FVM_GraphicsCompare mode)
{
    static const GLenum modes[] = { /* Same order as FVM_GraphicsCompare / Порядок FVM_GraphicsCompare. */
        GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL, GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS
    };
    return modes[mode];
}


/* EN: Test whether any outcome on this face requests a stored stencil change.
 * RU: Проверить, меняет ли какой-либо исход проверки грани байт трафарета. */
bool writes_stencil(const FVM_GraphicsStencilFaceState &face)
{
    return face.both_pass != FVM_GRAPHICS_STENCIL_KEEP ||
        face.depth_fail != FVM_GRAPHICS_STENCIL_KEEP ||
        face.stencil_fail != FVM_GRAPHICS_STENCIL_KEEP;
}


/* EN: Translate an already validated eight-bit update operation.
 * RU: Перевести проверенную операцию над восемью битами трафарета. */
GLenum action(FVM_GraphicsStencilAction operation)
{
    static const GLenum modes[] = { /* FVM_GraphicsStencilAction order / По порядку действий. */
        GL_KEEP, GL_ZERO, GL_REPLACE, GL_INVERT, GL_INCR, GL_DECR, GL_INCR_WRAP, GL_DECR_WRAP
    };
    return modes[operation];
}


/* EN: Set the operations for side in the current gl context. FlashVM
 * checks depth first. GLES checks stencil first. Reject conflicting
 * outcomes when both can fail and a byte can actually be modified.
 * RU: Настроить действия для стороны side в текущем контексте gl.
 * ВМ проверяет глубину первой, а GLES начинает с трафарета. При разных
 * действиях для двух возможных отказов оставить запись трафарета ВМ. */
bool configure_face(const FvmGl *gl, const FvmDrawTarget *target, GLenum side,
    const FVM_GraphicsStencilFaceState &face)
{
    const FVM_GraphicsStencilState &stencil = target->stencil;
    const FVM_GraphicsCompare depth = target->state.depth_test ?
        target->state.compare : FVM_GRAPHICS_COMPARE_ALWAYS;
    if (depth != FVM_GRAPHICS_COMPARE_ALWAYS && depth != FVM_GRAPHICS_COMPARE_NEVER &&
        face.compare != FVM_GRAPHICS_COMPARE_ALWAYS && stencil.write_mask &&
        face.stencil_fail != face.depth_fail)
    {
        return false;
    }
    const GLenum fail = depth == FVM_GRAPHICS_COMPARE_NEVER ?
        action(face.depth_fail) : action(face.stencil_fail);
    gl->glStencilFuncSeparate(side, comparison(face.compare), stencil.reference, stencil.read_mask);
    gl->glStencilOpSeparate(side, fail, action(face.depth_fail), action(face.both_pass));
    return true;
}


/* EN: Decode the common reference pair into GLES factors. Reject
 * straight-alpha source-over and undefined modes before using the driver.
 * RU: Декодировать общую эталонную пару множителей GLES. Отклонить
 * смешивание с прямой альфой и неизвестные режимы до вызова драйвера. */
bool blend_factors(FVM_GraphicsBlend mode, GLenum &src, GLenum &dst)
{
    static const GLenum factors[FVM_GRAPHICS_FACTOR_COUNT] = { /* Enum order / Порядок enum. */
        GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
        GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA
    };
    if (mode < FVM_GRAPHICS_BLEND_FACTORS_BASE || mode > FVM_GRAPHICS_BLEND_FACTORS_LAST)
    {
        return false;
    }
    const unsigned int pair = mode - FVM_GRAPHICS_BLEND_FACTORS_BASE;
    src = factors[pair / FVM_GRAPHICS_FACTOR_COUNT];
    dst = factors[pair % FVM_GRAPHICS_FACTOR_COUNT];
    return true;
}


/* EN: Apply common state to every draw buffer, including resets after a
 * prior indexed batch. False if source-over needs the CPU destination.
 * RU: Настроить общее состояние всех буферов, включая сброс предыдущего
 * индексированного вызова. При source-over требуется CPU. */
bool blending(const FvmGl *gl, FVM_GraphicsBlend mode)
{
    if (mode == FVM_GRAPHICS_BLEND_REPLACE)
    {
        gl->glDisable(GL_BLEND);
        return true;
    }
    GLenum src = GL_ZERO;
    GLenum dst = GL_ZERO;
    if (!blend_factors(mode, src, dst))
    {
        return false;
    }
    gl->glEnable(GL_BLEND);
    gl->glBlendEquation(GL_FUNC_ADD);
    gl->glBlendFunc(src, dst);
    return true;
}


/* EN: Apply the exact selected output's blend and write mask with a verified
 * complete indexed dispatch. Geometry and shared depth/stencil stay unchanged.
 * RU: Настроить смешивание и маску точного выхода полной проверенной таблицей.
 * Геометрия и общие глубина/трафарет остаются прежними. */
bool indexed_color(const FvmGlIndexed &gl, unsigned int slot, FVM_GraphicsBlend blend, unsigned int mask)
{
    if (blend == FVM_GRAPHICS_BLEND_REPLACE)
    {
        gl.disable(GL_BLEND, slot);
    }
    else
    {
        GLenum src = GL_ZERO;
        GLenum dst = GL_ZERO;
        if (!blend_factors(blend, src, dst))
        {
            return false;
        }
        gl.enable(GL_BLEND, slot);
        gl.equation(slot, GL_FUNC_ADD);
        gl.blend(slot, src, dst);
    }
    gl.mask(slot, (mask & FVM_GRAPHICS_WRITE_RED) != 0, (mask & FVM_GRAPHICS_WRITE_GREEN) != 0,
        (mask & FVM_GRAPHICS_WRITE_BLUE) != 0, (mask & FVM_GRAPHICS_WRITE_ALPHA) != 0);
    return true;
}


/* EN: Select common or per-output state. Sparse holes are never compacted.
 * On unsupported indexed state no drawing occurs; the next batch resets GL.
 * RU: Выбрать общее или отдельное состояние. Пустые позиции не перенумеровывать.
 * При неподдерживаемом состоянии рисунка нет; следующий вызов сбрасывает GL. */
bool colors(const FvmGl *gl, const FvmDrawTarget *target)
{
    const FVM_GraphicsPipelineState &state = target->state;
    const unsigned int overrides = target->mrt ? target->mrt->overrides : 0U;
    if (!overrides)
    {
        if (!blending(gl, state.blend))
        {
            return false;
        }
        gl->glColorMask((state.color_mask & FVM_GRAPHICS_WRITE_RED) != 0,
            (state.color_mask & FVM_GRAPHICS_WRITE_GREEN) != 0,
            (state.color_mask & FVM_GRAPHICS_WRITE_BLUE) != 0,
            (state.color_mask & FVM_GRAPHICS_WRITE_ALPHA) != 0);
        return true;
    }
    const FvmGlIndexed &indexed = gl->indexed;
    if (!indexed.enable || !indexed.disable || !indexed.equation || !indexed.blend || !indexed.mask)
    {
        return false;
    }
    gl->glDisable(GL_BLEND);
    gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        if (!(target->color_mask & (1U << slot)))
        {
            continue;
        }
        const FVM_GraphicsMrtColor *color = (overrides & (1U << slot)) ? &target->mrt->color[slot] : NULL;
        if (!indexed_color(indexed, slot, color ? color->blend : state.blend,
                color ? color->color_mask : state.color_mask))
        {
            return false;
        }
    }
    return true;
}


/* EN: Set the active gl viewport and face selection. The vertex shader
 * negates Y, so GL row zero is the top CPU row and a positive CPU area
 * remains positive in GL window coordinates.
 * RU: Установить viewport и отсечение в gl. Шейдер обращает Y, поэтому
 * нулевая строка GL соответствует верхней строке CPU, а знак площади совпадает. */
void coverage(const FvmGl *gl, const FVM_GraphicsPipelineState &state)
{
    const FVM_GraphicsRect &viewport = state.viewport;
    gl->glViewport(viewport.x, viewport.y, viewport.width, viewport.height);
    if (state.scissor_enabled)
    {
        const FVM_GraphicsRect &rect = state.scissor;
        gl->glEnable(GL_SCISSOR_TEST);
        gl->glScissor(rect.x, rect.y, rect.width, rect.height);
    }
    else
    {
        gl->glDisable(GL_SCISSOR_TEST);
    }
    gl->glFrontFace(GL_CCW);
    if (state.cull == FVM_GRAPHICS_CULL_NONE)
    {
        gl->glDisable(GL_CULL_FACE);
    }
    else
    {
        gl->glEnable(GL_CULL_FACE);
        gl->glCullFace(state.cull == FVM_GRAPHICS_CULL_FRONT ? GL_FRONT :
            state.cull == FVM_GRAPHICS_CULL_BACK ? GL_BACK : GL_FRONT_AND_BACK);
    }
}

}


/* EN/RU: Contract in pipeline.hpp / Условия вызова в pipeline.hpp. */
bool fvm_gles_writes_stencil(const FVM_GraphicsStencilState &stencil)
{
    return stencil.write_mask && (writes_stencil(stencil.front) || writes_stencil(stencil.back));
}


/* EN/RU: Contract in pipeline.hpp / Условия вызова в pipeline.hpp. */
bool fvm_gles_pipeline(const FvmGl *gl, const FvmDrawTarget *target)
{
    const FVM_GraphicsPipelineState &state = target->state;
    const FVM_GraphicsStencilState &stencil = target->stencil;
    if (!colors(gl, target))
    {
        return false;
    }
    gl->glDisable(GL_DITHER);
    coverage(gl, state);
    if (state.depth_test || state.depth_write)
    {
        gl->glEnable(GL_DEPTH_TEST);
        gl->glDepthFunc(state.depth_test ? comparison(state.compare) : GL_ALWAYS);
    }
    else
    {
        gl->glDisable(GL_DEPTH_TEST);
    }
    gl->glDepthMask(state.depth_write ? GL_TRUE : GL_FALSE);
    if (stencil.front.compare != FVM_GRAPHICS_COMPARE_ALWAYS ||
        stencil.back.compare != FVM_GRAPHICS_COMPARE_ALWAYS || fvm_gles_writes_stencil(stencil))
    {
        if (!target->depth || !configure_face(gl, target, GL_FRONT, stencil.front) ||
            !configure_face(gl, target, GL_BACK, stencil.back))
        {
            return false;
        }
        gl->glEnable(GL_STENCIL_TEST);
        gl->glStencilMask(stencil.write_mask);
    }
    else
    {
        gl->glDisable(GL_STENCIL_TEST);
    }
    return gl->glGetError() == GL_NO_ERROR;
}
