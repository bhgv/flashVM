/* Copyright (c) 2026 bhgv
 * EN: Rebind persistent channel proxies without copying a service or a host pointer.
 * RU: Перепривязать постоянные прокси каналов без копирования службы и указателей хоста.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "vfs/channel_proxy.h"
#include "vfs/channel_value.h"
#include "vfs/export.h"
#include "vfs/native_wait.h"
#include "vfs/returned_proxy.h"
#include "runtime_gc.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "state_source.h"
#include "state_restore.h"
#include "channel_grants.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN/RU: See channel_grants.h. / См. channel_grants.h. */
int dvm_migration_source_proxy(Capture *capture, SourceObject *object, const Channel *channel)
{
    DVM_Provider *endpoint;
    DVM_Cancel *scope;
    const unsigned char *token;
    DVM_ReturnedLease *lease = dvm_returned_proxy_lease(channel);
    const DVM_ChannelSchema *schema = dvm_returned_proxy_route(channel, &endpoint, &scope, &token);
    if (!lease || !schema || !endpoint || !(dvm_provider_native_flags(endpoint) & DVM_PROVIDER_CANCEL_PATH) ||
        dvm_cancel_requested(scope))
    {
        return 0;
    }
    size_t route = 0;
    while (route < capture->count && capture->objects[route].proxy_lease != lease)
    {
        route++;
    }
    size_t length = strlen(schema->shape);
    if (!length || length > STYX_SHAPE_MAX ||
        !dvm_migration_put(&object->binding, schema->unbuffered != 0) ||
        !dvm_migration_put(&object->binding, token != NULL) ||
        (token && !dvm_migration_append(&object->binding, token, STYX_CHANNEL_EXPORT_TOKEN_SIZE)) ||
        !dvm_migration_append(&object->binding, schema->shape, length))
    {
        free(object->binding.data);
        object->binding = (MigrationBytes){0};
        return 0;
    }
    object->kind = MigrationChannelProxy;
    object->scope = (uint32_t)capture->members[0].target->pid;
    object->descriptor = schema->key;
    object->count = (uint32_t)route;
    object->region = (SourceRegion){object->binding.data, NULL, object->binding.size, 0};
    object->proxy_lease = lease;
    object->grant = endpoint;
    return 1;
}


/* EN: Drop the native lease held by the frozen channel projection.
 * RU: Снять нативную ссылку, удерживаемую проекцией остановленного канала. */
static void release_lease(void *lease)
{
    dvm_returned_lease_release(lease);
}


/* EN/RU: See channel_grants.h. / См. channel_grants.h. */
int dvm_migration_project_proxy(DVM_View *view, const SourceObject *object)
{
    if (!dvm_returned_lease_retain(object->proxy_lease))
    {
        return 0;
    }
    DVM_View *route = dvm_view_create(NULL, object->proxy_lease, release_lease);
    if (!route)
    {
        release_lease(object->proxy_lease);
        return 0;
    }
    if (!dvm_view_map(route, "/route", object->grant, ".", FVM_ACCESS_MASK, DVM_VIEW_TREE))
    {
        dvm_view_discard(route);
        return 0;
    }
    DVM_Provider *provider = dvm_view_freeze(route);
    char path[sizeof("/channel-4294967295")];
    snprintf(path, sizeof(path), "/channel-%" PRIu32, object->count);
    int mapped = provider && dvm_view_map(view, path, provider, ".", FVM_ACCESS_MASK, DVM_VIEW_TREE);
    dvm_provider_release(provider);
    return mapped;
}


/* EN: Read a schema and optional routing token from a bounded copied proxy record.
 * RU: Прочитать схему и необязательный токен из проверенной копии записи прокси. */
static int read_schema(const RestoreObject *object, DVM_ChannelSchema *schema, const unsigned char **token)
{
    MigrationRead wire = {object->region.values, object->region.size};
    uint32_t unbuffered, keyed;
    if (!object->scope || !object->descriptor || object->descriptor > INT32_MAX || object->region.count ||
        !dvm_migration_get(&wire, &unbuffered) || unbuffered > 1 ||
        !dvm_migration_get(&wire, &keyed) || keyed > 1)
    {
        return 0;
    }
    *token = keyed ? dvm_migration_take(&wire, STYX_CHANNEL_EXPORT_TOKEN_SIZE) : NULL;
    if ((keyed && !*token) || !wire.size || wire.size > STYX_SHAPE_MAX || memchr(wire.data, 0, wire.size))
    {
        return 0;
    }
    *schema = (DVM_ChannelSchema){.unbuffered = (int)unbuffered, .key = object->descriptor};
    memcpy(schema->shape, wire.data, wire.size);
    DVM_StyxValueFrame empty;
    return dvm_channel_value_empty(schema->shape, &empty);
}


/* EN/RU: See channel_grants.h. / См. channel_grants.h. */
void *dvm_migration_restore_proxy(const RestoreObject *object)
{
    DVM_ChannelSchema schema;
    const unsigned char *token;
    return read_schema(object, &schema, &token) ? dvm_channel_proxy_create() : H;
}


/* EN: Borrow the route pinned by the exact reverse caller and create a local lease.
 * RU: Заимствовать закреплённый встречным клиентом маршрут и создать локальную аренду. */
static DVM_ReturnedLease *capture_route(DVM_Provider *program, uint32_t index, const unsigned char *token)
{
    DVM_VfsWait *wait;
    int released = program ? dvm_vfs_path_enter(&wait) : -1;
    if (released < 0)
    {
        return NULL;
    }
    char path[sizeof(".cap/channel-4294967295/route")];
    snprintf(path, sizeof(path), ".cap/channel-%" PRIu32 "/route", index);
    DVM_Provider *endpoint = dvm_provider_capture(program, path);
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_runtime_gc_native_enter(released);
    DVM_GrantIdentity identity = {0};
    if (token)
    {
        memcpy(identity.token, token, sizeof(identity.token));
    }
    DVM_ReturnedLease *lease = cancelled ? NULL :
        dvm_returned_lease_import(endpoint, NULL, NULL, token ? &identity : NULL);
    dvm_provider_release(endpoint);
    return lease;
}


/* EN/RU: See channel_grants.h. / См. channel_grants.h. */
int dvm_migration_attach_proxy(MigrationRestore *state, uint32_t index, DVM_Provider *program)
{
    RestoreObject *object = &state->objects[index];
    DVM_ChannelSchema schema;
    const unsigned char *token;
    if (object->count > index || state->objects[object->count].kind != MigrationChannelProxy ||
        state->objects[object->count].count != object->count || !read_schema(object, &schema, &token))
    {
        return 0;
    }
    int first = object->count == index;
    DVM_ReturnedLease *lease = first ? capture_route(program, index, token) :
        dvm_returned_proxy_lease(state->objects[object->count].value);
    if (!first && lease)
    {
        DVM_ChannelSchema earlier;
        const unsigned char *prior;
        if (!read_schema(&state->objects[object->count], &earlier, &prior) ||
            (token != NULL) != (prior != NULL) || (token && memcmp(token, prior, STYX_CHANNEL_EXPORT_TOKEN_SIZE)))
        {
            return 0;
        }
    }
    int ok = lease && dvm_returned_proxy_arm(object->value, lease, &schema);
    if (first)
    {
        dvm_returned_lease_release(lease);
    }
    if (ok)
    {
        Channel *canonical = dvm_returned_proxy_canonical(object->value);
        if (canonical != object->value)
        {
            if (canonical)
            {
                destroy(canonical);
            }
            return 0;
        }
    }
    return ok;
}
