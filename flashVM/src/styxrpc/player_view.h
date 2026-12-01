/* Copyright (c) 2026 bhgv
 * EN: Optional paired-player presentation on the VM and Styx owner thread.
 * RU: Необязательная отрисовка парного плеера в потоке владельца VM и Styx.
 */
#ifndef FLASHVM_STYXRPC_PLAYER_VIEW_H
#define FLASHVM_STYXRPC_PLAYER_VIEW_H
#include "playback_clock.h"

typedef struct FVM_PairedView FVM_PairedView; /* Owned native surface and optional SDL window. */

/* EN: Verify requested build features and allocate a view, or return NULL.
 * RU: Проверить функции сборки и выделить представление либо вернуть NULL. */
FVM_PairedView *fvm_paired_view_create(int windowed, const char *capture);


/* EN: Install the generic polled window input namespace into an uploaded movie.
 * RU: Установить общий интерфейс опроса оконного ввода в загруженный фильм. */
FVM_Result fvm_paired_view_install_input(FVM_PairedView *, FVM_Context *);

/* EN: Read the owner serial for native input or a newly presented hit tree.
 * RU: Прочитать номер новых событий ввода или показанного дерева попаданий. */
unsigned long fvm_paired_view_activity(const FVM_PairedView *);

/* EN: Poll native input, dispatch AS and present newly published revisions. Clamp wait_ms for window polling.
 * Return 1 to continue, 0 on window close and -1 on failure. NULL is headless.
 * RU: Принять ввод, выполнить AS и показать новые снимки. Ограничить wait_ms для опроса окна.
 * Вернуть 1 для продолжения, 0 при закрытии и -1 при отказе. NULL означает режим без окна. */
int fvm_paired_view_step(FVM_PairedView *view, FVM_StyxRpcPlayback *playback,
    FVM_PlaybackDispatch dispatch, void *state, int *wait_ms);

/* EN: Write the last movie to the configured PPM destination, or return one if disabled.
 * RU: Записать последний фильм в заданный PPM либо вернуть один, если снимок выключен. */
int fvm_paired_view_capture(FVM_PairedView *view, FVM_StyxRpcPlayback *playback);

/* EN: Set a transport wake on the owner for both render queues. Clear it before
 * destroying the transport; the callback only signals and performs no owner work.
 * RU: Установить у владельца сигнал транспорту для обеих очередей. Снять до
 * уничтожения транспорта. Колбэк подаёт сигнал и не выполняет работу владельца. */
void fvm_paired_view_notify(FVM_PairedView *, void (*notify)(void *), void *state);

/* EN: Release the owned view on the player thread. NULL is harmless.
 * RU: Освободить своё представление в потоке плеера. NULL допустим. */
void fvm_paired_view_destroy(FVM_PairedView *view);

#endif
