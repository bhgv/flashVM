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


/* EN: Decode a borrowed base64 string into an owned bitmap in context, or undefined.
 * RU: Декодировать заимствованную строку base64 в BitmapData контекста либо undefined. */
FVM_Result fvm_bitmap_decode(FVM_Context *context, FVM_Object *receiver, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *userdata);

#endif
