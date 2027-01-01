/* Copyright (c) 2027 bhgv
 * [GC:] EN: Shared static scene import for trusted host entry points.
 * RU: Общий импорт статической сцены для доверенных точек входа хоста.
 */
#ifndef FVM_MODEL_PREVIEW_PRIVATE_HPP
#define FVM_MODEL_PREVIEW_PRIVATE_HPP
#include "../standard/bitmap_state.hpp"


/* [GC:] EN: The caller holds a live writable bitmap in context and stable GLB
 * data of size bytes. Decode scene with flat rgb under budget bytes and publish
 * atomically. Allow an empty scene to clear geometry only with allow_empty.
 * No VM reentry, I/O or collection. Return a public FVM status.
 * RU: Владелец удерживает живой bitmap в context и data из size байт GLB.
 * Декодировать scene с цветом rgb в пределах budget байт и опубликовать
 * целиком. Пустая сцена очищает сетку только при allow_empty. Без входа
 * в VM, ввода-вывода и сборки мусора. Вернуть код FVM. */
FVM_Result fvm_preview_import_glb(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, size_t scene, unsigned long rgb, size_t budget, bool allow_empty);
#endif
