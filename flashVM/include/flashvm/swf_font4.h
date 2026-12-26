/* Copyright (c) 2026 bhgv
 * EN: Open embedded SWF 10 DefineFont4 data through the native font API.
 * RU: Открыть встроенный шрифт DefineFont4 SWF 10 через нативный API.
 */
#ifndef FLASHVM_SWF_FONT4_H
#define FLASHVM_SWF_FONT4_H
#include "flashvm/font.h"
#ifdef __cplusplus
extern "C"
{
#endif


/* EN: The name is a borrowed UTF-8 slice of the tag body. The caller owns font.
 * RU: Имя заимствовано из тела тега в UTF-8. Дескриптором font владеет вызывающий. */
typedef struct FVM_SWFFont4
{
    unsigned int id;      /* Character ID / Номер символа словаря. */
    unsigned int bold;    /* Bold flag / Полужирный. */
    unsigned int italic;  /* Italic flag / Курсив. */
    const char *name;     /* NUL-terminated family / Семейство с завершающим нулём. */
    FVM_Font *font;       /* Release with fvm_font_destroy / Освободить через fvm_font_destroy. */
} FVM_SWFFont4;


/* EN: Borrow body[0..size) without the tag header, open at (0,4096] pixels.
 * On success out receives an independent font and borrowed name. Failure clears
 * out. Malformed input is INVALID_ARGUMENT, device fonts and disabled backends
 * are UNSUPPORTED. Synchronous, no VM or GC. Serialize access to each font.
 * RU: Заимствовать size байтов body без заголовка тега, размер (0,4096] пикселей.
 * При успехе out получает независимый шрифт и заимствованное имя. При ошибке
 * out очищен. Неверные данные дают INVALID_ARGUMENT, системный шрифт или
 * выключенный модуль — UNSUPPORTED. Синхронно, без VM и GC. Один поток на шрифт. */
FVM_API FVM_Result fvm_swf_font4_open(const unsigned char *body, size_t size, double pixels, FVM_SWFFont4 *out);
#ifdef __cplusplus
}
#endif
#endif
