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


/* [GC:] EN: Import a VFS snapshot from the paired root. Borrow the receiver,
 * argc arguments (bitmap, Base64) and unused state. Return a face count in
 * out or zero on refusal. Only the movie owner may run the synchronous call.
 * RU: Импортировать снимок VFS из корневого фильма. Заимствовать получателя,
 * argc аргументов (bitmap, Base64) и неиспользуемый state. В out записать
 * число граней либо ноль при отказе. Синхронно в потоке владельца фильма. */
FVM_Result fvm_styxrpc_player_preview_glb(FVM_Context *context, FVM_Object *receiver,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *state);


/* [GC:] EN: Same paired owner, bitmap and payload as preview_glb. On a
 * skinned model return the fitted skeleton instead of a static count in out.
 * RU: Те же владелец, bitmap и данные, что у preview_glb. Для сетки с костями
 * выдать в out скелет с параметрами нормировки вместо числа граней. */
FVM_Result fvm_styxrpc_player_preview_model_glb(FVM_Context *context, FVM_Object *receiver,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *state);


/* [GC:] EN: Require the same trusted owner, bitmap and payload as preview_model_glb.
 * Read the zero-based animation index in args[2]. No bitmap writes.
 * RU: Владелец, bitmap и данные как у preview_model_glb. Номер движения
 * с нуля в args[2]. Без записи в bitmap. */
FVM_Result fvm_styxrpc_player_preview_motion_glb(FVM_Context *context, FVM_Object *receiver,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *state);


/* [GC:] EN: Same ownership and result as preview_glb. Pass binary STL
 * in Base64 or an ASCII solid prefixed with !ASCII! as argument two.
 * RU: Владение и результат как у preview_glb. Второй аргумент содержит
 * двоичный STL в Base64 либо текст STL с префиксом !ASCII!. */
FVM_Result fvm_styxrpc_player_preview_stl(FVM_Context *context, FVM_Object *receiver,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *state);


/* [GC:] EN: Same arguments, ownership and result as preview_glb for polygon PLY.
 * RU: Те же параметры, владение и результат, что у preview_glb, для полигонов PLY. */
FVM_Result fvm_styxrpc_player_preview_ply(FVM_Context *context, FVM_Object *receiver,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *state);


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
