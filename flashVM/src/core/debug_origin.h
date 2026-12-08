/* Copyright (c) 2026 bhgv
 * EN: Native provenance for a function body in the debugger's immutable SWF image.
 * RU: Нативная привязка тела функции к неизменяемому образу SWF отладчика.
 */
#ifndef FVM_DEBUG_ORIGIN_H
#define FVM_DEBUG_ORIGIN_H
#include <stddef.h>


/* EN: An immutable byte range identified by the loaded image's runtime ID.
 * RU: Неизменяемый диапазон байтов с идентификатором загруженного образа. */
typedef struct FVM_DebugOrigin
{
    unsigned long image; /* Native image identity, zero without a proven declaration site. */
    size_t offset;       /* Canonical SWF offset of the function's first action. */
    size_t size;         /* Declared AVM1 span before any synthetic End. */
} FVM_DebugOrigin;

#endif
