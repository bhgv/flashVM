/* Copyright (c) 2026 bhgv
 * EN: Keep exact module images for an explicitly enabled migration source.
 * RU: Сохранять точные образы модулей явно включённого источника переноса.
 */
#ifndef DVM_MIGRATION_SOURCE_H
#define DVM_MIGRATION_SOURCE_H
#include <stddef.h>

struct Module;
struct DebugTarget;

extern int dvm_migration_source_enabled; /* Set by the host CLI before the first load. */

/* EN: Copy parsed bytes into this private module before registry publication.
 * RU: Скопировать разобранные байты в частный модуль до публикации в реестре. */
void dvm_migration_source_image(struct Module *module, const unsigned char *image, size_t size);

/* EN: Respond with a pointer-free frame description or a slice of its code.
 * The native inspector holds the acknowledged debugger gate and ACTIVE claim.
 * RU: Вернуть описание кадра без указателей или срез кода под подтверждённым
 * захватом отладчика и допуском ACTIVE инспектора. */
void dvm_migration_source_inspect(const struct DebugTarget *target, const char *command,
    char *output, size_t capacity);
#endif
