/* Copyright (c) 2026 bhgv
 * EN: Private entry points and bounds for the shared AVM1 compiler.
 * RU: Внутренние точки входа и пределы общего компилятора AVM1.
 */
#ifndef AVM1_VIEW_BACKEND_H
#define AVM1_VIEW_BACKEND_H
#include "view.h"

#define AVM1_VIEW_SOURCE_MAX 16384U /* Maximum input bytes before the synthetic newline. */
#define AVM1_VIEW_FIR_CAPACITY 65536U /* Bytes reserved for staged FIR. */

#ifdef AVM1_VIEW_AS1
#define AVM1_VIEW_COMPILE as1_view_compile /* Validate with the AS1 syntax frontend. */
#define AVM1_VIEW_PROGRAM "as1_viewc" /* AS1 executable name for usage text. */
#define AVM1_VIEW_LANGUAGE "AS1" /* Dialect name for CLI diagnostics. */


/* EN: Same buffer, diagnostics and serialization contract as as2_view_compile.
 * RU: Контракт буферов, диагностики и сериализации совпадает с as2_view_compile. */
int as1_view_compile(const void *bytes, size_t size, unsigned char *output,
                     size_t capacity, size_t *written, Avm1ViewDiagnostic *diagnostic);
#else
#define AVM1_VIEW_COMPILE as2_view_compile /* Validate with the AS2 syntax frontend. */
#define AVM1_VIEW_PROGRAM "as2_viewc" /* AS2 executable name for usage text. */
#define AVM1_VIEW_LANGUAGE "AS2" /* Dialect name for CLI diagnostics. */
#endif


/* EN: Lower validated source bytes/size to caller-owned FIR output/capacity.
 * as1 selects provenance. Return 1 and set written on success, otherwise 0
 * without changing output, optionally recording the first profile diagnostic.
 * The driver initializes written/diagnostic and serializes calls.
 * RU: Понизить проверенные bytes/size в FIR, используя буфер output/capacity.
 * as1 выбирает диалект. При успехе вернуть 1 и заполнить written, иначе вернуть 0
 * без изменения output и по возможности записать ошибку профиля в diagnostic.
 * Драйвер инициализирует written/diagnostic и сериализует вызовы. */
int avm1_view_emit(int as1, const void *bytes, size_t size, unsigned char *output,
                   size_t capacity, size_t *written, Avm1ViewDiagnostic *diagnostic, int debug);


/* EN: Same inputs as as2_view_compile_debug, with sparse or entry-only traceback marks.
 * RU: Те же входы, что у as2_view_compile_debug, с редкими метками или только на входе. */
int as2_view_compile_trace(const void *, size_t, unsigned char *, size_t, size_t *, As2ViewDiagnostic *, int entry_only);
#endif
