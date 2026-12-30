/* Copyright (c) 2026 bhgv
 * EN: Shared ZIP32 entry reader for the AIR extension adapter.
 * RU: Общий читатель записей ZIP32 для адаптера расширений AIR.
 */
#ifndef FVM_ANE_ARCHIVE_PRIVATE_H
#define FVM_ANE_ARCHIVE_PRIVATE_H /* Private guard / Защита заголовка. */
#include "flashvm/ane.h"

#define ANE_ZIP_NAME_LIMIT 65535U /* ZIP32 filename bytes / Байты имени ZIP32. */


/* EN: One validated local record in the original archive. Stored data borrows
 * the archive, inflated data lives in scratch. Free scratch after use.
 * RU: Проверенная локальная запись. Несжатые данные заимствуют архив,
 * распакованные живут в scratch. Освободить scratch после использования. */
typedef struct ANE_Member
{
    const unsigned char *data; /* Decoded bytes / Распакованные байты. */
    unsigned char *scratch;    /* Optional malloc buffer / Буфер malloc или NULL. */
    size_t size;               /* Decoded length / Длина результата. */
    size_t begin;              /* Local header offset / Смещение локального заголовка. */
    size_t end;                /* Exclusive end including trailer / Конец с учётом хвоста. */
} ANE_Member;


/* EN: Read one exact name from archive of size bytes. NULL name requests the
 * standard descriptor. Bound decoded bytes by capacity and per-kind caps.
 * On success out owns any scratch. On failure out remains untouched.
 * RU: Прочитать точное имя из архива длиной size. NULL означает стандартный
 * дескриптор. Выход ограничен capacity и пределом вида записи. При успехе
 * out владеет scratch, при ошибке out не меняется. */
FVM_Result fvm_ane_member(const void *archive, size_t size, const char *name,
    size_t capacity, ANE_Member *out);


/* EN: Inspect size bytes as an AVM2 library using existing SWF/ABC admission.
 * RU: Проверить size байтов библиотеки AVM2 штатным разбором SWF/ABC. */
#ifdef __cplusplus
extern "C"
#endif
FVM_Result fvm_ane_check_swf(const unsigned char *data, size_t size);
#endif
