/* Copyright (c) 2026 bhgv
 * EN: Live transport, window and ActionScript dispatch for the native player.
 * RU: Обработка транспорта, окна и ActionScript штатного плеера.
 */
#ifndef FVM_STYXRPC_PLAYER_LOOP_H
#define FVM_STYXRPC_PLAYER_LOOP_H
#include "player_terminal.h"
#include "player_view.h"
#include "player_microphone.h"
#include "player_audio.h"
#include "player_camera.h"
#include "player_input.h"
#include <signal.h>

/* EN: Run the owner until its peer or window closes. Return nonzero on failure.
 * RU: Запускать владельца до закрытия соединения или окна. Вернуть ненулевое при ошибке. */
int fvm_styxrpc_player_loop(StyxRpcServer *, FVM_StyxRpcPlayback *, FVM_PairedView *,
    StyxRpcTerminal *, FVM_PairedMicrophone *, FVM_PairedAudio *, FVM_PairedCamera *, FVM_PairedInput *, const volatile sig_atomic_t *stopping);

#endif
