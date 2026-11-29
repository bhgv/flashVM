/* Copyright (c) 2026 bhgv
 * EN: Compose one loadable Styx image from ordinary C callbacks.
 * RU: Сборка одного загружаемого образа Styx из обычных колбэков C.
 */
#ifndef STYXRPC_MODULE_H
#define STYXRPC_MODULE_H
#include "styxrpc/scalar_module.h"
#include "styxrpc/channel_module.h"
#include "styxrpc/module_ref.h"
#include "styxrpc/control.h"
#include "styxrpc/dis_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum StyxRpcModuleKind
{
    STYXRPC_MODULE_INT,     /* Scalar int or big; signature selects the width. */
    STYXRPC_MODULE_MANAGED, /* Managed by-value and flat-ref call. */
    STYXRPC_MODULE_GRAPH,   /* Positional graph and hybrid call. */
    STYXRPC_MODULE_CHANNEL  /* Scoped result containing live channel positions. */
} StyxRpcModuleKind;

typedef struct StyxRpcModuleEntry
{
    StyxRpcModuleKind kind; /* Select the active callback descriptor below. */
    union
    {
        StyxRpcExport integer;           /* Scalar callback and state. */
        StyxRpcManagedExport managed;    /* Managed callback and state. */
        StyxRpcGraphExport graph;        /* Graph callback and state. */
        StyxRpcChannelExport channel;    /* Channel factory callback and state. */
    } callback;                         /* One ordinary callback contract. */
} StyxRpcModuleEntry;

typedef struct StyxRpcModule StyxRpcModule; /* Owns compiled offers, copied descriptors and names. */

/* EN: A big or string cell using the public typed module-reference encoding.
 * RU: Ячейка big или string с открытым форматом типизированной ссылки на экспорт. */
typedef struct StyxRpcModuleValue
{
    unsigned kind; /* STYXRPC_MODULE_REF_BIG or STYXRPC_MODULE_REF_STRING. */
    void *context; /* Borrowed owner state, alive as long as its module. */
    int (*load)(void *context, void *bytes, size_t capacity, size_t *used); /* Copy one whole value. */
    int (*store)(void *context, const void *bytes, size_t size); /* Replace from one validated value. */
} StyxRpcModuleValue;


/* EN: Export one cell with either signed Int32 callbacks or encoded big/string callbacks.
 * RU: Экспортировать одну ячейку с колбэками Int32 либо кодированными колбэками big/string. */
typedef struct StyxRpcModuleVariable
{
    const char *name;           /* Literal child of .var. */
    StyxIntVariable value;      /* Live signed Int32 cell when typed.kind is zero. */
    StyxRpcModuleValue typed;   /* Nonzero kind selects encoded callbacks instead. */
} StyxRpcModuleVariable;

typedef struct StyxRpcModuleSpec
{
    const char *name;                       /* Published basename under mounted. */
    const StyxRpcModuleEntry *entries;      /* Callback exports to compile and copy. */
    size_t count;                           /* Number of exports, one through STYXRPC_MAX_EXPORTS. */
    const StyxRpcModuleVariable *variables; /* Optional live variables in .var. */
    size_t variable_count;                  /* Zero through STYXRPC_MAX_EXPORTS. */
    StyxRpcModuleChannels *registry;        /* Borrowed private registry when exports return channels. */
    StyxRpcControl *control;                /* Optional borrowed .upload and .state at the server root. */
} StyxRpcModuleSpec;

/* EN: Compile one mounted image. Copy entries and names, borrow callback contexts and registry.
 * Run server and callbacks on the owner. Destroy image after the last server using it.
 * RU: Собрать смонтированный образ. Копировать entries и имена, заимствовать контексты и реестр.
 * Сервер и колбэки работают у владельца. Освобождать образ после последнего сервера. */
StyxRpcStatus styxrpc_module_create(const StyxRpcModuleSpec *spec, StyxRpcModule **out);


/* EN: Release a quiescent image. All using servers must already be destroyed. NULL is accepted.
 * RU: Освободить остановленный образ после уничтожения всех его серверов. Допускается NULL. */
void styxrpc_module_destroy(StyxRpcModule *module);

/* EN: Copy an optional description before serving the module. A zero size clears it.
 * RU: Скопировать описание перед запуском сервера. Нулевой размер удаляет его. */
StyxRpcStatus styxrpc_module_set_info(StyxRpcModule *module, StyxRpcDisBytes info);

extern const StyxRpcTree styxrpc_module_tree; /* Serve with a created StyxRpcModule as context. */

#ifdef __cplusplus
}
#endif
#endif
