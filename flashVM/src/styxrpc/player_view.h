/* Copyright (c) 2026 bhgv
 * EN: Optional paired-player presentation on the VM and Styx owner thread.
 * RU: Необязательная отрисовка парного плеера в потоке владельца VM и Styx.
 */
#ifndef FLASHVM_STYXRPC_PLAYER_VIEW_H
#define FLASHVM_STYXRPC_PLAYER_VIEW_H
#include "playback_clock.h"
#include "mux/bidir.h"

typedef struct FVM_PairedView FVM_PairedView; /* Owned native surface and optional SDL window. */
struct StyxClient;

/* EN: Verify requested build features and allocate a view, or return NULL.
 * RU: Проверить функции сборки и выделить представление либо вернуть NULL. */
FVM_PairedView *fvm_paired_view_create(int windowed, const char *capture);


/* EN: Select local or DisVM guest input, or suspend both during handover.
 * Local close, expose and resize remain host responsibilities. Owner only.
 * RU: Выбрать локальный/DisVM ввод либо отключить оба при переключении.
 * Закрытие, показ и размер окна остаются у хоста. Только владелец. */
void fvm_paired_view_input_route(FVM_PairedView *, int remote, int suspended);


struct DvmSdlInput;

/* EN: Borrow terminal publication for the view lifetime (owner only).
 * RU: Заимствовать публикацию терминала на срок view (владелец). */
void fvm_paired_view_terminal_input(FVM_PairedView *, struct DvmSdlInput *);


/* EN: Detach terminal input before a movie-generation reader can open.
 * RU: Отвязать терминальный ввод до открытия читателя нового поколения. */
void fvm_paired_view_input_epoch(FVM_PairedView *, unsigned long epoch);



/* EN: Install window services and borrow the asset VFS for the movie's lifetime.
 * RU: Подключить оконные службы и заимствовать VFS ресурсов на время жизни фильма. */
FVM_Result fvm_paired_view_install_input(FVM_PairedView *, FVM_Context *, struct StyxClient *);

/* EN: Read the owner serial for native input or a newly presented hit tree.
 * RU: Прочитать номер новых событий ввода или показанного дерева попаданий. */
unsigned long fvm_paired_view_activity(const FVM_PairedView *);


/* [GC:] EN: On the window owner, report queued input or a pending presentation
 * that should run before heap maintenance. A null or headless view is idle.
 * RU: На владельце окна проверить ввод и показ, имеющие приоритет над GC.
 * При отсутствии окна вернуть ноль. */
int fvm_paired_view_busy(const FVM_PairedView *view);


/* EN: Mark non-versioned presentation dirty after an owner callback changes the display.
 * RU: Отметить показ без номера ревизии для перерисовки после изменения сцены. */
void fvm_paired_view_invalidate(FVM_PairedView *);

/* EN: Apply ready native input, dispatch AS and present newly published revisions.
 * Return 1 to continue, 0 on window close and -1 on failure. NULL is headless.
 * RU: Применить готовый ввод, выполнить AS и показать новые снимки.
 * Вернуть 1 для продолжения, 0 при закрытии и -1 при отказе. NULL означает режим без окна. */
int fvm_paired_view_step(FVM_PairedView *view, FVM_StyxRpcPlayback *playback,
    FVM_PlaybackDispatch dispatch, void *state, int advanced, int *wait_ms);

/* EN: Retain borrowed transport inputs until watch is cleared with NULL mux.
 * RU: Использовать заимствованный транспорт до снятия наблюдения через NULL mux. */
void fvm_paired_view_watch(FVM_PairedView *, PhyBidir *, unsigned lane_id, RemotePhy *);

/* EN: Sleep on the SDL owner when a window exists. Return 2 if still headless,
 * 1 after waiting, 0 on close, or -1 on error.
 * RU: Ждать в потоке SDL при наличии окна. Вернуть 2 без окна, 1 после
 * ожидания, 0 при закрытии или -1 при ошибке. */
int fvm_paired_view_wait(FVM_PairedView *, int wait_ms);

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
