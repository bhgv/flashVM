/* Copyright (c) 2026 bhgv
 * EN: Stage RGBA8 and D24S8 in private GL textures. Publish only after all
 * operations complete, so a CPU retry always sees the original scratch.
 * RU: Скопировать RGBA8 и D24S8 в закрытые текстуры GL. Публикация после
 * всех операций сохраняет исходные данные для повторного рисования на CPU.
 */
#include "pipeline.hpp"
#include "flashvm/graphics_multisample.h"
extern "C"
{
#include "../graphics_depth_private.h"
#include "../graphics_multisample_private.h"
#include "../graphics_stencil_private.h"
}
#include <cstdlib>
#include <cstring>

#define FVM_GLES_STENCIL_BITS 8U /* S8 in the low bits of GL_UNSIGNED_INT_24_8 / S8 в младших битах. */
#define FVM_GLES_PRIMARY_OUTPUT 1U /* Only oc0 / Только oc0. */

namespace
{


/* EN: Check sizes before allocating and reject implicit glViewport clipping.
 * RU: Проверить размеры до выделения и исключить усечение glViewport. */
bool supported(const FvmGl *gl, const FvmDrawTarget *target)
{
    if (!target->pixels || !target->width || !target->height ||
        target->width > FVM_GRAPHICS_DEVICE_MAX_DIM || target->height > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        target->sample_count != FVM_GRAPHICS_REFERENCE_SAMPLE_1 ||
        target->mrt || target->half_color_mask || target->color_mask != FVM_GLES_PRIMARY_OUTPUT ||
        (!target->depth && (target->state.depth_test || target->state.depth_write)))
    {
        return false;
    }
    GLint dimensions[2] = {0, 0};
    GLint maximum = 0;
    gl->glGetIntegerv(GL_MAX_VIEWPORT_DIMS, dimensions);
    gl->glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maximum);
    return gl->glGetError() == GL_NO_ERROR &&
        static_cast<GLint>(target->width) <= dimensions[0] &&
        static_cast<GLint>(target->height) <= dimensions[1] &&
        static_cast<GLint>(target->width) <= maximum &&
        static_cast<GLint>(target->height) <= maximum;
}


/* EN: Create one owned texture name and initialize the requested attachment
 * from the borrowed CPU plane. Return false on driver failure, retaining
 * partial names for the common release path.
 * RU: Создать текстуру и заполнить плоскость данными CPU. При ошибке
 * драйвера вернуть false, оставив имя для общего освобождения. */
bool attach(const FvmGl *gl, const FvmDrawTarget *target, GLuint &name, GLenum attachment,
    GLint storage, GLenum format, GLenum type, const void *plane)
{
    gl->glGenTextures(1, &name);
    if (!name)
    {
        return false;
    }
    gl->glBindTexture(GL_TEXTURE_2D, name);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, storage, target->width, target->height, 0, format, type, plane);
    if (attachment != GL_NONE)
    {
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, name, 0);
        gl->glBindTexture(GL_TEXTURE_2D, 0);
    }
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN: Match the GL extension token exactly. A missing direct transfer path
 * selects the GLES 3 shader copy. No unadvertised format is tried.
 * RU: Искать точное имя расширения GL. Если прямой перенос недоступен,
 * использовать шейдер GLES 3 без попыток читать неподдерживаемый формат. */
bool direct_read(const FvmGl *gl)
{
    GLint count = 0;
    gl->glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; ++i)
    {
        const GLubyte *name = gl->glGetStringi(GL_EXTENSIONS, i);
        if (name && !std::strcmp(reinterpret_cast<const char *>(name), "GL_NV_read_depth_stencil"))
        {
            return true;
        }
    }
    return false;
}


/* EN: Compile a constant shader of the given type and attach to program.
 * The program owns the compiled shader after this call. False on failure.
 * RU: Собрать постоянный шейдер типа type и присоединить к program.
 * Шейдером владеет программа. При ошибке вернуть false. */
bool compile(const FvmGl *gl, GLuint program, GLenum type, const char *source)
{
    const GLuint shader = gl->glCreateShader(type);
    if (!shader)
    {
        return false;
    }
    GLint ready = GL_FALSE;
    gl->glShaderSource(shader, 1, &source, NULL);
    gl->glCompileShader(shader);
    gl->glGetShaderiv(shader, GL_COMPILE_STATUS, &ready);
    if (ready)
    {
        gl->glAttachShader(program, shader);
    }
    gl->glDeleteShader(shader);
    return ready == GL_TRUE;
}


/* EN: Link the S8 transfer program if stencil is set, otherwise the D24 encoder.
 * Convert one D24 sample per pixel to three little-endian color bytes.
 * GLES 3 allows sampling D24S8 even when depth glReadPixels is unavailable.
 * Use a second texture with the previous D24 values. Matching samples keep
 * their original bytes, avoiding drift from UNORM conversion on every draw.
 * RU: Собрать программу для S8 при stencil или иначе для D24.
 * Перенести D24 каждого пикселя в три байта цвета от младшего к старшему.
 * GLES 3 позволяет читать текстуру D24S8 и без glReadPixels для глубины.
 * Вторая текстура содержит прежние D24. Совпадающие пробы сохраняют исходные
 * байты, чтобы преобразование UNORM не накапливало погрешности. */
bool link_encoder(const FvmGl *gl, GLuint program, bool stencil)
{
    static const char vertex[] = /* Oversized triangle / Треугольник на весь кадр. */
        "#version 300 es\n"
        "void main() {\n"
        "    vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);\n"
        "    gl_Position = vec4(p, 0.0, 1.0);\n"
        "}\n";
    static const char fragment[] = /* Pack D24 / Упаковка D24. */
        "#version 300 es\n"
        "precision highp float;\n"
        "precision highp int;\n"
        "uniform highp sampler2D imageDepth;\n"
        "uniform highp sampler2D oldDepth;\n"
        "out vec4 packedColor;\n"
        "void main() {\n"
        "    ivec2 atPixel = ivec2(gl_FragCoord.xy);\n"
        "    float d = texelFetch(imageDepth, atPixel, 0).r;\n"
        "    float old = texelFetch(oldDepth, atPixel, 0).r;\n"
        "    uint code = uint(roundEven(d * 16777215.0));\n"
        "    uvec3 bytes = uvec3(code, code >> 8u, code >> 16u) & 255u;\n"
        "    packedColor = vec4(vec3(bytes) / 255.0, d == old ? 0.0 : 1.0);\n"
        "}\n";
    static const char bit[] = /* Add one S8 bit / Добавление бита S8. */
        "#version 300 es\n"
        "precision highp float;\n"
        "uniform highp int weight;\n"
        "out vec4 packedColor;\n"
        "void main() { packedColor = vec4(float(weight) / 255.0, 0.0, 0.0, 0.0); }\n";
    if (!compile(gl, program, GL_VERTEX_SHADER, vertex) ||
        !compile(gl, program, GL_FRAGMENT_SHADER, stencil ? bit : fragment))
    {
        return false;
    }
    GLint ready = GL_FALSE;
    gl->glLinkProgram(program);
    gl->glGetProgramiv(program, GL_LINK_STATUS, &ready);
    return ready == GL_TRUE;
}


/* EN: Sample the completed and initial depth textures with program, staging
 * bytes in state. Return false on any error without touching target.
 * RU: Прочитать готовую и исходную глубину через program в память state.
 * При ошибке вернуть false, оставив target нетронутым. */
bool encode(const FvmGl *gl, GLuint program, const FvmDrawTarget *target, const FvmGlesTarget *state)
{
    const GLint sampler = gl->glGetUniformLocation(program, "imageDepth");
    const GLint previous = gl->glGetUniformLocation(program, "oldDepth");
    if (sampler < 0 || previous < 0)
    {
        return false;
    }
    GLuint original = 0;
    gl->glActiveTexture(GL_TEXTURE1);
    if (!attach(gl, target, original, GL_NONE, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL,
            GL_UNSIGNED_INT_24_8, state->packed))
    {
        gl->glDeleteTextures(1, &original);
        gl->glActiveTexture(GL_TEXTURE0);
        return false;
    }
    gl->glUseProgram(program);
    gl->glUniform1i(sampler, 0);
    gl->glUniform1i(previous, 1);
    gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, 0, 0);
    gl->glActiveTexture(GL_TEXTURE0);
    gl->glBindTexture(GL_TEXTURE_2D, state->depth);
    gl->glDisable(GL_BLEND);
    gl->glDisable(GL_SCISSOR_TEST);
    gl->glDisable(GL_CULL_FACE);
    gl->glDisable(GL_DEPTH_TEST);
    gl->glDisable(GL_STENCIL_TEST);
    gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl->glViewport(0, 0, target->width, target->height);
    gl->glBindVertexArray(0);
    gl->glDrawArrays(GL_TRIANGLES, 0, FVM_DRAW_TRIANGLE_VERTICES);
    gl->glReadPixels(0, 0, target->width, target->height, GL_RGBA, GL_UNSIGNED_BYTE, state->packed);
    gl->glUseProgram(0);
    gl->glDeleteTextures(1, &original);
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN: Sample S8 through fixed-function tests when packed readback is absent.
 * Draw the value of each set bit additively into the red byte. The original
 * color is already staged. Only modify the pending VM bytes on success.
 * RU: При отсутствии прямого чтения получить S8 через проверку трафарета.
 * Сложить веса установленных битов в красном канале. Исходный цвет уже
 * сохранён. Обновить рабочие байты ВМ только после успешного чтения. */
bool encode_stencil(const FvmGl *gl, const FvmDrawTarget *target, FvmGlesTarget *state)
{
    FvmGlesDepthCache *cache = state->cache;
    GLuint program = cache ? cache->stencilProgram : 0;
    if (!program)
    {
        program = gl->glCreateProgram();
        if (!program || !link_encoder(gl, program, true))
        {
            gl->glDeleteProgram(program);
            return false;
        }
        if (cache)
        {
            cache->stencilProgram = program;
        }
    }
    const GLint weight = gl->glGetUniformLocation(program, "weight");
    const size_t count = static_cast<size_t>(target->width) * target->height;
    unsigned char *transfer = static_cast<unsigned char *>(std::malloc(count * FVM_REFERENCE_RGBA_BYTES));
    if (weight < 0 || !transfer)
    {
        std::free(transfer);
        if (!cache)
        {
            gl->glDeleteProgram(program);
        }
        return false;
    }
    gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, state->depth, 0);
    gl->glDisable(GL_SCISSOR_TEST);
    gl->glDisable(GL_CULL_FACE);
    gl->glDisable(GL_DEPTH_TEST);
    gl->glViewport(0, 0, target->width, target->height);
    gl->glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_FALSE);
    gl->glClearColor(0, 0, 0, 0);
    gl->glClear(GL_COLOR_BUFFER_BIT);
    gl->glEnable(GL_STENCIL_TEST);
    gl->glStencilMask(0);
    gl->glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    gl->glEnable(GL_BLEND);
    gl->glBlendEquation(GL_FUNC_ADD);
    gl->glBlendFunc(GL_ONE, GL_ONE);
    gl->glBindVertexArray(0);
    gl->glUseProgram(program);
    for (unsigned int bit = 1U; bit <= FVM_GRAPHICS_STENCIL_MASK; bit <<= 1)
    {
        gl->glStencilFuncSeparate(GL_FRONT_AND_BACK, GL_NOTEQUAL, 0, bit);
        gl->glUniform1i(weight, static_cast<GLint>(bit));
        gl->glDrawArrays(GL_TRIANGLES, 0, FVM_DRAW_TRIANGLE_VERTICES);
    }
    gl->glReadPixels(0, 0, target->width, target->height, GL_RGBA, GL_UNSIGNED_BYTE, transfer);
    gl->glUseProgram(0);
    if (!cache)
    {
        gl->glDeleteProgram(program);
    }
    const bool success = gl->glGetError() == GL_NO_ERROR;
    if (success)
    {
        unsigned char *bytes = reinterpret_cast<unsigned char *>(state->packed);
        for (size_t i = 0; i < count; ++i)
        {
            bytes[i * FVM_DRAW_DEPTH_STRIDE + FVM_DRAW_STENCIL_OFFSET] = transfer[i * FVM_REFERENCE_RGBA_BYTES];
        }
    }
    std::free(transfer);
    return success;
}


/* EN: Stage D24S8 into packed without changing target. Direct transfers
 * use native uint32. Portable stencil runs after the final depth conversion.
 * RU: Получить D24S8 в packed без изменения target. Прямой путь даёт
 * машинные uint32. Переносимый путь получает S8 после преобразования D24. */
bool read_depth(const FvmGl *gl, const FvmDrawTarget *target, FvmGlesTarget *state)
{
    FvmGlesDepthCache *cache = state->cache;
    const bool direct = cache && cache->checked ? cache->direct : direct_read(gl);
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    if (cache)
    {
        cache->checked = true;
        cache->direct = direct;
    }
    if (direct)
    {
        gl->glReadPixels(0, 0, target->width, target->height, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, state->packed);
    }
    else if (target->state.depth_write)
    {
        GLuint program = cache ? cache->program : 0;
        if (!program)
        {
            program = gl->glCreateProgram();
            if (!program)
            {
                return false;
            }
            if (!link_encoder(gl, program, false))
            {
                gl->glDeleteProgram(program);
                return false;
            }
            if (cache)
            {
                cache->program = program;
            }
        }
        const bool ok = encode(gl, program, target, state);
        if (!cache)
        {
            gl->glDeleteProgram(program);
        }
        if (!ok)
        {
            return false;
        }
    }
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    const size_t count = static_cast<size_t>(target->width) * target->height;
    unsigned char *bytes = reinterpret_cast<unsigned char *>(state->packed);
    const bool stencil = fvm_gles_writes_stencil(target->stencil);
    for (size_t i = 0; i < count; ++i)
    {
        const size_t offset = i * FVM_DRAW_DEPTH_STRIDE;
        const unsigned char *old = target->depth + offset;
        if (direct)
        {
            const GLuint value = state->packed[i];
            fvm_draw_depth_write(bytes + offset, target->state.depth_write ?
                value >> FVM_GLES_STENCIL_BITS : fvm_draw_depth_read(old));
            bytes[offset + FVM_DRAW_STENCIL_OFFSET] = stencil ?
                static_cast<unsigned char>(value) : old[FVM_DRAW_STENCIL_OFFSET];
        }
        else if (!target->state.depth_write || !bytes[offset + FVM_DRAW_STENCIL_OFFSET])
        {
            std::memcpy(bytes + offset, old, FVM_DRAW_DEPTH_STRIDE);
        }
        else
        {
            bytes[offset + FVM_DRAW_STENCIL_OFFSET] = old[FVM_DRAW_STENCIL_OFFSET];
        }
    }
    return direct || !stencil || encode_stencil(gl, target, state);
}

}


/* EN/RU: Contract in target.hpp / Условия вызова в target.hpp. */
bool fvm_gles_begin_target(const FvmGl *gl, FvmDrawTarget *target, FvmGlesTarget *out)
{
    if (!supported(gl, target) || !fvm_gles_pipeline(gl, target))
    {
        return false;
    }
    const size_t count = static_cast<size_t>(target->width) * target->height;
    out->rgba = static_cast<unsigned char *>(std::malloc(count * FVM_REFERENCE_RGBA_BYTES));
    if (!out->rgba)
    {
        return false;
    }
    gl->glGenFramebuffers(1, &out->framebuffer);
    if (!out->framebuffer)
    {
        return false;
    }
    gl->glBindFramebuffer(GL_FRAMEBUFFER, out->framebuffer);
    gl->glActiveTexture(GL_TEXTURE0);
    if (!attach(gl, target, out->color, GL_COLOR_ATTACHMENT0, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, target->pixels))
    {
        return false;
    }
    if (target->depth)
    {
        out->packed = static_cast<GLuint *>(std::malloc(count * sizeof(GLuint)));
        if (!out->packed)
        {
            return false;
        }
        for (size_t i = 0; i < count; ++i)
        {
            const unsigned char *pixel = target->depth + i * FVM_DRAW_DEPTH_STRIDE;
            out->packed[i] = static_cast<GLuint>(fvm_draw_depth_read(pixel) << FVM_GLES_STENCIL_BITS) |
                pixel[FVM_DRAW_STENCIL_OFFSET];
        }
        if (!attach(gl, target, out->depth, GL_DEPTH_STENCIL_ATTACHMENT, GL_DEPTH24_STENCIL8,
                GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, out->packed))
        {
            return false;
        }
    }
    return gl->glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE &&
        gl->glGetError() == GL_NO_ERROR;
}


/* EN/RU: Contract in target.hpp / Условия вызова в target.hpp. */
bool fvm_gles_read_target(const FvmGl *gl, FvmDrawTarget *target, FvmGlesTarget *state)
{
    gl->glReadPixels(0, 0, target->width, target->height, GL_RGBA, GL_UNSIGNED_BYTE, state->rgba);
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    const size_t count = static_cast<size_t>(target->width) * target->height;
    if (target->depth && (target->state.depth_write || fvm_gles_writes_stencil(target->stencil)))
    {
        if (!read_depth(gl, target, state))
        {
            return false;
        }
        std::memcpy(target->depth, state->packed, count * FVM_DRAW_DEPTH_STRIDE);
    }
    std::memcpy(target->pixels, state->rgba, count * FVM_REFERENCE_RGBA_BYTES);
    return true;
}


/* EN/RU: Contract in target.hpp / Условия вызова в target.hpp. */
void fvm_gles_release_target(const FvmGl *gl, FvmGlesTarget *state)
{
    gl->glDeleteFramebuffers(1, &state->framebuffer);
    gl->glDeleteTextures(1, &state->color);
    gl->glDeleteTextures(1, &state->depth);
    std::free(state->rgba);
    std::free(state->packed);
}


/* EN/RU: Contract in target.hpp / Условия вызова в target.hpp. */
void fvm_gles_release_depth_cache(const FvmGl *gl, FvmGlesDepthCache *cache)
{
    if (gl && cache->program)
    {
        gl->glDeleteProgram(cache->program);
    }
    if (gl && cache->stencilProgram)
    {
        gl->glDeleteProgram(cache->stencilProgram);
    }
    *cache = FvmGlesDepthCache();
}
