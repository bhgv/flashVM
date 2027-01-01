/* Copyright (c) 2027 bhgv
 * EN: Native host model import into the existing BitmapData preview renderer.
 * RU: Нативный импорт модели хоста в действующий просмотр BitmapData.
 */
#ifndef FLASHVM_MODEL_PREVIEW_H
#define FLASHVM_MODEL_PREVIEW_H
#include "value.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_MODEL_PREVIEW_DEFAULT_SCENE ((size_t)-1) /* Declared GLB default / Сцена default GLB. */
#define FVM_MODEL_PREVIEW_RGB_MAX 0xffffffUL /* 24-bit RGB / 24-битный RGB. */


/* [GC:] EN: Import one trusted complete GLB 2.0 scene into a live rooted
 * BitmapData of context, on its idle owner thread. data/size borrowed only
 * during the call, scene zero-based or DEFAULT_SCENE, rgb one flat RGB24 for
 * all faces. max_bytes bounds new transient parser/output/candidate payload,
 * further capped by the runtime memory limit; excludes input and old model.
 * Centre and uniformly normalize referenced positions to the preview unit
 * sphere, preserve winding and reuse setModel3D storage. No pixel mutation,
 * file/network I/O, texture evaluation, animation or guest calls. FVM_OK
 * includes an empty scene; failures preserve the old model and revision.
 * FVM_UNSUPPORTED without ModelIO or outside the supported scene/mesh profile.
 * RU: Импортировать доверенную полную сцену GLB 2.0 в живой удерживаемый
 * BitmapData контекста context в свободном потоке владельца. Заимствовать
 * data/size на вызов; scene с нуля либо DEFAULT_SCENE, rgb — общий RGB24.
 * max_bytes ограничивает новый пик памяти парсера/выхода/кандидата и лимитом
 * runtime; без входа и старой модели. Центрировать и нормировать используемые
 * позиции в единичную сферу, сохранить обход и хранилище setModel3D. Без
 * изменения пикселей, файловой/сетевой работы, текстур, анимации и вызова гостя.
 * FVM_OK также для пустой сцены; при отказе модель и номер неизменны.
 * FVM_UNSUPPORTED без ModelIO или вне поддерживаемого профиля. */
FVM_API FVM_Result fvm_bitmap_set_model_glb(FVM_Context *context, FVM_Object *bitmap,
    const void *data, size_t size, size_t scene, unsigned long rgb, size_t max_bytes);

#ifdef __cplusplus
}
#endif
#endif
