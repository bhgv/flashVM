/* Copyright (c) 2026 bhgv
 * EN: Compile checked AGAL for the private ES3 context, cache the exact source
 * pair and rebind constants and textures from the current device on every draw.
 * RU: Скомпилировать проверенный AGAL для частного ES3, кешировать точную пару
 * исходников и заново привязывать константы и текстуры устройства при отрисовке.
 */
#include "shaders.hpp"
#include "textures.hpp"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C"
{
#include "../graphics_program_private.h"
#include "../graphics_half_private.h"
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


/* EN: One conservative vector bound. An unknown finite float can reach
 * FLT_MAX. Only components copied from known constants can certify a cube
 * direction. Keep their mask independent of the bound on all four lanes.
 * RU: Консервативная оценка вектора. Неизвестный конечный float достигает
 * FLT_MAX. Направление куба подтверждают только компоненты известных констант.
 * Их маска не зависит от общей границы четырёх компонент. */
struct Bound
{
    double magnitude;     /* Maximum absolute value / Верхняя граница модуля. */
    unsigned int nonzero; /* Proven nonzero lanes / Заведомо ненулевые компоненты. */
};


/* EN: Read one current constant vector. Exclude subnormals and their immediate
 * neighbors as nonzero witnesses, allowing for interpolation and flushing.
 * RU: Прочитать текущую константу. Не опираться на субнормальные значения и
 * ближайшие к ним при проверке на ноль из-за интерполяции и округления. */
Bound constant_bound(const float *values)
{
    Bound result = {};
    for (unsigned int i = 0; i < AGAL_INDEX_LANE_COUNT; ++i)
    {
        const double magnitude = values[i] < 0.0f ? -values[i] : values[i];
        if (magnitude > result.magnitude)
        {
            result.magnitude = magnitude;
        }
        if (magnitude >= 2.0 * FLT_MIN)
        {
            result.nonzero |= 1U << i;
        }
    }
    return result;
}


/* EN: Resolve a direct source from the current banks. Apply the packed
 * swizzle to the guaranteed lanes, retaining the whole register's bound.
 * RU: Выбрать прямой источник из текущих банков. Переставить гарантированные
 * компоненты согласно swizzle, сохраняя оценку модуля всего регистра. */
Bound source_bound(const AgalSource &source, const float constants[][4],
    const Bound *temps, const Bound *varyings)
{
    Bound result = {FLT_MAX, 0};
    if (source.type == AGAL_CONSTANT && !source.indirect)
    {
        result = constant_bound(constants[source.reg]);
    }
    else if (source.type == AGAL_TEMP)
    {
        result = temps[source.reg];
    }
    else if (source.type == AGAL_VARYING && varyings)
    {
        result = varyings[source.reg];
    }
    const unsigned int available = result.nonzero;
    result.nonzero = 0;
    for (unsigned int i = 0; i < AGAL_INDEX_LANE_COUNT; ++i)
    {
        const unsigned int lane = (source.swizzle >> (2U * i)) & 3U;
        if (available & (1U << lane))
        {
            result.nonzero |= 1U << i;
        }
    }
    return result;
}


/* EN: Preserve untouched components and invalidate overwritten evidence.
 * RU: Сохранить незаписанные компоненты и заменить сведения о перезаписанных. */
void assign_bound(Bound &dest, const Bound &value, unsigned int mask)
{
    if (mask == AGAL_ALL || dest.magnitude < value.magnitude)
    {
        dest.magnitude = value.magnitude;
    }
    dest.nonzero = (dest.nonzero & ~mask) | (value.nonzero & mask);
}


/* EN: A MOV chain from a vertex constant is identical at all vertices.
 * Bound all other varying data as arbitrary finite floats. Vertex execution
 * itself was already validated by the common geometry preflight.
 * RU: Цепочка MOV из константы даёт одно значение во всех вершинах.
 * Остальные varying считаем произвольными конечными float. Исполнение вершин
 * уже проверено при общей подготовке геометрии. */
void varying_bounds(const FVM_GraphicsDevice &device, const AgalPlan &vertex, Bound *varyings)
{
    Bound temps[AGAL_TEMPS] = {};
    const Bound unknown = {FLT_MAX, 0};
    for (unsigned int i = 0; i < vertex.count; ++i)
    {
        const AgalInstruction &ins = vertex.code[i];
        if (!ins.mask || (ins.type != AGAL_VARYING && ins.type != AGAL_TEMP))
        {
            continue;
        }
        const Bound value = !vertex.flow && ins.opcode == AGAL_MOV ?
            source_bound(ins.a, device.vertex_constants, temps, NULL) : unknown;
        Bound &dest = ins.type == AGAL_TEMP ? temps[ins.reg] : varyings[ins.reg];
        assign_bound(dest, value, ins.mask);
    }
}


/* EN: Prove each fragment write finite before submission, even on a shader
 * cache hit. GL errors do not report arithmetic overflow or a zero cube
 * direction. Use CPU evaluation when the current inputs cannot exclude either
 * failure. Overestimate growing magnitudes to cover float rounding.
 * RU: До отправки проверить конечность каждой записи, в том числе при попадании
 * в кеш шейдеров. GL не сигнализирует о переполнении и нулевом направлении
 * куба. Если их нельзя исключить, использовать CPU. Для растущих значений
 * завышать оценку с запасом на округление float. */
bool fragment_domain(const FVM_GraphicsDevice &device, const GraphicsProgram &pair)
{
    const AgalPlan &plan = pair.fragment;
    if (plan.flow || plan.derivatives)
    {
        return false;
    }
    Bound temps[AGAL_TEMPS] = {};
    Bound varyings[FVM_GRAPHICS_AGAL2_VARYINGS] = {};
    varying_bounds(device, pair.vertex, varyings);
    for (unsigned int i = 0; i < plan.count; ++i)
    {
        const AgalInstruction &ins = plan.code[i];
        const Bound a = source_bound(ins.a, device.fragment_constants, temps, varyings);
        Bound result = {1.0, 0};
        switch (ins.opcode)
        {
            case AGAL_KIL:
                continue;
            case AGAL_MOV:
            case AGAL_NEG:
            case AGAL_ABS:
                result = a;
                break;
            case AGAL_TEX:
                if (plan.samplers[ins.b.reg].faces == FVM_GRAPHICS_TEXTURE_CUBE &&
                    !(a.nonzero & AGAL_XYZ))
                {
                    return false;
                }
                result.magnitude = plan.version == AGAL2_VERSION ? FVM_HALF_MAX_FINITE : 1.0;
                break;
            case AGAL_SAT:
            case AGAL_FRC:
            case AGAL_SIN:
            case AGAL_COS:
            case AGAL_SGE:
            case AGAL_SLT:
            case AGAL_SGN:
            case AGAL_SEQ:
            case AGAL_SNE:
                break;
            case AGAL_ADD:
            case AGAL_SUB:
            case AGAL_MUL:
            case AGAL_MIN:
            case AGAL_MAX:
            case AGAL_CRS:
            case AGAL_DP3:
            case AGAL_DP4:
            {
                const Bound b = source_bound(ins.b, device.fragment_constants, temps, varyings);
                const double high = a.magnitude > b.magnitude ? a.magnitude : b.magnitude;
                const double low = a.magnitude > b.magnitude ? b.magnitude : a.magnitude;
                if (ins.opcode == AGAL_ADD || ins.opcode == AGAL_SUB)
                {
                    result.magnitude = low == 0.0 ? high : 2.0 * high;
                }
                else if (ins.opcode == AGAL_MUL)
                {
                    result.magnitude = low <= 1.0 ? high : 2.0 * high * low;
                }
                else if (ins.opcode == AGAL_MIN || ins.opcode == AGAL_MAX)
                {
                    result.magnitude = high;
                }
                else
                {
                    result.magnitude = 2.0 * AGAL_INDEX_LANE_COUNT * high * low;
                }
                break;
            }
            default:
                return false;
        }
        if (!(result.magnitude <= FLT_MAX))
        {
            return false;
        }
        if (ins.type == AGAL_TEMP)
        {
            assign_bound(temps[ins.reg], result, ins.mask);
        }
    }
    return true;
}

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
    if (!pair->ready || !fragment_domain(*device, *pair) || !prepare(gl, *pair, device->config.byte_limit, cache))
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
