/* Copyright (c) 2026 bhgv
 * EN: Bounded reference texel/mip interpolation using existing provider reads.
 * RU: Ограниченная интерполяция текселей/mip через существующее чтение провайдера.
 */
#include "graphics_streaming.h"
#include "graphics_half_private.h"
#include "flashvm/graphics_sampler.h"
#include <float.h>
#include <math.h>
#include <string.h>

#define SAMPLER_NEIGHBORS 2U /* Per axis / На ось. */
#define SAMPLER_QUAD_TEXELS 4U /* Four texels / Четыре текселя. */
#define SAMPLER_BYTE_MAX 255.0 /* RGBA8 normalization / Нормировка. */


/* EN: Borrow one checked texture payload and its provider for synchronous reads.
 * RU: Заимствовать проверенный ресурс и провайдера для синхронного чтения. */
typedef struct SampleSource
{
    FVM_GraphicsDevice *device; /* Owner device / Устройство владельца. */
    const DeviceBuffer *entry; /* Checked texture / Проверенная текстура. */
    FVM_GraphicsHandle handle; /* Token for mip layout / Токен разметки. */
} SampleSource;


/* EN: Detect NaN/Inf before coordinate arithmetic.
 * RU: Проверить NaN/Inf до координатной арифметики. */
static int finite_number(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX;
}


/* EN: Check complete copy-only selectors before any provider read.
 * RU: Проверить все селекторы до чтения провайдера. */
int fvm_graphics_sampler_valid(const FVM_GraphicsSamplerState *sampler)
{
    return sampler && sampler->struct_size == sizeof(*sampler) &&
        (unsigned int)sampler->address_u <= FVM_GRAPHICS_TEXTURE_REPEAT &&
        (unsigned int)sampler->address_v <= FVM_GRAPHICS_TEXTURE_REPEAT &&
        (unsigned int)sampler->filter <= FVM_GRAPHICS_TEXTURE_LINEAR &&
        (unsigned int)sampler->mip <= FVM_GRAPHICS_MIP_LINEAR;
}


/* EN/RU: Contract/Договор — graphics_sampler.h. */
FVM_API FVM_Result fvm_graphics_sampler_init(FVM_GraphicsSamplerState *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(out, 0, sizeof(*out));
    out->struct_size = sizeof(*out);
    return FVM_OK;
}


/* EN: Keep a coordinate within one period before scaling by texture dimensions.
 * RU: Ограничить координату одним периодом до умножения на размеры. */
static double normalized(double value, FVM_GraphicsTextureAddress address)
{
    if (address == FVM_GRAPHICS_TEXTURE_REPEAT)
    {
        return value - floor(value);
    }
    return value <= 0.0 ? 0.0 : value >= 1.0 ? 1.0 : value;
}


/* EN: Neighbor indices are bounded to [-1,size] by normalized().
 * Clamp at edges or wrap one neighbor, no arbitrary integer overflow.
 * RU: Индексы соседей в [-1,size] благодаря normalized().
 * Ограничить край или перенести соседа, без переполнения. */
static unsigned int address_index(int value, unsigned int size,
    FVM_GraphicsTextureAddress address)
{
    if (value < 0)
    {
        return address == FVM_GRAPHICS_TEXTURE_REPEAT ? size - 1U : 0U;
    }
    if ((unsigned int)value >= size)
    {
        return address == FVM_GRAPHICS_TEXTURE_REPEAT ? 0U : size - 1U;
    }
    return (unsigned int)value;
}


/* EN: Read one finite half texel or legacy raw byte components. The caller
 * preserves byte normalization after interpolation for exact legacy rounding.
 * RU: Прочитать один конечный half-тексель или обычные байтовые компоненты.
 * Нормировка байтов остаётся после интерполяции для прежнего округления. */
static FVM_Result texel(const SampleSource *source,const FVM_GraphicsTextureLevel *span,
    unsigned int x,unsigned int y,double *out)
{
    const int half = source->entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F;
    const unsigned int bytes = half ? FVM_GRAPHICS_RGBA16F_BYTES : FVM_GRAPHICS_SAMPLE_COMPONENTS;
    const size_t offset = span->offset + ((size_t)y * span->width + x) * bytes;
    unsigned char raw[FVM_GRAPHICS_RGBA16F_BYTES];
    unsigned int lane;
    FVM_Result status = source->device->geometry.buffer_read(source->device->state,
        source->entry->native,offset,raw,bytes);
    if (status != FVM_OK)
    {
        return status;
    }
    if (half)
    {
        return fvm_graphics_half_texel(raw,out);
    }
    for (lane = 0; lane < FVM_GRAPHICS_SAMPLE_COMPONENTS; ++lane)
    {
        out[lane] = raw[lane];
    }
    return FVM_OK;
}


/* EN: Sample one mip with texel-center bilinear weights or nearest lookup.
 * All reads use scratch; caller publishes only after all levels succeed.
 * RU: Выборка уровня по центрам текселей или ближайшему индексу.
 * Все чтения в scratch; публикация только после успеха всех уровней. */
static FVM_Result sample_level(const SampleSource *source, unsigned int face, unsigned int level,
    double u, double v, const FVM_GraphicsSamplerState *sampler, double *out)
{
    FVM_GraphicsTextureLevel span;
    unsigned int xs[SAMPLER_NEIGHBORS];
    unsigned int ys[SAMPLER_NEIGHBORS];
    double rgba[SAMPLER_QUAD_TEXELS][FVM_GRAPHICS_SAMPLE_COMPONENTS];
    const double normalization = source->entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F ? 1.0 : SAMPLER_BYTE_MAX;
    unsigned int lane;
    FVM_Result result;
    double px;
    double py;
    span.struct_size = sizeof(span);
    result = fvm_graphics_texture_level(source->device, source->handle, face, level, &span);
    if (result != FVM_OK)
    {
        return result;
    }
    px = normalized(u, sampler->address_u) * span.width;
    py = normalized(v, sampler->address_v) * span.height;
    if (sampler->filter == FVM_GRAPHICS_TEXTURE_NEAREST)
    {
        xs[0] = address_index((int)floor(px), span.width, sampler->address_u);
        ys[0] = address_index((int)floor(py), span.height, sampler->address_v);
        result = texel(source, &span, xs[0], ys[0], rgba[0]);
        if (result == FVM_OK)
        {
            for (lane = 0; lane < FVM_GRAPHICS_SAMPLE_COMPONENTS; ++lane)
            {
                out[lane] = rgba[0][lane] / normalization;
            }
        }
        return result;
    }
    px -= 0.5;
    py -= 0.5;
    {
        const int left = (int)floor(px);
        const int top = (int)floor(py);
        unsigned int row;
        unsigned int col;
        const double fx = px - left;
        const double fy = py - top;
        xs[0] = address_index(left, span.width, sampler->address_u);
        xs[1] = address_index(left + 1, span.width, sampler->address_u);
        ys[0] = address_index(top, span.height, sampler->address_v);
        ys[1] = address_index(top + 1, span.height, sampler->address_v);
        for (row = 0; row < SAMPLER_NEIGHBORS; ++row)
        {
            for (col = 0; col < SAMPLER_NEIGHBORS; ++col)
            {
                result = texel(source, &span, xs[col], ys[row], rgba[row * SAMPLER_NEIGHBORS + col]);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
        for (lane = 0; lane < FVM_GRAPHICS_SAMPLE_COMPONENTS; ++lane)
        {
            const double a = rgba[0][lane] * (1.0 - fx) + rgba[1][lane] * fx;
            const double b = rgba[2][lane] * (1.0 - fx) + rgba[3][lane] * fx;
            out[lane] = (a * (1.0 - fy) + b * fy) / normalization;
        }
    }
    return FVM_OK;
}


/* EN: Validate a same-device texture and read capability before first read.
 * RU: Проверить текстуру своего устройства и наличие чтения до первого вызова. */
static FVM_Result source_for(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, SampleSource *out)
{
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, texture);
    if (!entry || !entry->native || !entry->texture.faces || face >= entry->texture.faces)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_graphics_streaming_ready(entry))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    out->device = device;
    out->entry = entry;
    out->handle = texture;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_sampler.h. */
FVM_API FVM_Result fvm_graphics_texture_sample_face(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, double u, double v, double lod,
    const FVM_GraphicsSamplerState *sampler, float out[FVM_GRAPHICS_SAMPLE_COMPONENTS])
{
    SampleSource source;
    unsigned int level;
    unsigned int second;
    unsigned int lane;
    double fraction = 0.0;
    double a[FVM_GRAPHICS_SAMPLE_COMPONENTS];
    double b[FVM_GRAPHICS_SAMPLE_COMPONENTS];
    FVM_Result result;
    if (!out || !fvm_graphics_sampler_valid(sampler) || !finite_number(u) || !finite_number(v) || !finite_number(lod))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = source_for(device, texture, face, &source);
    if (result != FVM_OK)
    {
        return result;
    }
    if (source.entry->rectangle && (sampler->address_u != FVM_GRAPHICS_TEXTURE_CLAMP ||
        sampler->address_v != FVM_GRAPHICS_TEXTURE_CLAMP || sampler->mip != FVM_GRAPHICS_MIP_NONE))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (source.entry->streaming_level)
    {
        fvm_graphics_streaming_levels(source.entry, sampler->mip, lod, &level, &second, &fraction);
    }
    else if (sampler->mip == FVM_GRAPHICS_MIP_NONE || lod <= 0.0)
    {
        level = 0;
    }
    else if (lod >= (double)(source.entry->texture.levels - 1U))
    {
        level = source.entry->texture.levels - 1U;
    }
    else if (sampler->mip == FVM_GRAPHICS_MIP_NEAREST)
    {
        level = (unsigned int)floor(lod + 0.5);
    }
    else
    {
        level = (unsigned int)floor(lod);
        fraction = lod - level;
    }
    if (!source.entry->streaming_level)
    {
        second = level + 1U;
    }
    result = sample_level(&source, face, level, u, v, sampler, a);
    if (result != FVM_OK)
    {
        return result;
    }
    if (fraction > 0.0)
    {
        result = sample_level(&source, face, second, u, v, sampler, b);
        if (result != FVM_OK)
        {
            return result;
        }
        for (lane = 0; lane < FVM_GRAPHICS_SAMPLE_COMPONENTS; ++lane)
        {
            a[lane] = a[lane] * (1.0 - fraction) + b[lane] * fraction;
        }
    }
    for (lane = 0; lane < FVM_GRAPHICS_SAMPLE_COMPONENTS; ++lane)
    {
        out[lane] = (float)a[lane];
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_sampler.h. */
FVM_API FVM_Result fvm_graphics_texture_sample_cube(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, double x, double y, double z, double lod,
    const FVM_GraphicsSamplerState *sampler, float out[FVM_GRAPHICS_SAMPLE_COMPONENTS])
{
    FVM_GraphicsTextureInfo info;
    double ax;
    double ay;
    double az;
    double u;
    double v;
    unsigned int face;
    if (!out || !fvm_graphics_sampler_valid(sampler) || sampler->address_u != FVM_GRAPHICS_TEXTURE_CLAMP ||
        sampler->address_v != FVM_GRAPHICS_TEXTURE_CLAMP || !finite_number(x) ||
        !finite_number(y) || !finite_number(z) || !finite_number(lod))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ax = fabs(x);
    ay = fabs(y);
    az = fabs(z);
    if (ax == 0.0 && ay == 0.0 && az == 0.0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    info.struct_size = sizeof(info);
    if (fvm_graphics_texture_info(device, texture, &info) != FVM_OK || info.faces != FVM_GRAPHICS_TEXTURE_CUBE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (ax >= ay && ax >= az)
    {
        face = x > 0.0 ? FVM_GRAPHICS_CUBE_POSITIVE_X : FVM_GRAPHICS_CUBE_NEGATIVE_X; /* +X/-X / Грани X. */
        u = (x > 0.0 ? -z : z) / ax;
        v = -y / ax;
    }
    else if (ay >= az)
    {
        face = y > 0.0 ? FVM_GRAPHICS_CUBE_POSITIVE_Y : FVM_GRAPHICS_CUBE_NEGATIVE_Y; /* +Y/-Y / Грани Y. */
        u = x / ay;
        v = (y > 0.0 ? z : -z) / ay;
    }
    else
    {
        face = z > 0.0 ? FVM_GRAPHICS_CUBE_POSITIVE_Z : FVM_GRAPHICS_CUBE_NEGATIVE_Z; /* +Z/-Z / Грани Z. */
        u = (z > 0.0 ? x : -x) / az;
        v = -y / az;
    }
    return fvm_graphics_texture_sample_face(device, texture, face,
        (u + 1.0) * 0.5, (v + 1.0) * 0.5, lod, sampler, out);
}
