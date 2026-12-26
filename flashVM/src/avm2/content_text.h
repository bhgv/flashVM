/* Copyright (c) 2026 bhgv
 * [GC:] EN: Counted UTF-16 operations common to the interpreter and native callers.
 * RU: Операции над строками UTF-16 с длиной, общие для интерпретатора и нативных вызовов.
 */
#ifndef FVM_AVM2_CONTENT_TEXT_H
#define FVM_AVM2_CONTENT_TEXT_H
#include "flashvm/value.h"

#define FVM_FTE_GRAPHIC_ELEMENT 0xFDEFU /* Inline graphic marker / Маркер встроенной графики. */
#define FVM_FTE_TEXT_RANGE_ERROR 2006   /* Invalid character range / Неверный диапазон символов. */
#define FVM_FTE_GRAPHIC_SIZE 15.0      /* Default reserved size in pixels / Размер места в пикселях. */

#ifdef __cplusplus
extern "C"
{
#endif


/* [GC:] EN: Borrow rooted source and replacement on the context owner thread;
 * null acts as an empty string. Replace [begin,end) in UTF-16 units. Publish a
 * context-owned string in out on success only; INVALID_ARGUMENT means a bad
 * range or operand, ERROR includes work exhaustion. No callbacks are invoked.
 * RU: Заимствовать удерживаемые source и replacement в потоке владельца;
 * null означает пустую строку. Заменить [begin,end) в единицах UTF-16.
 * Записать строку контекста в out только при успехе; INVALID_ARGUMENT означает
 * неверный диапазон/операнд, ERROR включает исчерпание бюджета. Без callback. */
FVM_Result fvm_fte_replace_text(FVM_Context *context, const FVM_Value *source,
    long begin, long end, const FVM_Value *replacement, FVM_Value *out);


/* [GC:] EN: Borrow the rooted raw string, remove graphic markers and publish
 * the visible text on success. Null and strings without markers are unchanged.
 * RU: Заимствовать удерживаемую строку raw, исключить маркеры графики и при
 * успехе вернуть видимый текст. Null и строки без маркеров не меняются. */
FVM_Result fvm_fte_visible_text(FVM_Context *context, const FVM_Value *raw, FVM_Value *out);

#ifdef __cplusplus
}
#endif
#endif
