/* Copyright (c) 2026 bhgv
 * EN: C boundaries for bounded PNG and single-frame GIF resources.
 * RU: Интерфейсы C для ограниченных PNG и однокадровых GIF.
 */
#ifndef FVM_SWF_IMAGE_INTERNAL_H
#define FVM_SWF_IMAGE_INTERNAL_H /* Include guard for embedded lossless image bridges. */
#include "flashvm/flashvm.h"

#ifdef __cplusplus
extern "C"
{
#endif


typedef struct FVM_SWFPngStream FVM_SWFPngStream; /* Owned native progressive decoder. */
typedef struct FVM_SWFGifStream FVM_SWFGifStream; /* Owned single-frame decoder. */


/* EN: Create a decoder for size encoded bytes. The caller destroys *out.
 * RU: Создать декодер для size входных байтов. Вызывающая сторона освобождает *out. */
FVM_Result fvm_swf_png_stream_create(size_t size, FVM_SWFPngStream **out);


/* EN: Decode newly available bytes of the stable prefix. Pixel allocation is
 * limited to available_rgba. On error the caller can only destroy the stream.
 * RU: Декодировать добавленные байты неизменного префикса. Размер пикселей
 * ограничен available_rgba. После ошибки поток можно только освободить. */
FVM_Result fvm_swf_png_stream_feed(FVM_SWFPngStream *stream, const unsigned char *prefix,
                                   size_t ready, size_t available_rgba);


/* EN: Return charged RGBA bytes, including pixels retained after a decoding error.
 * RU: Вернуть объём RGBA, включая пиксели, удерживаемые после ошибки. */
size_t fvm_swf_png_stream_bytes(const FVM_SWFPngStream *stream);


/* EN: Borrow complete RGBA pixels and dimensions from stream. May return null
 * until the final feed succeeds. Pointers remain valid until stream is destroyed.
 * RU: Получить размеры и заимствовать готовые пиксели. До завершения возможен
 * null. Указатель действителен до освобождения stream. */
const unsigned char *fvm_swf_png_stream_pixels(const FVM_SWFPngStream *stream, unsigned *width, unsigned *height);


/* EN: Report source alpha or tRNS when the PNG stream has completed successfully.
 * RU: Сообщить о наличии альфы или tRNS после успешного завершения потока PNG. */
int fvm_swf_png_stream_has_alpha(const FVM_SWFPngStream *stream);


/* EN: Release stream, including partial pixels. Null is allowed.
 * RU: Освободить stream, включая частичные пиксели. Допустим null. */
void fvm_swf_png_stream_destroy(FVM_SWFPngStream *stream);


/* EN: Decode a complete PNG to malloc-owned straight RGBA. Failed outputs are empty.
 * RU: Декодировать полный PNG в RGBA из malloc. При ошибке выходы пусты. */
FVM_Result fvm_swf_decode_png(const unsigned char *, size_t, size_t, unsigned *, unsigned *, unsigned char **);


/* EN: Decode the PNG under limit and also return whether it encodes alpha.
 * The caller owns *pixels on success. Clear returned fields on decode failure.
 * RU: Декодировать PNG с пределом limit и вернуть наличие альфы во входном PNG.
 * При успехе *pixels принадлежит вызывающему. При ошибке очистить выходы. */
FVM_Result fvm_swf_decode_png_alpha(const unsigned char *bytes, size_t size, size_t limit,
                                    unsigned *width, unsigned *height, unsigned char **pixels, int *has_alpha);


/* EN: Create one GIF stream for size encoded bytes. The caller destroys *out.
 * RU: Создать поток GIF для size входных байтов. Вызывающая сторона освобождает *out. */
FVM_Result fvm_swf_gif_stream_create(size_t size, FVM_SWFGifStream **out);


/* EN: Decode the extended prefix up to ready bytes under available_rgba.
 * On an error the stream may only be destroyed.
 * RU: Декодировать расширенный префикс длиной ready с пределом available_rgba.
 * После ошибки поток можно только освободить. */
FVM_Result fvm_swf_gif_stream_feed(FVM_SWFGifStream *stream, const unsigned char *prefix,
                                   size_t ready, size_t available_rgba);


/* EN: Return charged RGBA bytes, even after an error.
 * RU: Вернуть объём учтённого RGBA, в том числе после ошибки. */
size_t fvm_swf_gif_stream_bytes(const FVM_SWFGifStream *stream);


/* EN: Borrow the final pixels/dimensions until stream is destroyed.
 * Before completion return null and zero dimensions.
 * RU: Заимствовать готовые пиксели и размеры до освобождения stream.
 * До завершения вернуть null и нулевые размеры. */
const unsigned char *fvm_swf_gif_stream_pixels(const FVM_SWFGifStream *stream, unsigned *width, unsigned *height);


/* EN: Release private stream storage. Accept null.
 * RU: Освободить частное состояние потока. Допустим null. */
void fvm_swf_gif_stream_destroy(FVM_SWFGifStream *stream);


/* EN: Decode one full-canvas GIF frame into malloc-owned RGBA.
 * RU: Декодировать один кадр GIF полного размера в RGBA из malloc. */
FVM_Result fvm_swf_decode_gif(const unsigned char *, size_t, size_t, unsigned *, unsigned *, unsigned char **);
#ifdef __cplusplus
}
#endif
#endif
