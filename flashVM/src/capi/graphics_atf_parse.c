/* Copyright (c) 2026 bhgv
 * EN: Legacy and versioned ATF framing, bounded face/mip plan, no platform image decoding.
 * RU: Разметка старого и версионного ATF, ограниченный план граней/mip без декодирования.
 */
#include "graphics_atf_private.h"

#define ATF_HEADER_BYTES 10U /* Signature, length, format and dimensions / Заголовок. */
#define ATF_PREFIX_BYTES 6U /* Excluded from legacy declared length / Вне длины. */
#define ATF_LENGTH_BYTES 3U /* Legacy block length / Старая длина. */
#define ATF_EXT_PREFIX_BYTES 12U /* Extended declared body start / Начало тела. */
#define ATF_EXT_HEADER_BYTES 16U /* Extended header size / Размер заголовка. */
#define ATF_EXT_LENGTH_BYTES 4U /* Extended BE range length / Длина BE. */
#define ATF_VERSION_2 2U /* Three-platform extended header / Три варианта. */
#define ATF_VERSION_3 3U /* Adds ETC2 slot / Добавляет ETC2. */
#define ATF_EMPTY_MIPS 1U /* Base-only hint / Признак только базы. */
#define ATF_ETC2_SLOT 3U /* ETC2 range index / Индекс ETC2. */
#define ATF_CUBE_FLAG 128U /* Cubemap bit / Бит куба. */
#define ATF_FORMAT_MASK 127U /* Remaining format bits / Биты формата. */
#define ATF_MAX_EXPONENT 11U /* Baseline 2048 / Базовый предел 2048. */
#define ATF_ETC_SLOT 2U /* ETC range index / Индекс ETC. */
#define ATF_PVRTC_SLOT 1U /* PVRTC range index / Индекс PVRTC. */


/* EN: Read n validated BE bytes (3 or 4) at p as unsigned size.
 * RU: Прочитать n проверенных байтов BE (3 или 4) из p как размер. */
static size_t read_length(const unsigned char *p, unsigned int n)
{
    size_t r = 0;
    unsigned int i;
    for (i = 0; i < n; ++i)
    {
        r = (r << 8U) | p[i];
    }
    return r;
}


/* EN: Wire header information separate from public layout; no owned memory.
 * RU: Данные заголовка отдельно от публичной разметки; без владения. */
typedef struct AtfHeader
{
    size_t end; /* Exact declared prefix / Точный префикс. */
    size_t pos; /* First data range / Начало диапазонов. */
    unsigned int length_bytes; /* Per-range size field / Размер поля длины. */
    unsigned int slots; /* Platform ranges per level / Варианты уровня. */
    unsigned int declared_levels; /* Includes empty tail / С пустым хвостом. */
} AtfHeader;


/* EN: Validate signature and declared sizes before reading fields; publish
 * framing into h and logical layout into info (private until success).
 * Accept old or evidence-backed v2/v3 2D, including explicit base/mip prefix
 * hints whose omitted levels must contain zero lengths.
 * RU: Проверить сигнатуру и длины до чтения полей; записать разметку в h
 * и логические поля info (приватны до успеха). Старый формат либо v2/v3 2D,
 * с признаком префикса mip и нулевыми длинами пропущенных уровней. */
static FVM_Result read_header(const unsigned char *data, size_t available,
    AtfHeader *h, FVM_GraphicsAtfInfo *info)
{
    FVM_GraphicsTextureInfo layout;
    size_t prefix = ATF_PREFIX_BYTES;
    size_t body;
    unsigned int flags = 0;
    unsigned int format;
    h->length_bytes = ATF_LENGTH_BYTES;
    h->slots = ATF_PLATFORM_COUNT;
    if (!data || available < ATF_HEADER_BYTES ||
        data[0] != 'A' || data[1] != 'T' || data[2] != 'F')
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (data[6] == FVM_GRAPHICS_ATF_VERSION_MARKER)
    {
        if (available < ATF_EXT_HEADER_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (data[3] || data[4] || (data[7] != ATF_VERSION_2 && data[7] != ATF_VERSION_3))
        {
            return FVM_UNSUPPORTED;
        }
        prefix = ATF_EXT_PREFIX_BYTES;
        h->length_bytes = ATF_EXT_LENGTH_BYTES;
        flags = data[5];
        if (data[7] == ATF_VERSION_3)
        {
            h->slots = ATF_ETC2_SLOT + 1U;
        }
        /* EN: New cube face order not independently established.
         * RU: Порядок граней нового формата пока не подтверждён независимо. */
        if (data[prefix] & ATF_CUBE_FLAG)
        {
            return FVM_UNSUPPORTED;
        }
    }
    h->pos = prefix + 4U;
    body = read_length(data + prefix - h->length_bytes, h->length_bytes);
    if (body < 4U || body > available - prefix)
    {
        return FVM_INVALID_ARGUMENT;
    }
    h->end = prefix + body;
    format = data[prefix] & ATF_FORMAT_MASK;
    if (format != FVM_GRAPHICS_ATF_RAW_DXT1 && format != FVM_GRAPHICS_ATF_RAW_DXT5)
    {
        return FVM_UNSUPPORTED;
    }
    h->declared_levels = data[prefix + 3U];
    if (data[prefix + 1U] > ATF_MAX_EXPONENT || data[prefix + 2U] > ATF_MAX_EXPONENT ||
        !h->declared_levels || h->declared_levels > FVM_GRAPHICS_ATF_MAX_LEVELS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    info->struct_size = sizeof(*info);
    info->encoded_bytes = h->end;
    info->width = 1U << data[prefix + 1U];
    info->height = 1U << data[prefix + 2U];
    info->faces = data[prefix] & ATF_CUBE_FLAG ? FVM_GRAPHICS_TEXTURE_CUBE : FVM_GRAPHICS_TEXTURE_2D;
    info->levels = h->declared_levels;
    info->format = (FVM_GraphicsAtfFormat)format;
    layout.struct_size = sizeof(layout);
    if (fvm_graphics_texture_layout(info->width, info->height, info->faces,
            h->declared_levels, &layout) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (flags)
    {
        info->levels = (flags & ATF_EMPTY_MIPS) ? 1U : flags >> 1U;
        if (!info->levels || info->levels > h->declared_levels ||
            fvm_graphics_texture_layout(info->width, info->height, info->faces,
                info->levels, &layout) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    info->rgba_bytes = layout.bytes;
    return FVM_OK;
}


/* EN: Logical block count for power-of-two dimensions, including tiny mips.
 * RU: Число блоков для степени двойки, включая малые mip. */
static size_t blocks(unsigned int w, unsigned int h)
{
    return ((w + ATF_BLOCK_SIDE - 1U) / ATF_BLOCK_SIDE) *
        (size_t)((h + ATF_BLOCK_SIDE - 1U) / ATF_BLOCK_SIDE);
}


/* EN: Validate three or four platform ranges; retain available DXT, PVRTC,
 * ETC1 and ETC2 pointers. Zero length means no level for that platform.
 * Pixel decoding follows selection and budget checks.
 * RU: Проверить три/четыре диапазона, сохранить указатели DXT, PVRTC, ETC1 и ETC2. Нулевая длина
 * означает отсутствие уровня у платформы. Декодирование
 * выполняется только после выбора представления и проверки бюджета. */
static FVM_Result mip(const unsigned char *data, const AtfHeader *h, size_t *pos,
    FVM_GraphicsAtfFormat format, FvmAtfLevel *span, int *missing_dxt, int *missing_etc,
    int *missing_pvrtc, int *missing_etc2, int empty)
{
    unsigned int platform;
    size_t n = blocks(span->width, span->height);
    size_t sizes[ATF_ETC2_SLOT + 1U];
    unsigned int pw = span->width < ATF_PVRTC_MIN_SIDE ? ATF_PVRTC_MIN_SIDE : span->width;
    unsigned int ph = span->height < ATF_PVRTC_MIN_SIDE ? ATF_PVRTC_MIN_SIDE : span->height;
    sizes[0] = n * (format == FVM_GRAPHICS_ATF_RAW_DXT5 ? ATF_BC3_BYTES : ATF_BC1_BYTES);
    sizes[1] = blocks(pw, ph) * ATF_PVRTC_WORD_BYTES;
    sizes[2] = sizes[0]; /* ETC1 or dual ETC1 / ETC1 или двойной ETC1. */
    sizes[ATF_ETC2_SLOT] = sizes[0]; /* ETC2 RGB or RGBA8 / ETC2 RGB или RGBA8. */
    for (platform = 0; platform < h->slots; ++platform)
    {
        size_t bytes;
        if (h->end - *pos < h->length_bytes)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bytes = read_length(data + *pos, h->length_bytes);
        *pos += h->length_bytes;
        if (bytes > h->end - *pos || (bytes && bytes != sizes[platform]))
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* EN: A hinted empty mip tail cannot hide nonzero data.
         * RU: Объявленный пустой хвост не может скрывать данные. */
        if (empty)
        {
            if (bytes)
            {
                return FVM_UNSUPPORTED;
            }
            continue;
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
        else if (platform == ATF_ETC2_SLOT)
        {
            span->etc2 = bytes ? data + *pos : NULL;
            if (!bytes)
            {
                *missing_etc2 = 1;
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
    AtfHeader header;
    FVM_Result status = read_header(data, available, &header, &plan->info);
    size_t pos;
    unsigned int face;
    int missing_dxt = 0;
    int missing_etc = 0;
    int missing_pvrtc = 0;
    int missing_etc2;
    if (status != FVM_OK)
    {
        return status;
    }
    pos = header.pos;
    missing_etc2 = header.slots <= ATF_ETC2_SLOT;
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
        for (level = 0; level < header.declared_levels; ++level)
        {
            FvmAtfLevel *span = &plan->spans[target][level];
            FVM_Result result;
            span->width = w;
            span->height = h;
            result = mip(data, &header, &pos, plan->info.format, span, &missing_dxt, &missing_etc,
                &missing_pvrtc, &missing_etc2, level >= plan->info.levels);
            if (result != FVM_OK)
            {
                return result;
            }
            w = w > 1U ? w / 2U : 1U;
            h = h > 1U ? h / 2U : 1U;
        }
    }
    if (pos != header.end)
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
    if (!missing_etc2)
    {
        plan->codec = ATF_CODEC_ETC2;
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
