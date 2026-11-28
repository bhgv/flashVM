/* Copyright (c) 2026 bhgv
 * EN: Verify exact name maps and an optional C-provider metadata file over Styx.
 * RU: Проверка точных карт имён и файла метаданных C-провайдера через Styx.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/graph_module.h"
#include "styxrpc/module_client.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define CHANGE_SIGNATURE UINT32_C(0x12345678) /* Standalone compiled-contract fixture. */

static const unsigned char wire[] = /* Independent oracle for the versioned file. */
    "RN1\n" "\022\064\126\170" "\000\035" "change\0"
    "\001\002" "value\0" "child\0" "\004\001" "wide\0" "\201\001" "width\0";


/* EN: Supply a callable fixture export which never accepts a value.
 * RU: Предоставить тестовый экспорт, отказывающий в выполнении вызова. */
static StyxRpcStatus refuse(void *state, const FVM_SRecord *args, StyxRpcGraphOutput *out)
{
    (void)state;
    (void)args;
    (void)out;
    return STYXRPC_REMOTE_ERROR;
}

static const StyxRpcGraphExport method = { /* Nested argument and one returned ref. */
    "change", CHANGE_SIGNATURE, {"(r[ir[b]])", "(r[b])"}, refuse, NULL
};


/* EN: Accept named tuple sites at exact inner positions. Reject wrong arity and
 * metadata on the outer argument list or on a primitive.
 * RU: Принять имена на внутренних позициях кортежа. Отклонить неверное
 * число полей, метаданные внешнего списка или примитива. */
static int value_sites(void)
{
    static const unsigned char sites[] = "\003\001" "item\0" "\201\002" "low\0" "high\0";
    unsigned char invalid[sizeof(sites)];
    StyxRpcRefNames names = {sites, sizeof(sites) - 1};
    StyxRpcRefNames bad = {invalid, sizeof(invalid) - 1};
    memcpy(invalid, sites, sizeof(sites));
    invalid[0] = 4;
    if (!styxrpc_ref_names_shape(names, "(a[(i)])", "((ib))") ||
        styxrpc_ref_names_shape(names, "(a[(ii)])", "((ib))") ||
        styxrpc_ref_names_shape(bad, "(a[(i)])", "((ib))") ||
        styxrpc_ref_names_shape(names, "(a[(i)]r[i])", "((ib))"))
    {
        return 0;
    }
    invalid[0] = 0;
    return !styxrpc_ref_names_shape(bad, "(a[(i)])", "((ib))");
}


/* EN: Verify valid configuration, malformed maps and atomic refusal of replacement.
 * RU: Проверить настройку, повреждённые карты и сохранение при отказе замены. */
static int configure(StyxRpcGraphModule *module)
{
    unsigned char bad[sizeof(wire)];
    memcpy(bad, wire, sizeof(wire));
    StyxRpcRefNames original = {wire, sizeof(wire) - 1};
    StyxRpcRefNames malformed = {bad, sizeof(bad) - 1};
    if (styxrpc_graph_module_init(module, "records.dis", &method, 1) != STYXRPC_OK ||
        styxrpc_graph_module_ref_names(module, original) != STYXRPC_OK ||
        styxrpc_graph_module_ref_names(module, (StyxRpcRefNames){wire, original.size - 1}) != STYXRPC_INVALID)
    {
        return 0;
    }
    bad[4] ^= 1; /* Wrong signature. */
    if (styxrpc_graph_module_ref_names(module, malformed) != STYXRPC_INVALID)
    {
        return 0;
    }
    memcpy(bad, wire, sizeof(wire));
    bad[17] = 2; /* Wrong position for the first ref token. */
    if (styxrpc_graph_module_ref_names(module, malformed) != STYXRPC_INVALID)
    {
        return 0;
    }
    memcpy(bad, wire, sizeof(wire));
    memcpy(bad + 25, "value", 5); /* Duplicate name in the first ADT. */
    return styxrpc_graph_module_ref_names(module, malformed) == STYXRPC_INVALID &&
        module->ref_names.bytes == wire;
}


/* EN: Own the server on a native thread until the client closes its link.
 * RU: Удерживать сервер в нативном потоке до закрытия соединения клиентом. */
static void *dispatch(void *state)
{
    StyxRpcServer *server = state;
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    return NULL;
}


/* EN: Read the file on the held module, checking length and per-site field keys.
 * RU: Прочитать файл удерживаемого модуля и сверить длину и поля в каждой позиции. */
static int inspect(StyxClient *client)
{
    StyxFid *directory = styxrpc_module_open(client, "mounted/records.dis");
    StyxRpcRefNames file = {0};
    const char *fields[STYXRPC_REF_NAMES_FIELDS];
    int valid = styxrpc_module_ref_names_at_until(directory, &file, NULL, NULL) == STYXRPC_OK &&
        file.size == sizeof(wire) - 1 && !memcmp(file.bytes, wire, file.size);
    if (valid)
    {
        StyxRpcRefNames sites = styxrpc_ref_names_method(file, "change", CHANGE_SIGNATURE);
        valid = styxrpc_ref_names_site(sites, 1, fields) == 2 && !strcmp(fields[0], "value") &&
            !strcmp(fields[1], "child") &&
            styxrpc_ref_names_site(sites, 4, fields) == 1 && !strcmp(fields[0], "wide") &&
            styxrpc_ref_names_site(sites, STYXRPC_REF_NAMES_RESULT + 1, fields) == 1 &&
            !strcmp(fields[0], "width") &&
            !styxrpc_ref_names_same(sites, 4, STYXRPC_REF_NAMES_RESULT + 1, 4);
    }
    free((void *)file.bytes);
    styxclientclunk(directory);
    return valid;
}


/* EN: Serve immutable SDK metadata on a local 9P connection.
 * RU: Выдать неизменяемые метаданные SDK через локальное соединение 9P. */
int main(void)
{
    StyxRpcGraphModule module;
    int pair[2];
    if (!value_sites() || !configure(&module) || socketpair(AF_UNIX, SOCK_STREAM, 0, pair))
    {
        fputs("ref names: provider configuration failed\n", stderr);
        return 1;
    }
    StyxRpcServer *server = styxrpc_server_create(phyposixfd(pair[1], PHY_STREAM | PHY_ORDERED | PHY_RELIABLE),
        &styxrpc_graph_module_tree, &module);
    pthread_t owner;
    if (!server || pthread_create(&owner, NULL, dispatch, server))
    {
        styxrpc_server_destroy(server);
        close(pair[0]);
        return 1;
    }
    StyxClient *client = styxclientmountfd(pair[0], 4096, "ref-names", "", 1000, 8);
    int valid = client && inspect(client);
    styxclientshutdown(client);
    styxclientfree(client);
    pthread_join(owner, NULL);
    if (!valid)
    {
        fputs("ref names: metadata did not match the compiled contract\n", stderr);
    }
    return valid ? 0 : 1;
}
