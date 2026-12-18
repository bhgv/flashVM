/* Copyright (c) 2026 bhgv
 * EN: Decode exact-size PNG input progressively into bounded straight RGBA.
 * RU: Декодировать PNG известного размера порциями в ограниченный буфер RGBA.
 */
#include "swf_image_internal.h"
#include <stdlib.h>
#include <string.h>

#define PNG_SIGNATURE_SIZE 8U /* Encoded PNG signature width. */
#define PNG_HEADER_SIZE 33U  /* Minimum extent through IHDR's CRC. */
#define PNG_MAX_SIDE 2880U   /* Shared BitmapData dimension limit for this codec. */

#ifdef FVM_HAS_IMAGE_CODECS
#include <setjmp.h>
#include "png.h"


/* EN: Own the C-only recovery state and unpublished decoder output.
 * RU: Владеть состоянием восстановления C и неопубликованным результатом. */
struct FVM_SWFPngStream
{
    png_structp native;     /* Read-side libpng state. */
    png_infop info;         /* Metadata owned by native. */
    jmp_buf jump;           /* Recovery point within create or feed. */
    FVM_Result result;      /* Malformed input or the last allocation error. */
    unsigned char *pixels;  /* Owned, zero-initialized storage for combined rows. */
    size_t size;            /* Announced size of the encoded file. */
    size_t fed;             /* Prefix processed by libpng. */
    size_t chunk;           /* Offset of the next PNG chunk header. */
    size_t limit;           /* Available pixel budget on the current feed. */
    size_t pixel_bytes;     /* Number of bytes owned by pixels. */
    unsigned width;         /* IHDR width when decoded. */
    unsigned height;        /* IHDR height when decoded. */
    int has_alpha;          /* The source encodes alpha or a tRNS chunk. */
    int decoded;            /* Libpng delivered the end-of-image callback. */
};


/* EN: Read an unaligned big-endian PNG word. RU: Прочитать слово PNG в порядке big-endian. */
static unsigned long word(const unsigned char *p)
{
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | p[3];
}


/* EN: Validate newly available chunk headers in prefix. Native decoding checks
 * CRCs. Only a zero-sized IEND at the announced end can finish the container.
 * RU: Проверить новые заголовки в prefix. CRC проверяет декодер.
 * Контейнер завершает пустой IEND ровно на объявленной границе. */
static FVM_Result chunks(FVM_SWFPngStream *stream, const unsigned char *prefix, size_t ready)
{
    while (stream->chunk < ready && ready - stream->chunk >= 8)
    {
        const size_t at = stream->chunk;
        const unsigned char *type = prefix + at + 4;
        const unsigned long length = word(prefix + at);
        if (stream->size - at < 12 || length > stream->size - at - 12)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!memcmp(type, "acTL", 4) || !memcmp(type, "fcTL", 4) || !memcmp(type, "fdAT", 4))
        {
            return FVM_UNSUPPORTED;
        }
        stream->chunk += (size_t)length + 12;
        if (!memcmp(type, "IEND", 4))
        {
            return !length && stream->chunk == stream->size ? FVM_OK : FVM_INVALID_ARGUMENT;
        }
        if (stream->size - stream->chunk < 12)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN: Allocate native storage and remember allocation failure before libpng reports it.
 * RU: Выделить память и запомнить ошибку до её обработки в libpng. */
static png_voidp allocate(png_structp png, png_alloc_size_t size)
{
    FVM_SWFPngStream *stream = (FVM_SWFPngStream *)png_get_mem_ptr(png);
    void *memory = malloc((size_t)size);
    if (!memory)
    {
        stream->result = FVM_OUT_OF_MEMORY;
    }
    return memory;
}


/* EN: Release memory through the matching allocator. RU: Освободить память парным аллокатором. */
static void deallocate(png_structp png, png_voidp memory)
{
    (void)png;
    free(memory);
}


/* EN: Return to the active C error boundary. RU: Вернуться к активной точке восстановления C. */
static void failure(png_structp png, png_const_charp message)
{
    FVM_SWFPngStream *stream = (FVM_SWFPngStream *)png_get_error_ptr(png);
    (void)message;
    longjmp(stream->jump, 1);
}


/* EN: Normalize PNG color and interlacing before allocating bounded RGBA rows.
 * RU: Привести цвет и чересстрочность PNG к формату RGBA до выделения строк. */
static void image_info(png_structp png, png_infop info)
{
    FVM_SWFPngStream *stream = (FVM_SWFPngStream *)png_get_progressive_ptr(png);
    const int type = png_get_color_type(png, info);
    const int depth = png_get_bit_depth(png, info);
    const int transparency = png_get_valid(png, info, PNG_INFO_tRNS) != 0;
    const unsigned width = (unsigned)png_get_image_width(png, info);
    const unsigned height = (unsigned)png_get_image_height(png, info);
    const size_t size = (size_t)width * height * 4;
    if (size > stream->limit)
    {
        stream->result = FVM_OUT_OF_MEMORY;
        png_error(png, "FlashVM PNG pixel budget exceeded");
    }
    if (depth == 16)
    {
        png_set_strip_16(png);
    }
    if (type == PNG_COLOR_TYPE_PALETTE)
    {
        png_set_palette_to_rgb(png);
    }
    if (type == PNG_COLOR_TYPE_GRAY && depth < 8)
    {
        png_set_expand_gray_1_2_4_to_8(png);
    }
    stream->has_alpha = transparency || (type & PNG_COLOR_MASK_ALPHA) != 0;
    if (transparency)
    {
        png_set_tRNS_to_alpha(png);
    }
    else if (!(type & PNG_COLOR_MASK_ALPHA))
    {
        png_set_filler(png, 255, PNG_FILLER_AFTER);
    }
    if (type == PNG_COLOR_TYPE_GRAY || type == PNG_COLOR_TYPE_GRAY_ALPHA)
    {
        png_set_gray_to_rgb(png);
    }
    (void)png_set_interlace_handling(png);
    png_read_update_info(png, info);
    if (png_get_rowbytes(png, info) != (png_size_t)width * 4 || png_get_channels(png, info) != 4)
    {
        png_error(png, "Unsupported FlashVM PNG row layout");
    }
    stream->pixels = (unsigned char *)calloc(size, 1);
    if (!stream->pixels)
    {
        stream->result = FVM_OUT_OF_MEMORY;
        png_error(png, "Cannot allocate FlashVM PNG pixels");
    }
    stream->pixel_bytes = size;
    stream->width = width;
    stream->height = height;
}


/* EN: Combine a decoded row or an interlace pass into its destination row.
 * RU: Добавить декодированную строку или проход чересстрочности в итоговую строку. */
static void image_row(png_structp png, png_bytep row, png_uint_32 index, int pass)
{
    FVM_SWFPngStream *stream = (FVM_SWFPngStream *)png_get_progressive_ptr(png);
    (void)pass;
    if (index >= stream->height)
    {
        png_error(png, "FlashVM PNG row outside canvas");
    }
    png_progressive_combine_row(png, stream->pixels + (size_t)index * stream->width * 4, row);
}


/* EN: Mark completion after libpng validates the terminating chunk.
 * RU: Отметить завершение после проверки последнего блока в libpng. */
static void image_end(png_structp png, png_infop info)
{
    FVM_SWFPngStream *stream = (FVM_SWFPngStream *)png_get_progressive_ptr(png);
    (void)info;
    stream->decoded = 1;
}


/* EN: Check the fixed PNG header before sending it to the native decoder.
 * RU: Проверить фиксированный заголовок PNG перед передачей декодеру. */
static FVM_Result check_header(const unsigned char *prefix, size_t ready)
{
    if (ready >= PNG_SIGNATURE_SIZE && memcmp(prefix, "\211PNG\r\n\032\n", PNG_SIGNATURE_SIZE))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (ready >= 24)
    {
        if (word(prefix + 8) != 13 || memcmp(prefix + 12, "IHDR", 4) || !word(prefix + 16) || !word(prefix + 20))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (word(prefix + 16) > PNG_MAX_SIDE || word(prefix + 20) > PNG_MAX_SIDE)
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}
#endif


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
FVM_Result fvm_swf_png_stream_create(size_t size, FVM_SWFPngStream **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (size < PNG_HEADER_SIZE)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_HAS_IMAGE_CODECS
    {
        FVM_SWFPngStream *stream = (FVM_SWFPngStream *)calloc(1, sizeof(*stream));
        if (!stream)
        {
            return FVM_OUT_OF_MEMORY;
        }
        stream->size = size;
        stream->chunk = PNG_SIGNATURE_SIZE;
        stream->result = FVM_OUT_OF_MEMORY;
        if (setjmp(stream->jump))
        {
            fvm_swf_png_stream_destroy(stream);
            return FVM_OUT_OF_MEMORY;
        }
        stream->native = png_create_read_struct_2(
            PNG_LIBPNG_VER_STRING, stream, failure, failure, stream, allocate, deallocate);
        if (stream->native)
        {
            stream->info = png_create_info_struct(stream->native);
        }
        if (!stream->info)
        {
            fvm_swf_png_stream_destroy(stream);
            return FVM_OUT_OF_MEMORY;
        }
        png_set_crc_action(stream->native, PNG_CRC_ERROR_QUIT, PNG_CRC_ERROR_QUIT);
        png_set_progressive_read_fn(stream->native, stream, image_info, image_row, image_end);
        *out = stream;
        return FVM_OK;
    }
#else
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
FVM_Result fvm_swf_png_stream_feed(FVM_SWFPngStream *stream, const unsigned char *prefix,
                                   size_t ready, size_t available_rgba)
{
#ifdef FVM_HAS_IMAGE_CODECS
    FVM_Result result;
    size_t count;
    if (!stream || !prefix || ready <= stream->fed || ready > stream->size || stream->decoded)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = check_header(prefix, ready);
    if (result == FVM_OK)
    {
        result = chunks(stream, prefix, ready);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    stream->limit = available_rgba;
    stream->result = FVM_INVALID_ARGUMENT;
    if (setjmp(stream->jump))
    {
        return stream->result;
    }
    count = ready - stream->fed;
    png_process_data(stream->native, stream->info, (png_bytep)(prefix + stream->fed), count);
    stream->fed = ready;
    return stream->decoded == (ready == stream->size) && (!stream->decoded || stream->pixels) ?
        FVM_OK : FVM_INVALID_ARGUMENT;
#else
    (void)stream;
    (void)prefix;
    (void)ready;
    (void)available_rgba;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
size_t fvm_swf_png_stream_bytes(const FVM_SWFPngStream *stream)
{
#ifdef FVM_HAS_IMAGE_CODECS
    return stream ? stream->pixel_bytes : 0;
#else
    (void)stream;
    return 0;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
const unsigned char *fvm_swf_png_stream_pixels(const FVM_SWFPngStream *stream, unsigned *width, unsigned *height)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (stream && stream->decoded && stream->fed == stream->size && stream->pixels)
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
void fvm_swf_png_stream_destroy(FVM_SWFPngStream *stream)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (stream)
    {
        if (stream->native)
        {
            png_destroy_read_struct(&stream->native, &stream->info, NULL);
        }
        free(stream->pixels);
        free(stream);
    }
#else
    (void)stream;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
int fvm_swf_png_stream_has_alpha(const FVM_SWFPngStream *stream)
{
#ifdef FVM_HAS_IMAGE_CODECS
    return stream && stream->decoded && stream->fed == stream->size && stream->has_alpha;
#else
    (void)stream;
    return 0;
#endif
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
FVM_Result fvm_swf_decode_png(const unsigned char *bytes, size_t size, size_t limit,
                              unsigned *width, unsigned *height, unsigned char **pixels)
{
    return fvm_swf_decode_png_alpha(bytes, size, limit, width, height, pixels, NULL);
}


/* EN/RU: See swf_image_internal.h. / См. swf_image_internal.h. */
FVM_Result fvm_swf_decode_png_alpha(const unsigned char *bytes, size_t size, size_t limit,
                                    unsigned *width, unsigned *height, unsigned char **pixels, int *has_alpha)
{
    FVM_SWFPngStream *stream = NULL;
    FVM_Result result;
    if (!width || !height || !pixels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *width = *height = 0;
    *pixels = NULL;
    if (has_alpha)
    {
        *has_alpha = 0;
    }
    if (!bytes || size < PNG_HEADER_SIZE || memcmp(bytes, "\211PNG\r\n\032\n", PNG_SIGNATURE_SIZE))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_swf_png_stream_create(size, &stream);
    if (result == FVM_OK)
    {
        result = fvm_swf_png_stream_feed(stream, bytes, size, limit ? limit : (size_t)-1);
#ifdef FVM_HAS_IMAGE_CODECS
        if (result == FVM_OK)
        {
            *width = stream->width;
            *height = stream->height;
            *pixels = stream->pixels;
            if (has_alpha)
            {
                *has_alpha = stream->has_alpha;
            }
            stream->pixels = NULL;
        }
#endif
    }
    fvm_swf_png_stream_destroy(stream);
    return result;
}
