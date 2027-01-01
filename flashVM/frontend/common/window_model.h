/* Copyright (c) 2027 bhgv
 * EN: Paired window model presentation on the SDL owner.
 * RU: Показ модели в парном окне на потоке SDL. */
#ifndef FVM_WINDOW_MODEL_H
#define FVM_WINDOW_MODEL_H
#include "window.h"
#include "flashvm/stage3d_renderer.h"
#include "../../src/capi/model_texture_host.h"


/* [GC:] EN: Open an optional shared GLES producer with the SDL window.
 * RU: Открыть необязательный общий контекст GLES вместе с окном SDL. */
FVM_DesktopWindow *fvm_desktop_window_open_models(const char *, unsigned, unsigned, int);


/* EN: Return the current presentation code, zero for regular pixels.
 * RU: Вернуть код вывода, ноль для обычных пикселей. */
int fvm_desktop_window_model_path(const FVM_DesktopWindow *);


/* [GC:] EN: Stage the next pose without modifying the exposed frame.
 * RU: Подготовить следующую позу без изменения видимого кадра. */
int fvm_desktop_window_model_stage(void *, FVM_Context *, FVM_Object *, const double *,
    int, int, int, unsigned, unsigned);


/* EN: Publish the staged pose with desktop planes of the same byte capacity.
 * RU: Показать подготовленную позу со слоями рабочего стола одинаковой ёмкости. */
int fvm_desktop_window_present_model(FVM_DesktopWindow *, const FVM_RasterSurface *, size_t,
    const FVM_RasterSurface *);
#endif
