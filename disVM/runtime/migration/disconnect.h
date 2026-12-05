/* Copyright (c) 2026 bhgv
 * EN: Optional receiver-side lifetime policy for one mounted DisVM move.
 * RU: Необязательное время работы перенесённой задачи после обрыва маунта DisVM.
 */
#ifndef DVM_MIGRATION_DISCONNECT_H
#define DVM_MIGRATION_DISCONNECT_H
#include "state.h"
#include <stddef.h>
#include <stdint.h>


/* EN/RU: Policy carried in the existing preparation record. / Режим в существующей записи подготовки. */
typedef struct DVM_MigrationDisconnect
{
    uint32_t seconds; /* Delay after the receiving session closes, zero for immediate stop. */
    int stop; /* Stop after the delay when set. Zero leaves the admitted job independent. */
} DVM_MigrationDisconnect;

#define DVM_MIGRATION_SOURCE_CAPACITY (sizeof(DVM_MIGRATION_SOURCE) + 1U + 10U) /* Verb, separator, u32, terminator. */

/* EN: Parse a debugger's borrowed name and optional seconds into caller-owned outputs. Return validity.
 * RU: Разобрать заимствованное имя и секунды отладчика в выходы вызывающего. Вернуть допустимость. */
int dvm_migration_target(const char *text, char *name, size_t capacity, DVM_MigrationDisconnect *policy);

/* EN: Write the exact preparation payload to the caller's fixed-size buffer and return its byte count.
 * RU: Записать точную нагрузку подготовки в буфер вызывающего и вернуть количество байтов. */
size_t dvm_migration_source_payload(char *buffer, const DVM_MigrationDisconnect *policy);

/* EN: Match an entire borrowed preparation request and decode its optional timeout.
 * RU: Сопоставить весь заимствованный запрос подготовки и разобрать его таймаут. */
int dvm_migration_source_policy(const void *bytes, size_t size, DVM_MigrationDisconnect *policy);
#endif
