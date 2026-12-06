/* Copyright (c) 2026 bhgv
 * EN: ActionScript bindings for mounted Styx files and typed module calls.
 * RU: Привязки ActionScript для смонтированных файлов Styx и типизированных вызовов.
 */
#ifndef FLASHVM_STYXRPC_SESSION_H
#define FLASHVM_STYXRPC_SESSION_H
#include "value.h"
#include "styxrpc/launch.h"
#include "styxrpc/vfs_client.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_STYXRPC_SCRIPT_BYTES 2048U /* Maximum bytes in one AS file transfer. */
#define FVM_STYXRPC_ABSOLUTE_PATH (STYXRPC_VFS_PATH_MAX + 2U) /* Leading slash and NUL. */

typedef struct FVM_StyxRpcSession
{
    struct StyxClient *client;  /* Borrowed mounted Styx session. */
    StyxRpcProgram program;     /* Copied reverse authority selected by the host. */
    struct FVM_StyxRpcMovies *movies; /* Optional borrowed owner routes for scoped typed calls. */
    int bound;                  /* One-shot registration, even after close. */
    char cwd[FVM_STYXRPC_ABSOLUTE_PATH]; /* Canonical absolute working path for ordinary VFS calls. */
} FVM_StyxRpcSession;


/* [GC:] EN: Create a fresh AS object for a zero-initialized host binding.
 * RU: Создать новый объект AS для обнулённой привязки хоста. */
FVM_API FVM_Result fvm_styxrpc_session_bind(FVM_Context *context, FVM_StyxRpcSession *binding,
    struct StyxClient *client, const StyxRpcProgram *program, FVM_Value *object);


/* EN: Disarm the binding while leaving client ownership with the host.
 * RU: Отключить привязку, сохранив владение client у хоста. */
FVM_API void fvm_styxrpc_session_close(FVM_StyxRpcSession *binding);

#ifdef __cplusplus
}
#endif
#endif
