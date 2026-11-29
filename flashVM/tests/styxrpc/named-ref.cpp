/* Copyright (c) 2026 bhgv
 * EN: Check live alias forwarding with the named-channel value codec.
 * RU: Проверить пересылку живой привязки кодеком именованного канала.
 */
#include "../../src/styxrpc/session_named_values.hpp"
#include "../../src/capi/variable_refs.hpp"
#include "../../src/core/object_root_scope.hpp"
#include "flashvm/execution.h"
#include "flashvm/table.h"
#include "styxrpc/named_peer.h"
#include "styxrpc/named_cell.h"
#include "drivers/posix/fd.h"
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include "flashvm/property.h"
#include "styxrpc/named_channel.h"
#include <stdlib.h>


/* [GC:] EN: Check a detached Int32 field while the original remains a live alias.
 * RU: Проверить независимое поле Int32, пока исходное остаётся живой привязкой. */
static int sampled_int(FVM_Context *context, FVM_StyxRpcSession *session, const FVM_Value *ref)
{
    const FVM_NamedRoute route = {session, session->client, NULL};
    FVM_Value source, copy, value;
    fvm_value_undefined(&source);
    if (fvm_object_create(context, &source.object) != FVM_OK)
    {
        return 0;
    }
    source.type = FVM_VALUE_OBJECT;
    if (fvm_set_global(context, "snapshotOrigin", &source) != FVM_OK ||
        fvm_object_set(context, source.object, "live", ref) != FVM_OK)
    {
        return 0;
    }
    unsigned char *wire;
    size_t size;
    if (fvm_named_encode(context, route, &source, &wire, &size) != FVM_OK)
    {
        return 0;
    }
    int ok = size > 1 && wire[0] == STYXRPC_NAMED_VALUE &&
        fvm_named_decode(context, route, wire, size, &copy) == FVM_OK &&
        copy.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, copy.object, "live", &value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER && value.number == -32;
    free(wire);
    fvm_value_number(&value, 42);
    return ok && fvm_object_set(context, copy.object, "live", &value) == FVM_OK &&
        fvm_object_get(context, source.object, "live", &value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER && value.number == -32;
}


/* EN: Observe calls via userdata and return a number if accidentally dispatched.
 * RU: Отметить вызов через userdata и вернуть число при ошибочном вызове. */
static FVM_Result custom_getter(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *,
    FVM_Value *out, void *state)
{
    ++*static_cast<int *>(state);
    fvm_value_number(out, 9);
    return FVM_OK;
}


/* [GC:] EN: An alias whose target changed into a host getter must fail without dispatch.
 * RU: Если цель привязки стала геттером хоста, отклонить снимок без вызова. */
static int refused_getter(FVM_Context *context, FVM_StyxRpcSession *session)
{
    const FVM_NamedRoute route = {session, session->client, NULL};
    FVM_Value owner, container, args[2], value, ref;
    fvm_value_undefined(&owner);
    fvm_value_undefined(&container);
    if (fvm_object_create(context, &owner.object) != FVM_OK)
    {
        return 0;
    }
    owner.type = FVM_VALUE_OBJECT;
    if (fvm_set_global(context, "getterOrigin", &owner) != FVM_OK ||
        fvm_object_create(context, &container.object) != FVM_OK)
    {
        return 0;
    }
    container.type = FVM_VALUE_OBJECT;
    args[0] = owner;
    fvm_value_string(args + 1, "target");
    fvm_value_number(&value, 42);
    int deleted = 0;
    int calls = 0;
    if (fvm_set_global(context, "getterContainer", &container) != FVM_OK ||
        fvm_object_set(context, owner.object, "target", &value) != FVM_OK ||
        fvm_capture_variable_ref(context, NULL, 2, args, &ref, NULL) != FVM_OK ||
        fvm_object_set(context, container.object, "alias", &ref) != FVM_OK ||
        fvm_object_delete(context, owner.object, "target", &deleted) != FVM_OK || !deleted ||
        fvm_object_define_accessor_rooted(context, owner.object, "target", custom_getter, NULL, &calls, NULL) != FVM_OK)
    {
        return 0;
    }
    unsigned char *wire = NULL;
    size_t size = 0;
    FVM_Result status = fvm_named_encode(context, route, &container, &wire, &size);
    bool empty = !wire && !size;
    free(wire);
    return fvm_object_delete(context, owner.object, "target", &deleted) == FVM_OK && deleted &&
        status == FVM_UNSUPPORTED && empty && !calls;
}


/* [GC:] EN: Forward ref and write through the returned alias to its original issuer.
 * RU: Переслать ref и записать через полученную привязку исходному владельцу. */
extern "C" int test_named_channel_ref(FVM_Context *context, FVM_StyxRpcSession *session,
    const FVM_Value *ref)
{
    const FVM_NamedRoute route = {session, session->client, NULL};
    unsigned char *wire;
    size_t size;
    if (fvm_named_encode(context, route, ref, &wire, &size) != FVM_OK)
    {
        return 0;
    }
    FVM_Value alias;
    int ok = size > 1 && wire[0] == STYXRPC_NAMED_INT_REF &&
        fvm_named_decode(context, route, wire, size, &alias) == FVM_OK &&
        fvm_set_global(context, "namedAlias", &alias) == FVM_OK;
    free(wire);
    fvm_value_number(&alias, -32);
    return ok && fvm_set_global(context, "namedAlias", &alias) == FVM_OK &&
        sampled_int(context, session, ref) && refused_getter(context, session);
}


/* EN: Supply deterministic entropy for this test registry only.
 * RU: Задать детерминированный источник только для тестового реестра. */
static int test_entropy(void *, unsigned char *bytes, size_t size)
{
    std::memset(bytes, 0x41, size);
    return 1;
}


/* EN: Create a mixed-key native table, then attach the C-issued cell as an AS binding.
 * RU: Создать нативную таблицу с двумя типами ключей и привязать выданную из C ячейку. */
static int hybrid_view(FVM_Context *context, StyxClient *session, FVM_Value *view)
{
    FVM_Value table, value, alias;
    const FVM_NamedRoute route = {NULL, session, NULL};
    fvm_value_undefined(&table);
    table.type = FVM_VALUE_OBJECT;
    fvm_value_number(&value, 12);
    if (fvm_object_create(context, &table.object) != FVM_OK ||
        fvm_set_global(context, "hybrid", &table) != FVM_OK ||
        fvm_table_set_index(context, table.object, 2, &value) != FVM_OK)
    {
        return 0;
    }
    fvm_value_number(&value, 42);
    unsigned char *bytes;
    size_t size;
    if (fvm_object_set(context, table.object, "2", &value) != FVM_OK ||
        fvm_named_encode(context, route, &table, &bytes, &size) != FVM_OK)
    {
        return 0;
    }
    unsigned char frame[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    StyxRpcVfsFile *lease = styxrpc_cell_create(session, bytes, size, frame + 1);
    free(bytes);
    int ok = lease && fvm_named_decode(context, route, frame, sizeof(frame), &alias) == FVM_OK &&
        fvm_set_global(context, "hybridView", &alias) == FVM_OK &&
        fvm_get_global(context, "hybridView", view) == FVM_OK && view->type == FVM_VALUE_OBJECT;
    styxrpc_vfs_close(lease, 0);
    return ok;
}


/* EN: Check typed keys, standard AVM1 deletion and the counted C property operation.
 * RU: Проверить ключи, штатное удаление AVM1 и операцию C со строкой с длиной. */
static int hybrid_keys(FVM_Context *context, StyxClient *session)
{
    FVM_Value view, key, result;
    FVM_Object *keys;
    int deleted = 0;
    if (!hybrid_view(context, session, &view))
    {
        return 0;
    }
    FVM_ObjectRootScope root(context, view.object);
    if (fvm_object_enumerate(context, view.object, 0, &keys) != FVM_OK ||
        fvm_table_get_index(context, keys, 0, &key) != FVM_OK ||
        key.type != FVM_VALUE_NUMBER || key.number != 2 ||
        fvm_table_get_index(context, keys, 1, &key) != FVM_OK ||
        key.type != FVM_VALUE_STRING || std::strcmp(key.string, "2"))
    {
        return 0;
    }
    fvm_value_number(&key, 2);
    return fvm_exec_delete_member(context, &view, &key, &result) == FVM_OK &&
        result.type == FVM_VALUE_BOOLEAN && result.boolean &&
        fvm_table_get_index(context, view.object, 2, &result) == FVM_OK && result.type == FVM_VALUE_UNDEFINED &&
        fvm_object_get(context, view.object, "2", &result) == FVM_OK &&
        result.type == FVM_VALUE_NUMBER && result.number == 42 &&
        fvm_object_delete_bytes(context, view.object, "2", 1, &deleted) == FVM_OK && deleted &&
        fvm_object_enumerate(context, view.object, 1, &keys) == FVM_OK &&
        fvm_object_get(context, keys, "length", &result) == FVM_OK &&
        result.type == FVM_VALUE_NUMBER && result.number == 0;
}


/* EN: Exercise a real named registry over a native Styx connection in a fresh context.
 * RU: Проверить настоящий реестр имён по нативному соединению Styx в новом контексте. */
extern "C" int test_named_container_views(FVM_Runtime *runtime)
{
    int sockets[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets))
    {
        return 0;
    }
    StyxRpcNamedRegistry *registry = styxrpc_named_registry(NULL, NULL, NULL, NULL);
    StyxRpcNamedPeer *peer = NULL;
    if (styxrpc_named_cells_enable(registry, test_entropy, NULL))
    {
        peer = styxrpc_named_peer_host(phyposixfd(sockets[0], PHY_STREAM | PHY_ORDERED | PHY_RELIABLE),
            registry, 4096, 1000, 8);
    }
    else
    {
        close(sockets[0]);
    }
    FVM_Context *context = NULL;
    int ok = peer && fvm_context_create(runtime, &context) == FVM_OK &&
        hybrid_keys(context, styxrpc_named_peer_client(peer));
    fvm_context_destroy(context);
    close(sockets[1]);
    styxrpc_named_peer_destroy(peer);
    styxrpc_named_destroy(registry);
    return ok;
}
