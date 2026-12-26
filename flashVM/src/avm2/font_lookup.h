/* Copyright (c) 2026 bhgv
 * EN: Internal C ABI shared by native JIT and interpreter.
 * RU: Внутренний C ABI для нативного JIT и интерпретатора.
 */
#ifndef FVM_AVM2_FONT_LOOKUP_H
#define FVM_AVM2_FONT_LOOKUP_H
#include "flashvm/value.h"
#include "../capi/font_fte_metrics.h"

#define FVM_FTE_NULL_FIELD 2007     /* Null string / Пустая ссылка на строку. */
#define FVM_FTE_INVALID_OPTION 2008 /* Unknown selector / Неизвестный параметр. */

#ifdef __cplusplus
extern "C"
{
#endif

struct FVM_AVM2Movie;

/* [GC:] EN: Borrow the active movie and a counted family name on the VM thread.
 * Set found only on success. Use FVM_TEXT_FONT_BOLD and FVM_TEXT_FONT_ITALIC.
 * RU: Заимствовать активный фильм и строку семейства в потоке VM.
 * Записать found только при успехе. Флаги FVM_TEXT_FONT_BOLD и FVM_TEXT_FONT_ITALIC. */
FVM_Result fvm_avm2_cff_compatible(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    const FVM_Value *family, unsigned int variant, int *found);


/* [GC:] EN: Borrow a counted family, matching context/movie and exact style flags.
 * embedded=1 searches local/registered CFF; embedded=0 uses a host-registered
 * exact family/style. No dynamic system discovery. Pixels in [0,4096].
 * Copy metrics only on success. NOT_FOUND for missing face, UNSUPPORTED in
 * NO_FONTS, work/allocation errors propagate. Serialize VM/GC and font mutation.
 * RU: Заимствовать семейство с длиной, согласованные context/movie и флаги стиля.
 * embedded=1 ищет CFF, embedded=0 использует точный шрифт, зарегистрированный
 * хостом. Без автообнаружения шрифтов. Pixels в [0,4096].
 * Записать метрики только при успехе. NOT_FOUND без шрифта, UNSUPPORTED при
 * NO_FONTS; передать ошибки бюджета/памяти. Сериализовать VM/GC и изменения. */
FVM_Result fvm_avm2_font_metrics(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    const FVM_Value *family, unsigned int variant, int embedded, double pixels, FVM_FTEFontMetrics *out);

#ifdef __cplusplus
}
#endif
#endif
