/* Copyright (c) 2026 bhgv
 * EN: Portable framing and borrowed views for the unified UniBus S-record profile.
 * RU: Переносимое обрамление и заимствованные представления единой S-записи UniBus.
 */
#ifndef FLASHVM_SUNIFIED_H
#define FLASHVM_SUNIFIED_H
#include "srecord.h"

#define FVM_SUNIFIED_OVERHEAD 18U /* Maximum prefix, CRC and UInt32 tag bytes combined. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: One checksum-verified record. The wire and body borrow the caller's input.
 * RU: Одна проверенная запись. Wire и body заимствуют входной буфер вызывающего. */
typedef struct FVM_SUnified
{
    const unsigned char *wire; /* Start of the complete record. */
    const unsigned char *body; /* First byte after the encoded tag; may be empty. */
    size_t size;              /* Complete wire extent, including the length prefix. */
    size_t length;            /* Encoded L: CRC, tag and body, in bytes. */
    size_t body_size;         /* Bytes belonging to the tag's schema. */
    unsigned long tag;        /* Direction-local UInt32 tag ID. */
    unsigned long crc;        /* Record CRC as an unsigned integer. */
    unsigned crc_width;      /* Record CRC width in bytes. */
    unsigned crc5;            /* CRC protecting the length prefix. */
} FVM_SUnified;


/* EN: Measure or encode one tag and size-byte body. With out NULL and capacity
 * zero, report the required wire size. Otherwise out must not overlap body.
 * On success used gives the exact size. On error neither output changes.
 * RU: Измерить или записать тег и тело из size байтов. NULL out и нулевая capacity
 * возвращают размер. Иначе out не пересекается с body. При ошибке выходы прежние. */
FVM_API FVM_SResult fvm_sunified_write(unsigned long tag, const void *body, size_t size,
    void *out, size_t capacity, size_t *used);


/* EN: Check the prefix, body length quota and record CRC before publishing view.
 * Limit counts L. MORE means a valid prefix needs input. Read only one record;
 * following bytes are untouched. View remains unchanged on every error.
 * RU: Проверить префикс, квоту L и CRC записи до выдачи view. MORE означает
 * необходимость входных байтов. Читать одну запись, следующие байты не трогать. */
FVM_API FVM_SResult fvm_sunified_read(const void *input, size_t size, size_t limit,
    FVM_SUnified *view);

#ifdef __cplusplus
}
#endif
#endif
