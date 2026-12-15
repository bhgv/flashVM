/* Copyright (c) 2026 bhgv
 * EN: Suspend bounded JPEG decoding at input boundaries entirely in C.
 * RU: Приостанавливать ограниченное декодирование JPEG на границах ввода в C.
 */
#include "swf_jpeg_internal.h"
#include <stdlib.h>
#include <string.h>

#define JPEG_MIN_SIZE 4U  /* Minimum extent of SOI and EOI markers. */
#define JPEG_MAX_SIDE 2880U /* Largest side in the shared bitmap decoder. */
#define JPEG_MARKER_PREFIX 255U /* First byte of a JPEG marker. */
#define JPEG_START_IMAGE 216U   /* Second byte of SOI. */

#ifdef FVM_HAS_IMAGE_CODECS
#include <stdio.h>
#include <setjmp.h>
#include "jpeglib.h"
#include "jerror.h"


/* EN: Identify the next suspendable decoder operation.
 * RU: Определить следующее действие декодера, которое может ждать вход. */
typedef enum JpegPhase
{
    ReadHeader, /* Parse up to the first scan. */
    StartImage, /* Initialize native output and progressive scan buffers. */
    ReadRows,   /* Publish complete scanlines to private RGBA. */
    EndImage,   /* Verify EOI and exact input extent. */
    ImageReady /* The completed image is available to the caller. */
} JpegPhase;


/* EN: Own the source manager and recoverable decoder state on the heap.
 * RU: Владеть источником и состоянием восстановления декодера в куче. */
struct FVM_SWFJpegStream
{
    struct jpeg_decompress_struct decoder; /* Native decode state and allocation pools. */
    struct jpeg_error_mgr error; /* Callbacks for C-only error handling. */
    struct jpeg_source_mgr source; /* View onto the supplied input prefix during feed. */
    jmp_buf jump; /* Recover from a library error within create or feed. */
    unsigned char *pixels; /* Owned, unpublished RGBA output. */
    unsigned char *row; /* Scratch scanline in RGB. */
    size_t pixel_bytes; /* Owned RGBA storage. */
    size_t size; /* Announced encoded extent. */
    size_t passed; /* Prefix extent supplied by the last successful feed. */
    size_t restart; /* Decoder restart offset after a suspension. */
    size_t skip; /* Unavailable portion of a skipped APP or COM segment. */
    JpegPhase phase; /* Next step inside the shared decode loop. */
    FVM_Result result; /* Last C-library error for longjmp. */
    int progressive; /* Whether the importing profile allows multiple scans. */
};


/* EN: Recover from a fatal library diagnostic and preserve out-of-memory errors.
 * RU: Восстановиться после ошибки библиотеки, сохранив код нехватки памяти. */
static void jpeg_failure(j_common_ptr info)
{
    FVM_SWFJpegStream *stream = (FVM_SWFJpegStream *)info->client_data;
    stream->result = info->err->msg_code == JERR_OUT_OF_MEMORY ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
    longjmp(stream->jump, 1);
}


/* EN: Reject warning-based recovery, such as a corrupted entropy stream.
 * RU: Отклонить восстановление с предупреждением, например при повреждении энтропии. */
static void jpeg_message(j_common_ptr info, int level)
{
    if (level < 0)
    {
        jpeg_failure(info);
    }
}


/* EN: The caller prepares each buffer view before invoking the decoder.
 * RU: Вызывающая сторона готовит участок буфера перед вызовом декодера. */
static void jpeg_boundary(j_decompress_ptr decoder)
{
    (void)decoder;
}


/* EN: Suspend here until the caller supplies more encoded bytes.
 * RU: Приостановить работу до передачи следующих входных байтов. */
static boolean jpeg_wait(j_decompress_ptr decoder)
{
    (void)decoder;
    return FALSE;
}


/* EN: Skip available marker bytes and remember any remainder for the next feed.
 * RU: Пропустить доступную часть маркера, запомнив остаток для следующей порции. */
static void jpeg_skip(j_decompress_ptr decoder, long count)
{
    FVM_SWFJpegStream *stream = (FVM_SWFJpegStream *)decoder->client_data;
    if (count > 0)
    {
        size_t used = (size_t)count;
        if (used > stream->source.bytes_in_buffer)
        {
            used = stream->source.bytes_in_buffer;
        }
        stream->source.next_input_byte += used;
        stream->source.bytes_in_buffer -= used;
        stream->skip = (size_t)count - used;
    }
}


/* EN: Allocate one bounded RGBA surface and row once the JPEG header is known.
 * RU: Выделить ограниченный буфер RGBA и строку после разбора заголовка JPEG. */
static FVM_Result jpeg_allocate_pixels(FVM_SWFJpegStream *stream, size_t available_rgba)
{
    j_decompress_ptr decoder = &stream->decoder;
    size_t size;
    if ((decoder->progressive_mode && !stream->progressive) || decoder->image_width > JPEG_MAX_SIDE ||
        decoder->image_height > JPEG_MAX_SIDE ||
        (decoder->jpeg_color_space != JCS_GRAYSCALE && decoder->jpeg_color_space != JCS_RGB &&
         decoder->jpeg_color_space != JCS_YCbCr))
    {
        return FVM_UNSUPPORTED;
    }
    if (!decoder->image_width || !decoder->image_height)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size = (size_t)decoder->image_width * decoder->image_height * 4U;
    if (size > available_rgba)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream->row = (unsigned char *)malloc((size_t)decoder->image_width * 3U);
    stream->pixels = stream->row ? (unsigned char *)malloc(size) : NULL;
    if (!stream->pixels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream->pixel_bytes = size;
    decoder->out_color_space = JCS_RGB;
    return FVM_OK;
}


/* EN: Read available scanlines and retain the output row number across feeds.
 * RU: Прочитать доступные строки, сохраняя номер строки между порциями. */
static int jpeg_rows(FVM_SWFJpegStream *stream)
{
    j_decompress_ptr decoder = &stream->decoder;
    JSAMPROW rows[1];
    rows[0] = stream->row;
    while (decoder->output_scanline < decoder->output_height)
    {
        unsigned char *dest = stream->pixels + (size_t)decoder->output_scanline * decoder->output_width * 4U;
        JDIMENSION x;
        if (jpeg_read_scanlines(decoder, rows, 1) != 1)
        {
            return 0;
        }
        for (x = 0; x < decoder->output_width; ++x, dest += 4)
        {
            memcpy(dest, stream->row + (size_t)x * 3U, 3U);
            dest[3] = 255U;
        }
    }
    return 1;
}


/* EN: Advance the decoder until input is exhausted or all phases finish.
 * Arithmetic JPEG waits for the full input before entering its native scans,
 * whose entropy decoder cannot suspend. Return OK for a normal suspension.
 * RU: Продвинуть декодер до исчерпания входа либо завершения. Арифметический
 * JPEG ждёт весь файл перед сканами, так как их декодер не приостанавливается.
 * При обычной приостановке вернуть OK. */
static FVM_Result jpeg_decode(FVM_SWFJpegStream *stream, size_t available_rgba, int final)
{
    j_decompress_ptr decoder = &stream->decoder;
    if (stream->phase == ReadHeader)
    {
        FVM_Result result;
        const int status = jpeg_read_header(decoder, TRUE);
        if (status == JPEG_SUSPENDED)
        {
            return FVM_OK;
        }
        if (status != JPEG_HEADER_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = jpeg_allocate_pixels(stream, available_rgba);
        if (result != FVM_OK)
        {
            return result;
        }
        stream->phase = StartImage;
    }
    if (stream->phase == StartImage)
    {
        if ((decoder->arith_code && !final) || !jpeg_start_decompress(decoder))
        {
            return FVM_OK;
        }
        if (decoder->output_components != 3 || decoder->output_width != decoder->image_width ||
            decoder->output_height != decoder->image_height)
        {
            return FVM_INVALID_ARGUMENT;
        }
        stream->phase = ReadRows;
    }
    if (stream->phase == ReadRows)
    {
        if (!jpeg_rows(stream))
        {
            return FVM_OK;
        }
        stream->phase = EndImage;
    }
    if (jpeg_finish_decompress(decoder))
    {
        if (!final || stream->source.bytes_in_buffer || stream->skip)
        {
            return FVM_INVALID_ARGUMENT;
        }
        stream->phase = ImageReady;
    }
    return FVM_OK;
}
#endif


/* EN/RU: See swf_jpeg_internal.h. / См. swf_jpeg_internal.h. */
FVM_Result fvm_swf_jpeg_stream_create(size_t size, FVM_SWFJpegStream **out)
{
#ifdef FVM_HAS_IMAGE_CODECS
    FVM_SWFJpegStream *stream;
#endif
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (size < JPEG_MIN_SIZE)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_HAS_IMAGE_CODECS
    stream = (FVM_SWFJpegStream *)calloc(1, sizeof(*stream));
    if (!stream)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream->size = size;
    stream->progressive = 1;
    stream->decoder.err = jpeg_std_error(&stream->error);
    stream->error.error_exit = jpeg_failure;
    stream->error.emit_message = jpeg_message;
    stream->decoder.client_data = stream;
    if (setjmp(stream->jump))
    {
        const FVM_Result result = stream->result;
        fvm_swf_jpeg_stream_destroy(stream);
        return result;
    }
    jpeg_create_decompress(&stream->decoder);
    stream->source.init_source = jpeg_boundary;
    stream->source.fill_input_buffer = jpeg_wait;
    stream->source.skip_input_data = jpeg_skip;
    stream->source.resync_to_restart = jpeg_resync_to_restart;
    stream->source.term_source = jpeg_boundary;
    stream->decoder.src = &stream->source;
    *out = stream;
    return FVM_OK;
#else
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See swf_jpeg_internal.h. / См. swf_jpeg_internal.h. */
FVM_Result fvm_swf_jpeg_stream_feed(FVM_SWFJpegStream *stream, const unsigned char *prefix,
                                    size_t ready, size_t available_rgba)
{
#ifdef FVM_HAS_IMAGE_CODECS
    size_t available, skipped;
    FVM_Result result;
    if (!stream || !prefix || ready <= stream->passed || ready > stream->size || stream->phase == ImageReady ||
        (ready >= 2 && (prefix[0] != JPEG_MARKER_PREFIX || prefix[1] != JPEG_START_IMAGE)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    available = ready - stream->restart;
    skipped = stream->skip < available ? stream->skip : available;
    stream->restart += skipped;
    stream->skip -= skipped;
    if (stream->skip)
    {
        stream->passed = ready;
        return ready == stream->size ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    stream->source.next_input_byte = prefix + stream->restart;
    stream->source.bytes_in_buffer = ready - stream->restart;
    if (setjmp(stream->jump))
    {
        return stream->result;
    }
    result = jpeg_decode(stream, available_rgba, ready == stream->size);
    stream->restart = (size_t)(stream->source.next_input_byte - prefix);
    stream->passed = ready;
    return result == FVM_OK && ready == stream->size && stream->phase != ImageReady ? FVM_INVALID_ARGUMENT : result;
#else
    (void)stream;
    (void)prefix;
    (void)ready;
    (void)available_rgba;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See swf_jpeg_internal.h. / См. swf_jpeg_internal.h. */
size_t fvm_swf_jpeg_stream_bytes(const FVM_SWFJpegStream *stream)
{
#ifdef FVM_HAS_IMAGE_CODECS
    return stream ? stream->pixel_bytes : 0;
#else
    (void)stream;
    return 0;
#endif
}


/* EN/RU: See swf_jpeg_internal.h. / См. swf_jpeg_internal.h. */
const unsigned char *fvm_swf_jpeg_stream_pixels(const FVM_SWFJpegStream *stream, unsigned *width, unsigned *height)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (stream && stream->phase == ImageReady)
    {
        *width = stream->decoder.output_width;
        *height = stream->decoder.output_height;
        return stream->pixels;
    }
#else
    (void)stream;
#endif
    *width = *height = 0;
    return NULL;
}


/* EN/RU: See swf_jpeg_internal.h. / См. swf_jpeg_internal.h. */
void fvm_swf_jpeg_stream_destroy(FVM_SWFJpegStream *stream)
{
#ifdef FVM_HAS_IMAGE_CODECS
    if (stream)
    {
        jpeg_destroy_decompress(&stream->decoder);
        free(stream->row);
        free(stream->pixels);
        free(stream);
    }
#else
    (void)stream;
#endif
}


/* EN/RU: See swf_jpeg_internal.h. / См. swf_jpeg_internal.h. */
FVM_Result fvm_swf_decode_jpeg_versioned(const unsigned char *bytes, size_t size, size_t limit,
    int allow_progressive, unsigned *width, unsigned *height, unsigned char **pixels)
{
    FVM_SWFJpegStream *stream = NULL;
    FVM_Result result;
    if (!width || !height || !pixels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *width = *height = 0;
    *pixels = NULL;
    if (!bytes || size < JPEG_MIN_SIZE || bytes[0] != JPEG_MARKER_PREFIX || bytes[1] != JPEG_START_IMAGE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_swf_jpeg_stream_create(size, &stream);
#ifdef FVM_HAS_IMAGE_CODECS
    if (result == FVM_OK)
    {
        stream->progressive = allow_progressive;
        result = fvm_swf_jpeg_stream_feed(stream, bytes, size, limit ? limit : (size_t)-1);
        if (result == FVM_OK)
        {
            *width = stream->decoder.output_width;
            *height = stream->decoder.output_height;
            *pixels = stream->pixels;
            stream->pixels = NULL;
        }
    }
#else
    (void)limit;
    (void)allow_progressive;
#endif
    fvm_swf_jpeg_stream_destroy(stream);
    return result;
}


/* EN/RU: See swf_jpeg_internal.h. / См. swf_jpeg_internal.h. */
FVM_Result fvm_swf_decode_jpeg(const unsigned char *bytes, size_t size, size_t limit,
    unsigned *width, unsigned *height, unsigned char **pixels)
{
    return fvm_swf_decode_jpeg_versioned(bytes, size, limit, 1, width, height, pixels);
}
