/* Copyright (c) 2026 bhgv
 * EN: Drive an opted-in source move through its existing mounted Styx session.
 * RU: Управлять переносом включённого источника через существующую сессию Styx.
 */
#ifndef DVM_MIGRATION_MOUNTED_H
#define DVM_MIGRATION_MOUNTED_H
#include <stddef.h>

struct StyxClient;

/* EN/RU: Register the borrowed mount before startup; join after carrier shutdown.
 * Зарегистрировать заимствованный маунт до запуска и дождаться работы после закрытия соединения. */
void dvm_migration_mount_begin(struct StyxClient *, const char *path);
void dvm_migration_mount_end(void);

/* EN: Check whether the registered destination is distinct from a borrowed application client.
 * RU: Проверить, отличается ли клиент получателя от заимствованного клиента приложения. */
int dvm_migration_mount_distinct(const struct StyxClient *);

/* EN/RU: Keep the native resource publisher alive through the remote call.
 * Удержать нативного издателя ресурсов до завершения удалённого вызова. */
int dvm_migration_mount_busy(void);

/* EN/RU: Project an original mount path into the receiving peer when it is on this mount.
 * Проецировать исходный путь в пространство получателя, если он относится к этому маунту. */
const char *dvm_migration_mount_project(const char *path);

/* EN/RU: Process the private start or progress command outside the debugger registry lock.
 * Обработать приватный запуск или прогресс вне замка реестра отладчика. */
int dvm_migration_mount_command(const char *command, int pid, const char *arguments,
    char *output, size_t capacity);
#endif
