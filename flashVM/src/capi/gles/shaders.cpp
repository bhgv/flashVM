/* Copyright (c) 2026 bhgv
 * EN: Compile checked AGAL for the private ES3 context, cache the exact source
 * pair and rebind constants and textures from the current device on every draw.
 * RU: Скомпилировать проверенный AGAL для частного ES3, кешировать точную пару
 * исходников и заново привязывать константы и текстуры устройства при отрисовке.
 */
#include "shaders.hpp"
#include "textures.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C"
{
#include "../graphics_program_private.h"
}


namespace
{

/* EN: Compile text for one stage on gl, attach to program and transfer the
 * reference to GL. False leaves no unattached shader, including on link retry.
 * RU: Собрать text одной стадии на gl и передать ссылку программе program.
 * При false непривязанный шейдер удалён, в том числе при повторной сборке. */
bool attachShader(const FvmGl *gl, GLuint program, GLenum stage, const char *text)
{
    const GLuint shader = gl->glCreateShader(stage);
    if (!shader)
    {
        return false;
    }
    GLint ok = GL_FALSE;
    gl->glShaderSource(shader, 1, &text, NULL);
    gl->glCompileShader(shader);
    gl->glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_TRUE)
    {
        gl->glAttachShader(program, shader);
    }
    gl->glDeleteShader(shader);
    return ok == GL_TRUE && gl->glGetError() == GL_NO_ERROR;
}


/* EN: Resolve generated uniform locations once for a linked pair on gl.
 * The relative bank is an array, so query each element the linker retained.
 * RU: Разрешить адреса констант один раз для связанной пары в gl. Косвенный
 * банк является массивом, поэтому запрашиваем каждый сохранённый элемент. */
void locations(const FvmGl *gl, FvmGlesCache &linked, const GraphicsProgram &pair)
{
    char name[sizeof("fvm_vc[4294967295]")];
    unsigned int i;
    for (i = 0; i < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++i)
    {
        sprintf(name, "fvm_va%u", i);
        linked.attributes[i] = gl->glGetAttribLocation(linked.id, name);
    }
    for (i = 0; i < AGAL_PLAN_VERTEX_CONSTANTS(&pair.vertex); ++i)
    {
        sprintf(name, pair.vertex.relative_constants ? "fvm_vc[%u]" : "fvm_vc%u", i);
        linked.vertexBank[i] = gl->glGetUniformLocation(linked.id, name);
    }
    for (i = 0; i < AGAL_PLAN_FRAGMENT_CONSTANTS(&pair.fragment); ++i)
    {
        sprintf(name, "fvm_fc%u", i);
        linked.fragmentBank[i] = gl->glGetUniformLocation(linked.id, name);
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++i)
    {
        sprintf(name, "fvm_fs%u", i);
        linked.samplers[i] = gl->glGetUniformLocation(linked.id, name);
    }
}


/* EN: Link candidate from the two validated stages in pair. Caller cleans up
 * all names in candidate on failure. Only the owning context calls gl.
 * RU: Связать candidate из двух проверенных стадий pair. При отказе вызывающий
 * освободит все имена candidate. Только контекст владельца обращается к gl. */
bool linkPair(const FvmGl *gl, FvmGlesCache &candidate, const GraphicsProgram &pair)
{
    candidate.id = gl->glCreateProgram();
    if (!candidate.id || !attachShader(gl, candidate.id, GL_VERTEX_SHADER, candidate.vertex) ||
        !attachShader(gl, candidate.id, GL_FRAGMENT_SHADER, candidate.fragment))
    {
        return false;
    }
    GLint ok = GL_FALSE;
    gl->glLinkProgram(candidate.id);
    gl->glGetProgramiv(candidate.id, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE)
    {
        return false;
    }
    locations(gl, candidate, pair);
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN: Prepare pair under the device's byte limit. Compare both sources rather
 * than the token because upload can change code without changing identity.
 * Keep the last working cache on failure. The GL owner serializes all access.
 * RU: Подготовить pair в пределах лимита байтов устройства. Сравнить оба текста,
 * так как загрузка меняет код, сохраняя токен. При отказе оставить прежний кеш.
 * Обращения упорядочены владельцем GL. */
bool prepare(const FvmGl *gl, const GraphicsProgram &pair, size_t limit, FvmGlesCache *cache)
{
    const size_t vbytes = fvm_agal_essl3(&pair.vertex, NULL);
    const size_t fbytes = fvm_agal_essl3(&pair.fragment, NULL);
    if (vbytes > limit || fbytes > limit - vbytes)
    {
        return false;
    }
    FvmGlesCache candidate = {};
    candidate.vertex = static_cast<char *>(malloc(vbytes));
    candidate.fragment = static_cast<char *>(malloc(fbytes));
    if (!candidate.vertex || !candidate.fragment)
    {
        fvm_gles_release_cache(gl, &candidate);
        return false;
    }
    fvm_agal_essl3(&pair.vertex, candidate.vertex);
    fvm_agal_essl3(&pair.fragment, candidate.fragment);
    if (cache->id && !strcmp(candidate.vertex, cache->vertex) &&
        !strcmp(candidate.fragment, cache->fragment))
    {
        fvm_gles_release_cache(gl, &candidate);
        return true;
    }
    if (!linkPair(gl, candidate, pair))
    {
        fvm_gles_release_cache(gl, &candidate);
        return false;
    }
    fvm_gles_release_cache(gl, cache);
    *cache = candidate;
    return true;
}


/* EN: Transfer count register vectors from bank to their active GL locations.
 * Pointers are borrowed for this call and arrays are bounded by the stage.
 * RU: Передать count векторов bank активным адресам GL. Указатели заимствованы
 * на время вызова, длина массивов ограничена стадией. */
void uploadBank(const FvmGl *gl, const GLint *locations, const float bank[][4], unsigned int count)
{
    for (unsigned int i = 0; i < count; ++i)
    {
        if (locations[i] >= 0)
        {
            gl->glUniform4fv(locations[i], 1, bank[i]);
        }
    }
}

}


/* EN: Reject fragment operations whose domain errors must roll back a draw.
 * GLSL permits an undefined result instead. Vertex domains were checked during
 * the common preflight, before any driver call.
 * RU: Передать CPU фрагментные операции, выход из области определения которых
 * отменяет рисование. GLSL допускает неопределённый результат. Вершины уже
 * проверены общим кодом до вызова драйвера. */
static bool fragment_domain(const AgalPlan &plan)
{
    for (unsigned int i = 0; i < plan.count; ++i)
    {
        const unsigned int op = plan.code[i].opcode;
        if (op == AGAL_DIV || op == AGAL_RCP || op == AGAL_SQT || op == AGAL_RSQ ||
            op == AGAL_LOG || op == AGAL_EXP || op == AGAL_POW || op == AGAL_NRM)
        {
            return false;
        }
    }
    return true;
}


/* EN/RU: Contract/Договор — shaders.hpp. */
bool fvm_gles_bind_program(const FvmGl *gl, FVM_GraphicsDevice *device,
    FvmGlesProgram *out, FvmGlesCache *cache)
{
    FVM_GraphicsHandle handle;
    if (fvm_graphics_program_get_bound(device, &handle) != FVM_OK)
    {
        return false;
    }
    const DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    if (!entry)
    {
        return false;
    }
    const GraphicsProgram *pair = static_cast<const GraphicsProgram *>(entry->local);
    if (!pair->ready || !fragment_domain(pair->fragment) || !prepare(gl, *pair, device->config.byte_limit, cache))
    {
        return false;
    }
    out->id = cache->id;
    out->mask = pair->vertex.attributes;
    memcpy(out->attributes, cache->attributes, sizeof(out->attributes));
    gl->glUseProgram(out->id);
    uploadBank(gl, cache->vertexBank, device->vertex_constants, AGAL_PLAN_VERTEX_CONSTANTS(&pair->vertex));
    uploadBank(gl, cache->fragmentBank, device->fragment_constants, AGAL_PLAN_FRAGMENT_CONSTANTS(&pair->fragment));
    const bool ready = fvm_gles_bind_textures(gl, device, out, cache);
    gl->glActiveTexture(GL_TEXTURE0);
    return ready && gl->glGetError() == GL_NO_ERROR;
}


/* EN/RU: Contract/Договор — shaders.hpp. */
void fvm_gles_release_program(const FvmGl *gl, FvmGlesProgram *program)
{
    gl->glUseProgram(0);
    gl->glActiveTexture(GL_TEXTURE0);
    gl->glDeleteTextures(FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS, program->textures);
    memset(program, 0, sizeof(*program));
}


/* EN/RU: Contract/Договор — shaders.hpp. */
void fvm_gles_release_cache(const FvmGl *gl, FvmGlesCache *cache)
{
    if (gl && cache->id)
    {
        gl->glDeleteProgram(cache->id);
    }
    free(cache->vertex);
    free(cache->fragment);
    memset(cache, 0, sizeof(*cache));
}
