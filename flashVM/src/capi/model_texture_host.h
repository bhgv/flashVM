/* Copyright (c) 2027 bhgv
 * EN: Host-owned GLES texture entry points for the desktop compositor.
 * RU: Вывод в текстуру GLES, которой владеет компоновщик рабочего стола.
 */
#ifndef FVM_MODEL_TEXTURE_HOST_H
#define FVM_MODEL_TEXTURE_HOST_H
#include "flashvm/model_texture.h"

#ifdef __cplusplus
extern "C" {
#endif


#define FVM_MODEL_DIRTY 8 /* EN: New pose needs a complete capture / RU: Нужна полная запись позы. */


/* EN: Test the dirty flag and optionally acknowledge a completed root capture.
 * RU: Проверить признак новой позы и при необходимости подтвердить запись корня. */
int fvm_model_texture_dirty(FVM_Context *context, int acknowledge);


/* EN: Enable presentation only for an active compositor (4 hardware, 5 diagnostic).
 * RU: Разрешить вывод лишь с активным компоновщиком (4 GPU, 5 диагностика). */
void fvm_model_texture_route(FVM_Context *context, int path);


/* EN: Report the actual shared producer. Null and software return zero.
 * RU: Определить тип общего рендерера. При null или программном выводе вернуть ноль. */
int fvm_model_texture_hardware(const FVM_ModelTexture *renderer);


/* [GC:] EN: Same owner, camera and wire rules as fvm_model_texture_draw.
 * The current EGL host must bind a writable level-zero GL_TEXTURE_2D
 * with the bitmap's dimensions and RGBA8 format. On success rebind before
 * sampling, v=1 at the top. On error discard the contents. Never takes ownership.
 * RU: Владелец, камера и каркас как у fvm_model_texture_draw. В контексте
 * EGL хоста привязать доступный для записи уровень 0 GL_TEXTURE_2D формата
 * RGBA8 размера растра. После успеха привязать снова, верх при v=1.
 * При ошибке содержимое не использовать. Владение не передаётся. */
FVM_Result fvm_model_texture_draw_bound(FVM_ModelTexture *renderer, FVM_Context *context,
    FVM_Object *bitmap, const double *camera, int wire);

#ifdef __cplusplus
}
#endif
#endif
