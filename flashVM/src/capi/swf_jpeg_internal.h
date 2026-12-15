/* Copyright (c) 2026 bhgv
 * EN: C boundary for incremental and complete JPEG decoding.
 * RU: Интерфейс C для порционного и полного декодирования JPEG.
 */
#ifndef FVM_SWF_JPEG_INTERNAL_H
#define FVM_SWF_JPEG_INTERNAL_H /* Include guard for the internal JPEG bridge. */
#include "flashvm/flashvm.h"

#ifdef __cplusplus
extern "C"
{
#endif


typedef struct FVM_SWFJpegStream FVM_SWFJpegStream; /* Owned native decoder and unpublished RGBA. */


/* EN: Create a stream for size encoded bytes. The caller must destroy it.
 * RU: Создать поток для size входных байтов. Вызывающая сторона освобождает его. */
FVM_Result fvm_swf_jpeg_stream_create(size_t size, FVM_SWFJpegStream **out);


/* EN: Decode the extended prefix up to ready bytes. Bound new RGBA allocation by
 * available_rgba. On error the caller can only destroy the stream.
 * RU: Декодировать расширенный префикс длиной ready. Ограничить новый буфер
 * RGBA пределом available_rgba. После ошибки поток можно только освободить. */
FVM_Result fvm_swf_jpeg_stream_feed(FVM_SWFJpegStream *stream, const unsigned char *prefix,
                                    size_t ready, size_t available_rgba);


/* EN: Return charged RGBA bytes, even after an error.
 * RU: Вернуть объём учтённого RGBA, в том числе после ошибки. */
size_t fvm_swf_jpeg_stream_bytes(const FVM_SWFJpegStream *stream);


/* EN: Borrow final RGBA and dimensions until stream is destroyed.
 * Return null and zero dimensions until there is a complete validated image.
 * RU: Заимствовать готовые RGBA и размеры до освобождения stream.
 * До полной проверки изображения вернуть null и нулевые размеры. */
const unsigned char *fvm_swf_jpeg_stream_pixels(const FVM_SWFJpegStream *stream, unsigned *width, unsigned *height);


/* EN: Release stream and all its private state. Accept null.
 * RU: Освободить stream и всё его частное состояние. Допустим null. */
void fvm_swf_jpeg_stream_destroy(FVM_SWFJpegStream *stream);


/* EN: Decode complete JPEG into malloc-owned RGBA. Failed outputs are empty.
 * RU: Декодировать полный JPEG в RGBA из malloc. При ошибке выходы пусты. */
FVM_Result fvm_swf_decode_jpeg(const unsigned char *, size_t, size_t, unsigned *, unsigned *, unsigned char **);


/* EN: Decode a complete JPEG, with progressive scans controlled by allow_progressive.
 * RU: Декодировать полный JPEG, учитывая allow_progressive для прогрессивных сканов. */
FVM_Result
fvm_swf_decode_jpeg_versioned(const unsigned char *, size_t, size_t, int, unsigned *, unsigned *, unsigned char **);
#ifdef __cplusplus
}
#endif
#endif
