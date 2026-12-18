/* Copyright (c) 2026 bhgv
 * EN: Player-only registration of a credited terminal shared by both script engines.
 * RU: Регистрация общего терминала для обоих движков в штатном плеере.
 */
#ifndef FLASHVM_STYXRPC_PLAYER_TERMINAL_H
#define FLASHVM_STYXRPC_PLAYER_TERMINAL_H
#include "styxrpc/unibus_terminal.h"
#include "flashvm/value.h"


/* EN: Publish the terminal service on .unibus, borrowing terminal through server shutdown.
 * RU: Опубликовать терминал в .unibus, заимствуя terminal до закрытия сервера. */
int fvm_styxrpc_player_publish_terminal(StyxRpcServer *server, StyxRpcTerminal *terminal);


/* EN: Install styxTerminal on the fresh FlashVM owner and borrow terminal through context destroy.
 * RU: Установить styxTerminal у нового владельца FlashVM и заимствовать terminal до закрытия. */
FVM_Result fvm_styxrpc_player_terminal(FVM_Context *context, StyxRpcTerminal *terminal);


/* EN: Check if the current movie uses the owner event loop.
 * RU: Проверить, перешёл ли текущий фильм на цикл событий владельца. */
int fvm_styxrpc_player_terminal_enabled(FVM_Context *);

/* EN: Dispatch one owner turn to the installed callback or the root's AVM1 method.
 * RU: Передать один проход владельца установленному обработчику или методу корня AVM1. */
FVM_Result fvm_styxrpc_player_terminal_event(FVM_Context *, FVM_Object *root, FVM_Value *out, int *avm2);

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Verify a borrowed function belongs to the current AVM2 owner.
 * RU: Проверить принадлежность заимствованной функции владельцу AVM2. */
int fvm_styxrpc_player_avm2_callback(FVM_Context *, const FVM_Value *callback);

/* EN: Run that callback for one owner turn and return its delay hint or failure.
 * RU: Выполнить один проход обработчика и вернуть задержку или ошибку. */
FVM_Result fvm_styxrpc_player_avm2_turn(FVM_Context *, const FVM_Value *callback, FVM_Value *out);

#ifdef __cplusplus
}
#endif

#endif
