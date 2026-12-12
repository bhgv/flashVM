/* Copyright (c) 2026 bhgv
 * EN: Bind the script image decoder to the existing native bitmap class.
 * RU: Подключить декодер изображений к существующему классу BitmapData.
 */
#ifndef FVM_BITMAP_DECODE_HPP
#define FVM_BITMAP_DECODE_HPP

#include "flashvm/value.h"

#define FVM_BITMAP_DECODE_CALLBACK_ID 1502UL /* Stable transplanted native callback ID. */
#define FVM_BITMAP_DECODE_INPUT_LIMIT 196608U /* Maximum compressed image bytes. */
#define FVM_BITMAP_DECODE_RGBA_LIMIT 4194304U /* Maximum decoded RGBA storage. */


/* EN: File signatures accepted by the shared script image decoders.
 * RU: Сигнатуры файлов, поддерживаемые общими декодерами скриптов. */
enum FVM_BitmapImageFormat
{
    FVM_BITMAP_IMAGE_UNKNOWN, /* Unrecognized data. */
    FVM_BITMAP_IMAGE_PNG,     /* PNG with its eight-byte signature. */
    FVM_BITMAP_IMAGE_GIF,     /* GIF87a or GIF89a. */
    FVM_BITMAP_IMAGE_JPEG     /* JPEG start-of-image marker. */
};


/* EN: Recognize the format from the bounded, borrowed image bytes.
 * RU: Определить формат по заимствованным байтам изображения. */
FVM_BitmapImageFormat fvm_bitmap_image_format(const unsigned char *bytes, size_t size);


/* [GC:] EN: Decode borrowed encoded bytes using format and publish BitmapData
 * in out on success. Format is determined by fvm_bitmap_image_format.
 * RU: Декодировать заимствованное изображение format и вернуть BitmapData
 * в out при успехе. Format задаётся результатом fvm_bitmap_image_format. */
FVM_Result fvm_bitmap_decode_bytes(FVM_Context *context, FVM_BitmapImageFormat format,
                                   const unsigned char *bytes, size_t size, FVM_Value &out);


/* EN: Decode a borrowed base64 string into an owned bitmap in context, or undefined.
 * RU: Декодировать заимствованную строку base64 в BitmapData контекста либо undefined. */
FVM_Result fvm_bitmap_decode(FVM_Context *context, FVM_Object *receiver, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *userdata);

#endif
