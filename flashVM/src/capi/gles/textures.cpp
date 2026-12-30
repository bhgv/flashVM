/* Copyright (c) 2026 bhgv
 * EN: Copy preflighted sampler faces into private GL textures. Source levels
 * stay in common device storage, so a failed draw can still run on the CPU.
 * RU: Скопировать проверенные грани в частные текстуры GL. Уровни остаются
 * на общем устройстве, поэтому при отказе рисование может продолжить CPU.
 */
#include "textures.hpp"
#include "flashvm/graphics_texture_half.h"
#include <stdlib.h>

extern "C"
{
#include "../graphics_device_internal.h"
}


namespace
{

/* EN: Map the effective state to a minification rule after AS3 overrides.
 * RU: Выбрать режим уменьшения по состоянию после переопределений AS3. */
GLint minFilter(const FVM_GraphicsSamplerState &state)
{
    const bool linear = state.filter == FVM_GRAPHICS_TEXTURE_LINEAR;
    if (state.mip == FVM_GRAPHICS_MIP_LINEAR)
    {
        return linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
    }
    if (state.mip == FVM_GRAPHICS_MIP_NEAREST)
    {
        return linear ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST;
    }
    return linear ? GL_LINEAR : GL_NEAREST;
}


/* EN: Copy one device face/level to the selected GL image. Charge all copied
 * levels against remaining, including duplicate bindings. Driver errors request
 * CPU fallback. Temporary host storage never exceeds one validated level.
 * RU: Скопировать грань и уровень устройства в выбранный образ GL. Вычесть
 * из remaining даже повторные привязки. При ошибке драйвера вернуться к CPU.
 * Временная память хоста ограничена одним проверенным уровнем. */
bool uploadLevel(const FvmGl *gl, FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    const DeviceBuffer &entry, unsigned int face, unsigned int level, size_t &remaining)
{
    FVM_GraphicsTextureLevel span;
    span.struct_size = sizeof(span);
    if ((entry.streaming_level && !(entry.resident_levels[face] & (1U << level))) ||
        fvm_graphics_texture_level(device, handle, face, level, &span) != FVM_OK ||
        span.bytes > remaining)
    {
        return false;
    }
    const bool half = entry.encoding == FVM_GRAPHICS_TEXTURE_RGBA16F;
    const unsigned short nativeOne = 1U;
    if (half && *reinterpret_cast<const unsigned char *>(&nativeOne) != 1U)
    {
        return false;
    }
    void *pixels = malloc(span.bytes);
    if (!pixels)
    {
        return false;
    }
    const FVM_Result read = half ?
        fvm_graphics_texture_read_half(device, handle, face, level, pixels, span.bytes) :
        fvm_graphics_texture_read(device, handle, face, level, pixels, span.bytes);
    if (read == FVM_OK)
    {
        const GLenum image = entry.texture.faces == FVM_GRAPHICS_TEXTURE_CUBE ?
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + face : GL_TEXTURE_2D;
        gl->glTexImage2D(image, level, half ? GL_RGBA16F : GL_RGBA8, span.width,
            span.height, 0, GL_RGBA, half ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, pixels);
        remaining -= span.bytes;
    }
    free(pixels);
    return read == FVM_OK && gl->glGetError() == GL_NO_ERROR;
}


/* EN: Bind slot of device to the linked sampler location. Leave the GL name
 * in texture even on failure. Remaining bounds copies across the entire draw.
 * CPU linear cube samples clamp within a face, unlike seamless GLES filtering.
 * RU: Привязать слот slot устройства к адресу семплера. Даже при отказе имя GL
 * останется в texture. Остаток remaining ограничивает копии всего вызова.
 * Линейный фильтр CPU ограничен одной гранью куба, GLES смешивает соседние. */
bool bindSlot(const FvmGl *gl, FVM_GraphicsDevice *device, unsigned int slot,
    GLint location, GLuint &texture, size_t &remaining)
{
    FVM_GraphicsHandle handle;
    FVM_GraphicsSamplerState state;
    state.struct_size = sizeof(state);
    if (fvm_graphics_texture_get_bound2(device, slot, &handle) != FVM_OK ||
        fvm_graphics_program_get_sampler_state2(device, slot, &state) != FVM_OK)
    {
        return false;
    }
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->texture.faces || !entry->texture.levels)
    {
        return false;
    }
    const bool cube = entry->texture.faces == FVM_GRAPHICS_TEXTURE_CUBE;
    const bool linear = state.filter == FVM_GRAPHICS_TEXTURE_LINEAR;
    if (cube && linear)
    {
        return false;
    }
    const GLenum target = cube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
    const unsigned int levels = state.mip == FVM_GRAPHICS_MIP_NONE ? 1U : entry->texture.levels;
    gl->glActiveTexture(GL_TEXTURE0 + slot);
    gl->glGenTextures(1, &texture);
    if (!texture)
    {
        return false;
    }
    gl->glBindTexture(target, texture);
    gl->glUniform1i(location, slot);
    gl->glTexParameteri(target, GL_TEXTURE_MIN_FILTER, minFilter(state));
    gl->glTexParameteri(target, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    gl->glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, levels - 1U);
    gl->glTexParameteri(target, GL_TEXTURE_WRAP_S,
        state.address_u == FVM_GRAPHICS_TEXTURE_REPEAT ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    gl->glTexParameteri(target, GL_TEXTURE_WRAP_T,
        state.address_v == FVM_GRAPHICS_TEXTURE_REPEAT ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    for (unsigned int face = 0; face < entry->texture.faces; ++face)
    {
        for (unsigned int level = 0; level < levels; ++level)
        {
            if (!uploadLevel(gl, device, handle, *entry, face, level, remaining))
            {
                return false;
            }
        }
    }
    return true;
}

}


/* EN/RU: Contract/Договор — textures.hpp. */
bool fvm_gles_bind_textures(const FvmGl *gl, FVM_GraphicsDevice *device,
    FvmGlesProgram *draw, const FvmGlesCache *cache)
{
    size_t remaining = device->config.byte_limit;
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
    {
        const GLint location = cache->samplers[slot];
        if (location >= 0 && !bindSlot(gl, device, slot, location, draw->textures[slot], remaining))
        {
            return false;
        }
    }
    return true;
}
