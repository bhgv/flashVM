/* Copyright (c) 2026 bhgv
 * EN: Opt-in owner callbacks for Player 9 services supplied by an embedding host.
 * RU: Подключаемые обработчики владельца для служб Player 9, предоставляемых хостом.
 */
#ifndef FLASHVM_PLAYER9_H
#define FLASHVM_PLAYER9_H
#include "value.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Select the native service whose arguments and result are described in the host reference.
 * RU: Выбрать нативную службу с аргументами и результатом из справки хоста. */
typedef enum FVM_Player9Operation
{
    FVM_PLAYER9_PRINT_START,    /* Select paper settings or cancel. */
    FVM_PLAYER9_PRINT_PAGE,     /* Capture the visible content of one page. */
    FVM_PLAYER9_PRINT_SEND,     /* Submit the captured pages. */
    FVM_PLAYER9_TEXT_TABLE,     /* Install an advanced antialiasing table. */
    FVM_PLAYER9_HEAP_DUMP,      /* Consume a diagnostic heap metadata snapshot. */
    FVM_PLAYER9_MM_EXECUTE,     /* Evaluate a command within a trusted authoring host. */
    FVM_PLAYER9_MM_END,         /* Commit or abandon the active authoring command. */
    FVM_PLAYER9_ACTIONS_LIST,   /* Read the registered custom action IDs. */
    FVM_PLAYER9_ACTIONS_GET,    /* Read the XML of one custom action. */
    FVM_PLAYER9_ACTIONS_ADD,    /* Register custom action XML under an ID. */
    FVM_PLAYER9_ACTIONS_REMOVE, /* Unregister an action ID. */
    FVM_PLAYER9_XMLUI_GET,      /* Read a property of the active authoring dialog. */
    FVM_PLAYER9_XMLUI_SET,      /* Change a property of the active authoring dialog. */
    FVM_PLAYER9_XMLUI_ACCEPT,   /* Accept the active authoring dialog. */
    FVM_PLAYER9_XMLUI_CANCEL,   /* Cancel the active authoring dialog. */
    FVM_PLAYER9_CLIPBOARD_TEXT, /* Copy one counted String during native input. */
    FVM_PLAYER9_SHOW_SETTINGS,  /* Present one settings panel for the requesting SWF. */
    FVM_PLAYER9_SYSTEM_EXIT,    /* Handle a standalone debugger's uint exit code. */
    FVM_PLAYER9_SYSTEM_PAUSE,   /* Admit a debugger's request to pause script scheduling. */
    FVM_PLAYER9_SYSTEM_RESUME,  /* Admit a debugger's request to resume script scheduling. */
    FVM_PLAYER9_CAPABILITIES_INTERNAL /* Read the host's opaque 32-bit capability word. */
} FVM_Player9Operation;


/* [GC:] EN: Consume the selected operation with borrowed args on the context owner.
 * Return UNSUPPORTED for unavailable services; on success return a value belonging to this context.
 * RU: Обработать операцию с заимствованными args в потоке владельца контекста.
 * Вернуть UNSUPPORTED для недоступной службы, при успехе вернуть значение этого контекста. */
typedef FVM_Result (*FVM_Player9Callback)(FVM_Context *context, FVM_Player9Operation operation,
                                         size_t count, const FVM_Value *args, FVM_Value *out, void *userdata);


/* EN: Install or clear the native owner callback. Userdata remains borrowed until replacement or teardown.
 * Call on the context owner between script turns; returns INVALID_ARGUMENT on invalid context,
 * ERROR during any Player 9 callback or active script evaluation.
 * RU: Установить или сбросить обработчик владельца. Userdata заимствован до замены или завершения.
 * Вызвать во владельце между исполнениями. Результат INVALID_ARGUMENT для неверного контекста,
 * ERROR в обработчике Player 9 или во время исполнения скрипта. */
FVM_API FVM_Result fvm_player9_set_callback(FVM_Context *context, FVM_Player9Callback callback, void *userdata);

#ifdef __cplusplus
}
#endif
#endif
