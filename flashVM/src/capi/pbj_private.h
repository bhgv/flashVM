/* Copyright (c) 2026 bhgv
 * EN: Private directory and structural scanning contract for PBJ.
 * RU: Внутренний каталог и контракт структурного разбора PBJ.
 */

#ifndef FVM_PBJ_PRIVATE_H
#define FVM_PBJ_PRIVATE_H

#include "flashvm/pbj.h"


/* EN: One ownership unit containing copied bytes and their immutable directory.
 * RU: Единый объект владения копией байтов и неизменяемым каталогом.
 */
struct FVM_Pbj {
    unsigned char *data;      /* EN: Owned input copy; RU: собственная копия входа. */
    FVM_PbjRecord *records;   /* EN: Owned directory; RU: собственный каталог. */
    size_t count;            /* EN: Number of entries; RU: число записей. */
};


/* EN: Scan data of size bytes. With records == NULL only count; otherwise
 * fill at most capacity entries. count, error_offset and issue are required
 * internal outputs. issue distinguishes incomplete record bytes from other
 * structural errors, retaining all original result codes.
 * RU: Разбирает data длиной size. При records == NULL только считает, иначе
 * заполняет не более capacity записей. count, error_offset и issue обязательны.
 * poll может отказать до каждой записи, выставив refused.
 * issue отличает неполную запись от прочих ошибок, сохраняя исходные коды.
 */
FVM_Result fvm_pbj_scan(const unsigned char *data, size_t size,
                        FVM_PbjRecord *records, size_t capacity,
                        size_t *count, size_t *error_offset, FVM_PbjOpenIssue *issue,
                        FVM_PbjPreparePoll poll, void *opaque, int *refused);

#endif
