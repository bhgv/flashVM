/* Copyright (c) 2026 bhgv
 * EN: Legacy ATF framing, bounded face/mip plan, no platform image decoding.
 * RU: Разметка старого ATF, ограниченный план граней/mip без декодирования.
 */
#include "graphics_atf_private.h"

#define ATF_HEADER_BYTES 10U /* Signature, length, format and dimensions / Заголовок. */
#define ATF_PREFIX_BYTES 6U /* Excluded from legacy declared length / Вне длины. */
#define ATF_LENGTH_BYTES 3U /* Big-endian block length / Длина BE. */
#define ATF_CUBE_FLAG 128U /* Cubemap bit / Бит куба. */
#define ATF_FORMAT_MASK 127U /* Remaining format bits / Биты формата. */
#define ATF_VERSION_MARKER 255U /* Extended version marker / Маркер новой версии. */
#define ATF_MAX_EXPONENT 11U /* Baseline 2048 / Базовый предел 2048. */
#define ATF_ETC_SLOT 2U /* ETC range index / Индекс ETC. */
#define ATF_PVRTC_SLOT 1U /* PVRTC range index / Индекс PVRTC. */


/* EN: Read three validated bytes as unsigned big-endian size.
 * RU: Прочитать три проверенных байта беззнаковой длины BE. */
static size_t length24(const unsigned char *p)
{
    return ((size_t)p[0] << 16U) | ((size_t)p[1] << 8U) | p[2];
}


/* EN: Logical block count for power-of-two dimensions, including tiny mips.
 * RU: Число блоков для степени двойки, включая малые mip. */
static size_t blocks(unsigned int w, unsigned int h)
{
    return ((w + ATF_BLOCK_SIDE - 1U) / ATF_BLOCK_SIDE) *
        (size_t)((h + ATF_BLOCK_SIDE - 1U) / ATF_BLOCK_SIDE);
}


/* EN: Validate the three platform ranges; keep pointers for available
 * DXT, PVRTC and ETC. Zero length means this platform has no level. Pixel decoding is performed only after selection and budget checks.
 * RU: Проверить три диапазона, сохранить указатели DXT, PVRTC и ETC. Нулевая длина
 * означает отсутствие уровня у платформы. Декодирование
 * выполняется только после выбора представления и проверки бюджета. */
static FVM_Result mip(const unsigned char *data, size_t end, size_t *pos,
    FVM_GraphicsAtfFormat format, FvmAtfLevel *span, int *missing_dxt, int *missing_etc,
    int *missing_pvrtc)
{
    unsigned int platform;
    size_t n = blocks(span->width, span->height);
    size_t sizes[ATF_PLATFORM_COUNT];
    unsigned int pw = span->width < ATF_PVRTC_MIN_SIDE ? ATF_PVRTC_MIN_SIDE : span->width;
    unsigned int ph = span->height < ATF_PVRTC_MIN_SIDE ? ATF_PVRTC_MIN_SIDE : span->height;
    sizes[0] = n * (format == FVM_GRAPHICS_ATF_RAW_DXT5 ? ATF_BC3_BYTES : ATF_BC1_BYTES);
    sizes[1] = blocks(pw, ph) * ATF_PVRTC_WORD_BYTES;
    sizes[2] = sizes[0]; /* ETC1 or dual ETC1 / ETC1 или двойной ETC1. */
    for (platform = 0; platform < ATF_PLATFORM_COUNT; ++platform)
    {
        size_t bytes;
        if (end - *pos < ATF_LENGTH_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bytes = length24(data + *pos);
        *pos += ATF_LENGTH_BYTES;
        if (bytes > end - *pos || (bytes && bytes != sizes[platform]))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!platform)
        {
            span->data = bytes ? data + *pos : NULL;
            if (!bytes)
            {
                *missing_dxt = 1;
            }
        }
        else if (platform == ATF_PVRTC_SLOT)
        {
            span->pvrtc = bytes ? data + *pos : NULL;
            if (!bytes)
            {
                *missing_pvrtc = 1;
            }
        }
        else if (platform == ATF_ETC_SLOT)
        {
            span->etc = bytes ? data + *pos : NULL;
            if (!bytes)
            {
                *missing_etc = 1;
            }
        }
        *pos += bytes;
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf_private.h. */
FVM_Result fvm_atf_plan(const void *input, size_t available, FvmAtfPlan *plan)
{
    const unsigned char *data = (const unsigned char *)input;
    FVM_GraphicsTextureInfo layout;
    size_t end;
    size_t pos = ATF_HEADER_BYTES;
    unsigned int face;
    unsigned int format;
    int missing_dxt = 0;
    int missing_etc = 0;
    int missing_pvrtc = 0;
    if (!data || available < ATF_HEADER_BYTES || data[0] != 'A' || data[1] != 'T' || data[2] != 'F')
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (data[6] == ATF_VERSION_MARKER)
    {
        return FVM_UNSUPPORTED;
    }
    end = length24(data + 3U) + ATF_PREFIX_BYTES;
    if (end < ATF_HEADER_BYTES || end > available)
    {
        return FVM_INVALID_ARGUMENT;
    }
    format = data[6] & ATF_FORMAT_MASK;
    if (format != FVM_GRAPHICS_ATF_RAW_DXT1 && format != FVM_GRAPHICS_ATF_RAW_DXT5)
    {
        return FVM_UNSUPPORTED;
    }
    if (data[7] > ATF_MAX_EXPONENT || data[8] > ATF_MAX_EXPONENT || !data[9] ||
        data[9] > FVM_GRAPHICS_ATF_MAX_LEVELS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    plan->info.struct_size = sizeof(plan->info);
    plan->info.encoded_bytes = end;
    plan->info.width = 1U << data[7];
    plan->info.height = 1U << data[8];
    plan->info.faces = data[6] & ATF_CUBE_FLAG ? FVM_GRAPHICS_TEXTURE_CUBE : FVM_GRAPHICS_TEXTURE_2D;
    plan->info.levels = data[9];
    plan->info.format = (FVM_GraphicsAtfFormat)format;
    layout.struct_size = sizeof(layout);
    if (fvm_graphics_texture_layout(plan->info.width, plan->info.height, plan->info.faces,
            plan->info.levels, &layout) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    plan->info.rgba_bytes = layout.bytes;
    for (face = 0; face < plan->info.faces; ++face)
    {
        unsigned int w = plan->info.width;
        unsigned int h = plan->info.height;
        unsigned int level;
        /* EN: Legacy DDS conversion orders negative then positive on each
         * axis. Common FlashVM texture faces use positive then negative.
         * RU: Старый конвертер DDS пишет минус затем плюс каждой оси;
         * общие грани FlashVM используют плюс затем минус. */
        const unsigned int target = plan->info.faces == FVM_GRAPHICS_TEXTURE_CUBE ? face ^ 1U : 0U;
        for (level = 0; level < plan->info.levels; ++level)
        {
            FvmAtfLevel *span = &plan->spans[target][level];
            FVM_Result result;
            span->width = w;
            span->height = h;
            result = mip(data, end, &pos, plan->info.format, span, &missing_dxt, &missing_etc, &missing_pvrtc);
            if (result != FVM_OK)
            {
                return result;
            }
            w = w > 1U ? w / 2U : 1U;
            h = h > 1U ? h / 2U : 1U;
        }
    }
    if (pos != end)
    {
        return FVM_INVALID_ARGUMENT;
    }
    plan->codec = ATF_CODEC_DXT;
    if (!missing_dxt)
    {
        return FVM_OK;
    }
    /* EN: Select one complete representation, never mixed platform mips.
     * Tag 5 has two full ETC1 planes, RGB followed by alpha.
     * RU: Выбирать единое полное представление, не смешивать mip платформ.
     * В теге 5 две полные плоскости ETC1: RGB, затем альфа. */
    if (!missing_etc)
    {
        plan->codec = ATF_CODEC_ETC;
        return FVM_OK;
    }
    if (!missing_pvrtc)
    {
        plan->codec = ATF_CODEC_PVRTC;
        return FVM_OK;
    }
    return FVM_UNSUPPORTED;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API FVM_Result fvm_graphics_atf_probe(const void *data, size_t available_bytes,
    FVM_GraphicsAtfInfo *out)
{
    FvmAtfPlan plan;
    FVM_Result result;
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_atf_plan(data, available_bytes, &plan);
    if (result == FVM_OK)
    {
        *out = plan.info;
    }
    return result;
}
