/* Copyright (c) 2026 bhgv
 * EN: Carry the exact native route of a persistent remote Dis channel.
 * RU: Сохранять точный нативный маршрут постоянного удалённого канала Dis.
 */
#ifndef DVM_MIGRATION_CHANNEL_GRANTS_H
#define DVM_MIGRATION_CHANNEL_GRANTS_H
#include <stdint.h>

struct Capture;
struct Channel;
struct SourceObject;
struct RestoreObject;
struct MigrationRestore;
struct DVM_Provider;
struct DVM_View;

/* EN: Describe a persistent proxy and borrow its route under the source freeze.
 * RU: Описать постоянный прокси и заимствовать его маршрут под остановкой источника. */
int dvm_migration_source_proxy(struct Capture *, struct SourceObject *, const struct Channel *);

/* EN: Publish the first proxy of a lease into a borrowed per-snapshot view.
 * RU: Опубликовать первый прокси аренды в заимствованном представлении снимка. */
int dvm_migration_project_proxy(struct DVM_View *, const struct SourceObject *);

/* EN: Validate metadata and allocate an unbound local proxy, or return H.
 * RU: Проверить метаданные и выделить локальный прокси без привязки, либо вернуть H. */
void *dvm_migration_restore_proxy(const struct RestoreObject *);

/* EN: Attach the numbered proxy to the already delegated source program view.
 * RU: Подключить номерной прокси к выданному представлению программы источника. */
int dvm_migration_attach_proxy(struct MigrationRestore *, uint32_t, struct DVM_Provider *);
#endif
