/* Copyright (c) 2026 bhgv
 * EN: Decode one bounded full-canvas GIF frame as sub-blocks arrive.
 * RU: Декодировать один ограниченный кадр GIF полного размера по мере чтения блоков.
 */
#include "swf_image_internal.h"
#include <stdlib.h>
#include <string.h>

#define GIF_SCREEN_BYTES 13U    /* Signature and logical screen descriptor size. */
#define GIF_MAX_SIDE 2880U      /* Largest side in the shared bitmap decoder. */
#define GIF_PALETTE_FLAG 128U   /* Global or local color table flag. */
#define GIF_INTERLACE_FLAG 64U  /* Interlace flag in an image descriptor. */
#define GIF_TABLE_SIZE_MASK 7U  /* Encoded log of the palette entry count. */
#define GIF_IMAGE_MARKER 0x2cU  /* Introduces one image descriptor. */
#define GIF_EXTENSION_MARKER 0x21U /* Introduces an extension label and its sub-blocks. */
#define GIF_TRAILER_MARKER 0x3bU   /* Completes the entire GIF. */
#define GIF_GRAPHICS_CONTROL 0xf9U /* Label for transparency and disposal metadata. */
#define GIF_TRANSPARENT_FLAG 1U /* Graphics control transparency bit. */
#define GIF_OPAQUE_INDEX 256U   /* Sentinel outside all palette indices. */

#ifdef FVM_HAS_IMAGE_CODECS
#include "gif_lzw_stream.h"


/* EN: Track which bounded GIF record is expected next.
 * RU: Отслеживать следующую ожидаемую запись GIF. */
typedef enum GifPhase
{
    LogicalScreen,  /* Header and logical dimensions. */
    GlobalColors,   /* Optional screen palette. */
    RecordMarker,   /* Image, extension or trailer begins. */
    ExtensionData,  /* Length-prefixed extension sub-blocks. */
    LocalColors,    /* Optional image palette. */
    MinimumCode,    /* Advertised initial LZW width. */
    ImageData,      /* Pixel sub-blocks. */
    ImageReady      /* Final trailer validated. */
} GifPhase;


/* EN: Own an unpublished image, its frame cursor and the incremental LZW state.
 * RU: Владеть закрытым изображением, позицией кадра и состоянием LZW. */
struct FVM_SWFGifStream
{
    FVM_GifLzw lzw; /* Incremental dictionary and bit prefix. */
    unsigned char palette[256][3]; /* Active screen or local RGB entries. */
    unsigned char *pixels; /* Owned full-canvas RGBA. */
    size_t pixel_bytes; /* Charged size of the full canvas. */
    size_t size; /* Announced encoded extent. */
    size_t passed; /* Prefix supplied in the last successful feed. */
    size_t cursor; /* Next byte needed by the container parser. */
    size_t sub_block; /* Remaining data bytes in the open image block. */
    size_t written; /* Number of pixel indices emitted. */
    unsigned width; /* Logical screen width. */
    unsigned height; /* Logical screen height. */
    unsigned colors; /* Number of active palette entries. */
    unsigned transparent; /* Transparent index, or GIF_OPAQUE_INDEX. */
    unsigned x; /* Pixel column in the current output row. */
    unsigned y; /* Current output row. */
    unsigned pass; /* Current pass in GIF interlace order. */
    GifPhase phase; /* Next decoder operation. */
    int interlaced; /* Whether row placement follows the four GIF passes. */
    int graphics_control; /* First sub-block must be one graphics control record. */
    int seen; /* A complete frame has already been processed. */
};


/* EN: Read a little-endian GIF dimension or offset. RU: Прочитать размер или смещение GIF. */
static unsigned word(const unsigned char *bytes)
{
    return bytes[0] | ((unsigned)bytes[1] << 8);
}


/* EN: Return the optional color table's size from descriptor flags.
 * RU: Вернуть длину необязательной таблицы цветов по флагам записи. */
static unsigned entries(unsigned char flags)
{
    return flags & GIF_PALETTE_FLAG ? 2U << (flags & GIF_TABLE_SIZE_MASK) : 0;
}


/* EN: Allocate one private canvas after checking the logical dimensions.
 * RU: Выделить закрытый буфер после проверки размеров логического экрана. */
static FVM_Result screen(FVM_SWFGifStream *stream, const unsigned char *bytes, size_t budget)
{
    size_t extent;
    if (memcmp(bytes, "GIF87a", 6) && memcmp(bytes, "GIF89a", 6))
    {
        return FVM_INVALID_ARGUMENT;
    }
    stream->width = word(bytes + 6);
    stream->height = word(bytes + 8);
    if (!stream->width || !stream->height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (stream->width > GIF_MAX_SIDE || stream->height > GIF_MAX_SIDE)
    {
        return FVM_UNSUPPORTED;
    }
    extent = (size_t)stream->width * stream->height * 4U;
    if (extent > budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream->pixels = (unsigned char *)malloc(extent);
    if (!stream->pixels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream->pixel_bytes = extent;
    stream->colors = entries(bytes[10]);
    stream->cursor = GIF_SCREEN_BYTES;
    stream->phase = GlobalColors;
    return FVM_OK;
}


/* EN: Read an available record header. Only a single full-size image is allowed.
 * Leave a partial header unconsumed for the next feed.
 * RU: Прочитать доступный заголовок записи. Допускается один полный кадр.
 * Неполный заголовок оставить до следующей порции. */
static FVM_Result record(FVM_SWFGifStream *stream, const unsigned char *bytes, size_t count)
{
    if (bytes[0] == GIF_IMAGE_MARKER)
    {
        unsigned local;
        if (stream->seen)
        {
            return FVM_UNSUPPORTED;
        }
        if (count < 10)
        {
            return FVM_OK;
        }
        if (word(bytes + 1) || word(bytes + 3) || word(bytes + 5) != stream->width ||
            word(bytes + 7) != stream->height)
        {
            return FVM_UNSUPPORTED;
        }
        stream->interlaced = (bytes[9] & GIF_INTERLACE_FLAG) != 0;
        local = entries(bytes[9]);
        if (local)
        {
            stream->colors = local;
        }
        stream->cursor += 10;
        stream->phase = local ? LocalColors : MinimumCode;
        return FVM_OK;
    }
    if (bytes[0] == GIF_EXTENSION_MARKER)
    {
        if (count >= 2)
        {
            stream->graphics_control = bytes[1] == GIF_GRAPHICS_CONTROL;
            stream->phase = ExtensionData;
            stream->cursor += 2;
        }
        return FVM_OK;
    }
    if (bytes[0] == GIF_TRAILER_MARKER && stream->seen && stream->cursor + 1 == stream->size)
    {
        ++stream->cursor;
        stream->phase = ImageReady;
        return FVM_OK;
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Consume a complete extension block. Use the first graphics control
 * sub-block before the image for its transparent index.
 * RU: Прочитать полный блок расширения. Взять прозрачный индекс из первого
 * подблока управления графикой перед кадром. */
static FVM_Result extension(FVM_SWFGifStream *stream, const unsigned char *bytes, size_t count)
{
    const unsigned size = bytes[0];
    if (stream->graphics_control && size != 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (size >= count)
    {
        return FVM_OK;
    }
    if (stream->graphics_control && !stream->seen)
    {
        stream->transparent = bytes[1] & GIF_TRANSPARENT_FLAG ? bytes[4] : GIF_OPAQUE_INDEX;
    }
    stream->graphics_control = 0;
    stream->cursor += 1U + size;
    if (!size)
    {
        stream->phase = RecordMarker;
    }
    return FVM_OK;
}


/* EN: Place one palette index in the current row and advance in GIF row order.
 * RU: Записать индекс палитры в текущую строку и перейти в порядке строк GIF. */
static int gif_pixel(void *state, unsigned index)
{
    FVM_SWFGifStream *stream = (FVM_SWFGifStream *)state;
    unsigned char *dest;
    if (index >= stream->colors || stream->written == stream->pixel_bytes / 4U)
    {
        return 0;
    }
    dest = stream->pixels + ((size_t)stream->y * stream->width + stream->x) * 4U;
    if (index == stream->transparent)
    {
        memset(dest, 0, 4);
    }
    else
    {
        memcpy(dest, stream->palette[index], 3);
        dest[3] = 255U;
    }
    ++stream->written;
    if (++stream->x == stream->width)
    {
        static const unsigned starts[4] = {0, 4, 2, 1}; /* First row of each interlace pass. */
        static const unsigned steps[4] = {8, 8, 4, 2};  /* Interlace stride per pass. */
        stream->x = 0;
        stream->y += stream->interlaced ? steps[stream->pass] : 1U;
        while (stream->interlaced && stream->y >= stream->height && stream->pass < 3)
        {
            stream->y = starts[++stream->pass];
        }
    }
    return 1;
}


/* EN: Supply the available slice of one image sub-block to the LZW decoder.
 * RU: Передать доступную часть подблока изображения декодеру LZW. */
static FVM_Result data_block(FVM_SWFGifStream *stream, const unsigned char *bytes, size_t count)
{
    size_t used;
    if (!stream->sub_block)
    {
        stream->sub_block = *bytes++;
        ++stream->cursor;
        --count;
        if (!stream->sub_block)
        {
            if (!stream->lzw.ended || stream->written != stream->pixel_bytes / 4U)
            {
                return FVM_INVALID_ARGUMENT;
            }
            stream->seen = 1;
            stream->phase = RecordMarker;
            return FVM_OK;
        }
    }
    used = count < stream->sub_block ? count : stream->sub_block;
    if (!fvm_gif_lzw_feed(&stream->lzw, bytes, used, gif_pixel, stream))
    {
        return FVM_INVALID_ARGUMENT;
    }
    stream->sub_block -= used;
    stream->cursor += used;
    return FVM_OK;
}


/* EN: Advance the container from the current cursor or leave a partial record.
 * RU: Продвинуть контейнер с текущей позиции либо оставить неполную запись. */
static FVM_Result advance(FVM_SWFGifStream *stream, const unsigned char *bytes, size_t count, size_t budget)
{
    switch (stream->phase)
    {
    case LogicalScreen:
        return count >= GIF_SCREEN_BYTES ? screen(stream, bytes, budget) : FVM_OK;
    case GlobalColors:
    case LocalColors:
        if (count >= (size_t)stream->colors * 3U)
        {
            memcpy(stream->palette, bytes, (size_t)stream->colors * 3U);
            stream->cursor += (size_t)stream->colors * 3U;
            stream->phase = stream->phase == GlobalColors ? RecordMarker : MinimumCode;
        }
        return FVM_OK;
    case RecordMarker:
        return record(stream, bytes, count);
    case ExtensionData:
        return extension(stream, bytes, count);
    case MinimumCode:
        if (bytes[0] < 2 || bytes[0] > 8 || !stream->colors ||
            (stream->transparent != GIF_OPAQUE_INDEX && stream->transparent >= stream->colors))
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_gif_lzw_begin(&stream->lzw, bytes[0]);
        ++stream->cursor;
        stream->phase = ImageData;
        return FVM_OK;
    case ImageData:
        return data_block(stream, bytes, count);
    case ImageReady:
        break;
    }
    return FVM_INVALID_ARGUMENT;
}
#endif


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
FVM_Result fvm_swf_gif_stream_create(size_t size, FVM_SWFGifStream **out)
{
#ifdef FVM_HAS_IMAGE_CODECS
    FVM_SWFGifStream *stream;
#endif
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (size < GIF_SCREEN_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_HAS_IMAGE_CODECS
    stream = (FVM_SWFGifStream *)calloc(1, sizeof(*stream));
    if (!stream)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream->size = size;
    stream->transparent = GIF_OPAQUE_INDEX;
    *out = stream;
    return FVM_OK;
#else
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
FVM_Result fvm_swf_gif_stream_feed(FVM_SWFGifStream *stream, const unsigned char *prefix,
                                   size_t ready, size_t available_rgba)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (!stream || !prefix || ready <= stream->passed || ready > stream->size || stream->phase == ImageReady)
    {
        return FVM_INVALID_ARGUMENT;
    }
    while (stream->cursor < ready)
    {
        const size_t cursor = stream->cursor;
        const GifPhase phase = stream->phase;
        const FVM_Result result = advance(stream, prefix + cursor, ready - cursor, available_rgba);
        if (result != FVM_OK)
        {
            return result;
        }
        if (stream->cursor == cursor && stream->phase == phase)
        {
            break;
        }
    }
    stream->passed = ready;
    return ready == stream->size && stream->phase != ImageReady ? FVM_INVALID_ARGUMENT : FVM_OK;
#else
    (void)stream;
    (void)prefix;
    (void)ready;
    (void)available_rgba;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
size_t fvm_swf_gif_stream_bytes(const FVM_SWFGifStream *stream)
{
#ifdef FVM_HAS_IMAGE_CODECS
    return stream ? stream->pixel_bytes : 0;
#else
    (void)stream;
    return 0;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
const unsigned char *fvm_swf_gif_stream_pixels(const FVM_SWFGifStream *stream, unsigned *width, unsigned *height)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (stream && stream->phase == ImageReady)
    {
        *width = stream->width;
        *height = stream->height;
        return stream->pixels;
    }
#else
    (void)stream;
#endif
    *width = *height = 0;
    return NULL;
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
void fvm_swf_gif_stream_destroy(FVM_SWFGifStream *stream)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (stream)
    {
        free(stream->pixels);
        free(stream);
    }
#else
    (void)stream;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
FVM_Result fvm_swf_decode_gif(const unsigned char *bytes, size_t size, size_t limit,
    unsigned *width, unsigned *height, unsigned char **pixels)
{
    FVM_SWFGifStream *stream = NULL;
    FVM_Result result;
    if (!width || !height || !pixels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *width = *height = 0;
    *pixels = NULL;
    if (!bytes || size < GIF_SCREEN_BYTES || (memcmp(bytes, "GIF87a", 6) && memcmp(bytes, "GIF89a", 6)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_swf_gif_stream_create(size, &stream);
    if (result == FVM_OK)
    {
        result = fvm_swf_gif_stream_feed(stream, bytes, size, limit ? limit : (size_t)-1);
#ifdef FVM_HAS_IMAGE_CODECS
        if (result == FVM_OK)
        {
            *width = stream->width;
            *height = stream->height;
            *pixels = stream->pixels;
            stream->pixels = NULL;
        }
#endif
    }
    fvm_swf_gif_stream_destroy(stream);
    return result;
}
