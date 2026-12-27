/* Copyright (c) 2026 bhgv
 * EN: Private directory and structural scanning contract for PBJ.
 * RU: Внутренний каталог и контракт структурного разбора PBJ.
 */

#ifndef FVM_PBJ_PRIVATE_H
#define FVM_PBJ_PRIVATE_H

#include "flashvm/pbj.h"


/* EN: Immutable summaries produced alongside directory records, without
 * making semantic bank errors into structural errors.
 * RU: Неизменяемые сводки вместе с каталогом; семантическая ошибка банка
 * не становится структурной ошибкой. */
typedef struct FVM_PbjDirectorySummary {
    size_t last_output;        /* EN: Last output index or NO_OWNER; RU: последний выход или NO_OWNER. */
    FVM_Result control_status; /* EN: First bank error or OK; RU: первая ошибка банка либо OK. */
} FVM_PbjDirectorySummary;


/* EN: One ownership unit containing copied bytes and their immutable directory.
 * RU: Единый объект владения копией байтов и неизменяемым каталогом.
 */
struct FVM_Pbj {
    unsigned char *data;      /* EN: Owned input copy; RU: собственная копия входа. */
    FVM_PbjRecord *records;   /* EN: Owned directory; RU: собственный каталог. */
    size_t count;            /* EN: Number of entries; RU: число записей. */
    FVM_PbjDirectorySummary summary; /* EN: Derived query results; RU: результаты запросов. */
};


/* EN: Scan data of size bytes. With records == NULL only count; otherwise
 * fill at most capacity entries. count, error_offset and issue are required
 * internal outputs. issue distinguishes incomplete record bytes from other
 * structural errors, retaining all original result codes. Optional summary
 * is published only on success, never used to reject structural input.
 * RU: Разбирает data длиной size. При records == NULL только считает, иначе
 * заполняет не более capacity записей. count, error_offset и issue обязательны.
 * poll может отказать до каждой записи, выставив refused.
 * issue отличает неполную запись от прочих ошибок, сохраняя исходные коды.
 * Необязательная summary публикуется только при успехе и не отклоняет
 * структурный вход.
 */
FVM_Result fvm_pbj_scan(const unsigned char *data, size_t size,
                        FVM_PbjRecord *records, size_t capacity,
                        size_t *count, size_t *error_offset, FVM_PbjOpenIssue *issue,
                        FVM_PbjPreparePoll poll, void *opaque, int *refused,
                        FVM_PbjDirectorySummary *summary);

/* EN: Test one complete record's IF/SELECT bank semantics, no mutation.
 * RU: Проверить семантику банка одной полной записи IF/SELECT, без изменения. */
FVM_Result fvm_pbj_control_record(const FVM_PbjRecord *record);

#endif
