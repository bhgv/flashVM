/* Copyright (c) 2026 bhgv
 * EN: Start a native Styx publication for one resident Dis image.
 * RU: Запуск нативной публикации Styx для одного загруженного образа Dis.
 */
#ifndef STYX_UNIBUS_LIVE_SERVER_H
#define STYX_UNIBUS_LIVE_SERVER_H
#include "unibus_server.h"


/* EN: Reserve names in one loaded module, using private reply scopes for its
 * scalar exports. Retain the borrowed reverse provider through join. Consume
 * channel even on failure and return an owned server or NULL.
 * RU: Зарезервировать имена модуля с отдельными ответами для скалярных экспортов.
 * Удерживать reverse до join. Принять channel при любом исходе и вернуть свой
 * сервер либо NULL. */
StyxUnibusServer *styxunibusserverstartliveset(RemotePhy *channel, const char *module,
    const char *const *names, size_t count, DVM_Provider *reverse);

#endif
