/* Copyright (c) 2026 bhgv
 * EN: Exchange fullscreen requests and confirmed display geometry with the owner.
 * RU: Обмен запросами полноэкранного режима и подтверждёнными размерами с владельцем.
 */
#ifndef FLASHVM_STAGE_FULLSCREEN_H
#define FLASHVM_STAGE_FULLSCREEN_H /* Optional C89 fullscreen host boundary. */
#include "flashvm/flashvm.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_STAGE_FULLSCREEN_QUERY 0U /* Query the display and window mode without changing either. */
#define FVM_STAGE_FULLSCREEN_ENTER 1U /* Ask the native window to enter fullscreen. */
#define FVM_STAGE_FULLSCREEN_LEAVE 2U /* Ask the native window to return to windowed mode. */


/* EN: Return confirmed state and monitor geometry from a native window.
 * RU: Вернуть подтверждённое состояние и размеры монитора нативного окна. */
typedef struct FVM_StageFullscreenDisplay
{
    unsigned int width;  /* Logical width of the monitor selected by the host. */
    unsigned int height; /* Logical height of that monitor. */
    int active;          /* Confirmed fullscreen mode, zero or one. */
} FVM_StageFullscreenDisplay;


/* EN: Return active rendering geometry, in Stage coordinates.
 * RU: Вернуть действующие параметры отрисовки в координатах Stage. */
typedef struct FVM_StageFullscreenView
{
    int active;     /* Host has confirmed fullscreen mode. */
    int cropped;    /* Fullscreen is active and the movie specified a source rectangle. */
    double x;       /* Left edge of the source rectangle. */
    double y;       /* Top edge of the source rectangle. */
    double width;   /* Source width, before scaling to the monitor. */
    double height;  /* Source height, before scaling to the monitor. */
} FVM_StageFullscreenView;

/* EN: Synchronously handle operation on the window owner. Write display on
 * success. While called, do not enter FlashVM or retain the output pointer.
 * Return FVM_UNSUPPORTED for an unavailable display or FVM_NOT_FOUND for a
 * denied or unconfirmed transition. userdata remains borrowed.
 * RU: Выполнить operation у владельца окна. При успехе заполнить display.
 * Не входить в FlashVM и не сохранять указатель вывода. При отсутствии экрана
 * вернуть FVM_UNSUPPORTED, при отказе или неподтверждённом переходе FVM_NOT_FOUND.
 * userdata остаётся заимствованным. */
typedef FVM_Result (*FVM_StageFullscreenHost)(unsigned int operation, FVM_StageFullscreenDisplay *display, void *userdata);


/* [GC:] EN: Bind an optional native window to the loaded AS3 Stage at an owner safe point.
 * Call after importing the root. A null host removes the binding.
 * Call sync_fullscreen to sample the window.
 * RU: Связать нативное окно с загруженным Stage AS3 в безопасной точке владельца.
 * Вызывать после импорта корня. Нулевой host снимает привязку.
 * Вызовите sync_fullscreen для опроса окна. */
FVM_API FVM_Result fvm_stage_set_fullscreen_host(FVM_Context *context, FVM_StageFullscreenHost host, void *userdata);


/* [GC:] EN: Poll the bound window and copy the current cropped presentation into view.
 * The next prepare_render delivers a pending mode-change event.
 * RU: Опросить окно и скопировать действующую область показа в view.
 * Следующий prepare_render доставит ожидающее событие смены режима. */
FVM_API FVM_Result fvm_stage_sync_fullscreen(FVM_Context *context, FVM_StageFullscreenView *view);

#ifdef __cplusplus
}
#endif
#endif
