/* Copyright (c) 2027 bhgv
 * EN: Render a retained FlashVM model into a host-visible GLES3 texture.
 * RU: Вывести сохранённую модель FlashVM в доступную хосту текстуру GLES3.
 */
#ifndef FLASHVM_MODEL_TEXTURE_H
#define FLASHVM_MODEL_TEXTURE_H
#include "flashvm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_ModelTexture FVM_ModelTexture; /* Host-owned renderer / Рендерер хоста. */


/* EN: With the host EGL GLES3 context current, open a private shared
 * producer. The display and original context must outlive *out. The owner
 * serializes open/draw/close on that thread. No swap or host GL state change.
 * FVM_UNSUPPORTED on unavailable sharing or build, out unchanged on failure.
 * RU: При текущем контексте EGL GLES3 открыть отдельный общий производитель.
 * Дисплей и исходный контекст живут дольше *out. Владелец последовательно
 * открывает, рисует и закрывает в этом потоке. Без swap и изменения состояния
 * GL хоста. FVM_UNSUPPORTED без поддержки, при отказе out неизменен. */
FVM_API FVM_Result fvm_model_texture_open(FVM_ModelTexture **out);


/* [GC:] EN: Draw the retained model of a live rooted BitmapData on the
 * idle VM owner, in the same host context as open. Borrow camera[5] as
 * yaw/pitch degrees, radius, centre X/Y in top-down bitmap pixels. wire is
 * 0 or 1. On success rebind *texture to GL_TEXTURE_2D after return, sample
 * RGBA8 with v=1 at the top. Do not edit or delete the name. Its contents
 * expire on the next draw attempt or close. No CPU readback or BitmapData
 * modification. No software fallback. Driver work may block.
 * RU: Вывести модель живого удерживаемого BitmapData в свободном потоке
 * владельца VM при том же контексте хоста. camera[5] задаёт углы yaw/pitch
 * в градусах, радиус и центр X/Y в пикселях сверху вниз. wire равен 0 или 1.
 * При успехе заново привязать *texture как GL_TEXTURE_2D, читать RGBA8 с v=1
 * сверху. Не менять и не удалять имя. Содержание доступно до следующей
 * попытки вывода либо закрытия. Без чтения в CPU, изменения BitmapData и
 * перехода на CPU. Драйвер может блокировать поток. */
FVM_API FVM_Result fvm_model_texture_draw(FVM_ModelTexture *renderer,
    FVM_Context *context, FVM_Object *bitmap, const double *camera, int wire, unsigned int *texture);


/* EN: Release the renderer and all its GL names before destroying the host
 * context. Null is harmless. Stop sampling and detach the borrowed texture first.
 * RU: Освободить рендерер и все его имена GL до удаления контекста хоста.
 * Null допустим. Сначала завершить чтение и отвязать заимствованную текстуру. */
FVM_API void fvm_model_texture_close(FVM_ModelTexture *renderer);

#ifdef __cplusplus
}
#endif
#endif
