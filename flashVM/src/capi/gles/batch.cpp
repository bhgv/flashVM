/* Copyright (c) 2026 bhgv
 * EN: Repack only referenced vertices, issue one ES3 indexed draw, then
 * synchronize into private staging buffers before common publication.
 * RU: Собрать только используемые вершины, выполнить индексное рисование
 * ES3 и синхронизировать закрытые копии до общей публикации.
 */
#include "batch.hpp"
#include <cstdlib>
#include <cstring>

#define FVM_GL_U16_BYTES 2U     /* Packed index bytes / Байт в индексе. */
#define FVM_GL_U16_HIGH 256U    /* High byte multiplier / Вес старшего байта. */
#define FVM_GL_U16_COUNT 65536U /* Unique source indices / Диапазон вершин. */

namespace
{


/* EN: Short-lived names, destroyed even on incomplete upload.
 * RU: Временные имена с очисткой при неполной загрузке. */
struct Geometry
{
    GLuint array;    /* Private layout / Своя раскладка. */
    GLuint vertices; /* Compact vec4 stream / Поток vec4. */
    GLuint indices;  /* Rebased indices / Новые индексы. */
};


/* EN: GL uses native uint32 elements so input vertex 65535 is never a
 * primitive restart. Populate compact vertices with validated format defaults.
 * RU: Индексы GL в uint32 сохраняют вершину 65535 при перезапуске примитива.
 * Собрать компактные вершины с проверенными значениями по умолчанию. */
bool compact(FVM_GraphicsDevice *device, const FvmGlesProgram &program, GLuint *elements,
    size_t length, float *packed, size_t &used)
{
    size_t maximum = 0;
    for (size_t i = 0; i < length; ++i)
    {
        if (maximum < elements[i])
        {
            maximum = elements[i];
        }
    }
    GLuint *map = static_cast<GLuint *>(std::calloc(maximum + 1U, sizeof(GLuint)));
    if (!map)
    {
        return false;
    }
    GLuint next = 0;
    for (size_t i = 0; i < length; ++i)
    {
        GLuint &entry = map[elements[i]];
        if (!entry)
        {
            FVM_GraphicsShaderInputs input;
            input.struct_size = sizeof(input);
            if (fvm_graphics_vertex_read(device, elements[i], program.mask, &input) != FVM_OK)
            {
                std::free(map);
                return false;
            }
            for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
            {
                if (program.attributes[slot] >= 0)
                {
                    std::memcpy(packed + used, input.attributes[slot], sizeof(input.attributes[slot]));
                    used += FVM_DRAW_VERTEX_LANES;
                }
            }
            entry = ++next;
        }
        elements[i] = entry - 1U;
    }
    std::free(map);
    return true;
}


/* EN: Upload dense stream and element buffers to a fresh VAO. Release CPU
 * storage after glBufferData copies it. All counts have passed draw limits.
 * RU: Загрузить плотный поток и индексы в новый VAO. Временные копии CPU
 * удалить после glBufferData. Размеры проверены общим кодом рисования. */
bool upload(const FvmGl *gl, Geometry &mesh, FVM_GraphicsDevice *device,
    const FvmGlesProgram &program, GLuint *elements, size_t length)
{
    size_t stride = 0;
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        if (program.attributes[slot] >= 0)
        {
            stride += FVM_DRAW_VERTEX_LANES;
        }
    }
    const size_t capacity = length < FVM_GL_U16_COUNT ? length : FVM_GL_U16_COUNT;
    float *packed = static_cast<float *>(std::malloc(capacity * stride * sizeof(float)));
    size_t used = 0;
    if ((stride && !packed) || !compact(device, program, elements, length, packed, used))
    {
        std::free(packed);
        return false;
    }
    gl->glGenVertexArrays(1, &mesh.array);
    gl->glBindVertexArray(mesh.array);
    gl->glGenBuffers(1, &mesh.indices);
    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.indices);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, length * sizeof(GLuint), elements, GL_STREAM_DRAW);
    if (stride)
    {
        gl->glGenBuffers(1, &mesh.vertices);
        gl->glBindBuffer(GL_ARRAY_BUFFER, mesh.vertices);
        gl->glBufferData(GL_ARRAY_BUFFER, used * sizeof(float), packed, GL_STREAM_DRAW);
    }
    std::free(packed);
    if (!mesh.array || !mesh.indices || (stride && !mesh.vertices) || gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    size_t offset = 0;
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        if (program.attributes[slot] >= 0)
        {
            const GLuint location = static_cast<GLuint>(program.attributes[slot]);
            gl->glEnableVertexAttribArray(location);
            gl->glVertexAttribPointer(location, FVM_DRAW_VERTEX_LANES, GL_FLOAT, GL_FALSE,
                static_cast<GLsizei>(stride * sizeof(float)), reinterpret_cast<const void *>(offset));
            offset += FVM_DRAW_VERTEX_LANES * sizeof(float);
        }
    }
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN: Expand length little-endian uint16 indices starting at first into
 * native uint32 in reverse order to reuse the same allocation. Submit once.
 * RU: Расширить length индексов uint16 от first в uint32 с конца в том же
 * выделении. Отправить один вызов на устройство. */
bool draw(const FvmGl *gl, FVM_GraphicsDevice *device, const FvmGlesProgram &program,
    FVM_GraphicsHandle indices, size_t first, size_t length)
{
    GLuint *elements = static_cast<GLuint *>(std::malloc(length * sizeof(GLuint)));
    if (!elements)
    {
        return false;
    }
    unsigned char *wire = reinterpret_cast<unsigned char *>(elements);
    if (fvm_graphics_buffer_read_elements(device, indices, first, length,
        wire, length * FVM_GL_U16_BYTES) != FVM_OK)
    {
        std::free(elements);
        return false;
    }
    for (size_t n = length; n > 0; --n)
    {
        const size_t start = (n - 1U) * FVM_GL_U16_BYTES;
        elements[n - 1U] = wire[start] + FVM_GL_U16_HIGH * wire[start + 1U];
    }
    Geometry mesh = {};
    bool ok = upload(gl, mesh, device, program, elements, length);
    std::free(elements);
    if (ok)
    {
        gl->glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(length), GL_UNSIGNED_INT, 0);
        ok = gl->glGetError() == GL_NO_ERROR;
    }
    gl->glBindVertexArray(0);
    gl->glDeleteVertexArrays(1, &mesh.array);
    gl->glDeleteBuffers(1, &mesh.vertices);
    gl->glDeleteBuffers(1, &mesh.indices);
    return ok;
}
}


/* EN/RU: Contract/Договор — batch.hpp. */
const char *fvm_gles_batch(FvmAccelerator *engine, FvmDrawTarget *target,
    FVM_GraphicsHandle indices, size_t first, size_t count)
{
    const FvmGl *gl = fvm_egl_gl(engine->owner);
    FvmGlesTarget buffers = {};
    buffers.cache = &engine->depthCache;
    FvmGlesProgram program = {};
    const char *reason = 0;
    if (!fvm_gles_begin_target(gl, target, &buffers))
    {
        reason = "CPU fallback: GLES framebuffer or pipeline";
    }
    else if (!fvm_gles_bind_program(gl, target->device, &program, &engine->cache))
    {
        reason = "CPU fallback: GLES program or sampler";
    }
    else if (!draw(gl, target->device, program, indices, first, count * FVM_DRAW_TRIANGLE_VERTICES))
    {
        reason = "CPU fallback: GLES geometry";
    }
    else if (!fvm_gles_read_target(gl, target, &buffers))
    {
        reason = "CPU fallback: GLES readback";
    }
    gl->glUseProgram(0);
    fvm_gles_release_program(gl, &program);
    fvm_gles_release_target(gl, &buffers);
    return reason;
}
