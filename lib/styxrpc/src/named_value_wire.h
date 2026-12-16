/* Copyright (c) 2026 bhgv
 * EN: Shared field validation for named S-record containers.
 * RU: Общая проверка полей контейнеров именованных S-записей.
 */
#ifndef STYXRPC_NAMED_VALUE_WIRE_H
#define STYXRPC_NAMED_VALUE_WIRE_H
#include <stddef.h>


/* EN: Validate a tagged scalar or graph envelope in size borrowed bytes.
 * This checks the record field, including the graph CRC, without I/O.
 * RU: Проверить скаляр с тегом или оболочку графа в size заимствованных байтах.
 * Проверка поля записи и CRC графа выполняется без I/O. */
int styxrpc_named_field_value(const void *frame, size_t size);


/* EN: Test whether a complete named-cell frame is valid for type.
 * RU: Проверить полный кадр именованной ячейки для типа type. */
int styxrpc_cell_accepts(unsigned type, const void *frame, size_t size);

#endif
