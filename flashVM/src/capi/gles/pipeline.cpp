/* Copyright (c) 2026 bhgv
 * EN: Fixed-function state for a single color attachment with optional D24S8.
 * RU: Фиксированные операции для одной цветовой плоскости и необязательной D24S8.
 */
#include "pipeline.hpp"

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


/* EN: Configure gl from validated state. CPU handles straight-alpha source
 * over because normalization by the new alpha needs the destination.
 * RU: Настроить gl по проверенному state. Смешивание с прямой альфой
 * выполняет CPU, так как нормировка по новой альфе требует прежнего цвета. */
bool blending(const FvmGl *gl, FVM_GraphicsBlend mode)
{
    static const GLenum factors[FVM_GRAPHICS_FACTOR_COUNT] = { /* Enum order / Порядок enum. */
        GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
        GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA
    };
    if (mode == FVM_GRAPHICS_BLEND_REPLACE)
    {
        gl->glDisable(GL_BLEND);
        return true;
    }
    if (mode < FVM_GRAPHICS_BLEND_FACTORS_BASE || mode > FVM_GRAPHICS_BLEND_FACTORS_LAST)
    {
        return false;
    }
    const unsigned int pair = mode - FVM_GRAPHICS_BLEND_FACTORS_BASE;
    gl->glEnable(GL_BLEND);
    gl->glBlendEquation(GL_FUNC_ADD);
    gl->glBlendFunc(factors[pair / FVM_GRAPHICS_FACTOR_COUNT], factors[pair % FVM_GRAPHICS_FACTOR_COUNT]);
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
    if (!blending(gl, state.blend))
    {
        return false;
    }
    gl->glDisable(GL_DITHER);
    coverage(gl, state);
    gl->glColorMask((state.color_mask & FVM_GRAPHICS_WRITE_RED) != 0,
        (state.color_mask & FVM_GRAPHICS_WRITE_GREEN) != 0,
        (state.color_mask & FVM_GRAPHICS_WRITE_BLUE) != 0,
        (state.color_mask & FVM_GRAPHICS_WRITE_ALPHA) != 0);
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
