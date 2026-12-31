/* Copyright (c) 2026 bhgv
 * EN: Attach an explicitly delegated DisVM producer to an existing SDL window.
 * RU: Присоединить явно выданный DisVM-провайдер к существующему окну SDL.
 */
#ifndef FLASHVM_FRONTEND_WINDOW_DVI1_H
#define FLASHVM_FRONTEND_WINDOW_DVI1_H
#include "window.h"
#include "input_sdl.h"


/* EN: Borrow source on owner until detachment/window close. Block native
 * guest delivery, update geometry origin. NULL removes the producer but never
 * enables native guest delivery. If binding faults, retain exclusive routing.
 * RU: Заимствовать источник до отвязки/закрытия окна. Запретить прямой ввод,
 * сохранить начало координат. NULL снимает провайдер, но не включает прямой
 * ввод. При ошибке привязки маршрут остаётся исключительным. */
void fvm_desktop_window_dvi1(FVM_DesktopWindow *view, DvmSdlInput *source,
    double origin_x, double origin_y);


/* EN: Synchronize SDL committed text admission on owner, not a VM callback.
 * Enable only while a delegated source and movie text focus are active.
 * RU: Синхронизировать подтверждённый текст SDL в потоке владельца.
 * Включать только при источнике и текстовом фокусе фильма. */
void fvm_desktop_window_dvi1_text(FVM_DesktopWindow *view, int enabled);
#endif
