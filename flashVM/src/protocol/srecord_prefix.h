/* Copyright (c) 2026 bhgv
 * EN: Private prefix scan shared by complete and incremental S-record readers.
 * RU: Внутренняя проверка префикса для полного и потокового чтения S-записей.
 */
#ifndef FLASHVM_SRECORD_PREFIX_H
#define FLASHVM_SRECORD_PREFIX_H
#include "flashvm/srecord.h"


/* EN: Verify a borrowed prefix at input with size available bytes. body_limit
 * counts tag plus payload and must be within FVM_SRECORD_BODY_MAX. Publish total
 * wire extent once the prefix is complete, before requiring any body bytes.
 * RU: Проверить заимствованный префикс input из size доступных байтов.
 * body_limit считает тег и тело в пределах FVM_SRECORD_BODY_MAX. Выдать
 * полный размер кадра после проверки префикса, до получения тела. */
FVM_SResult fvm_srecord_extent(const void *input, size_t size, size_t body_limit, size_t *extent);

#endif
