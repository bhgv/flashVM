/* Copyright (c) 2027 bhgv
 * [GC:] EN: Shared static scene import for trusted host entry points.
 * RU: Общий импорт статической сцены для доверенных точек входа хоста.
 */
#ifndef FVM_MODEL_PREVIEW_PRIVATE_HPP
#define FVM_MODEL_PREVIEW_PRIVATE_HPP
#include "../standard/bitmap_state.hpp"

#define FVM_PREVIEW_STL_TEXT_LIMIT 131072U /* DisVM text bytes / Текст DisVM в байтах. */
#define FVM_PREVIEW_STL_HEADER 84U /* Header and count / Заголовок и счётчик. */
#define FVM_PREVIEW_STL_RECORD 50U /* One binary facet / Одна двоичная грань. */
#define FVM_PREVIEW_STL_LIMIT (FVM_PREVIEW_STL_HEADER + FVM_PREVIEW_STL_RECORD*FVM_PREVIEW_FACES) /* Bytes / Байты. */


/* [GC:] EN: The caller holds a live writable bitmap in context and stable GLB
 * data of size bytes. With colors use material RGB where present and rgb
 * elsewhere. Otherwise use flat rgb. Decode within budget and publish
 * atomically. Allow an empty scene to clear geometry only with allow_empty.
 * No VM reentry, I/O or collection. Return a public FVM status.
 * RU: Владелец удерживает живой bitmap в context и data из size байт GLB.
 * С colors применять материал при наличии и rgb иначе, без colors только
 * rgb. Декодировать scene в пределах budget байт и опубликовать
 * целиком. Пустая сцена очищает сетку только при allow_empty. Без входа
 * в VM, ввода-вывода и сборки мусора. Вернуть код FVM. */
FVM_Result fvm_preview_import_glb(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, size_t scene, unsigned long rgb, size_t budget, bool allow_empty,
    bool colors = false);


/* [GC:] EN: Borrow size bytes of binary or ASCII STL (text=true) for a live bitmap owned by
 * context. Normalize once and publish opaque rgb under budget bytes. Return
 * a status without replacing the old mesh on any failure. Owner thread only.
 * RU: Заимствовать size байт двоичного либо ASCII STL (text=true) для живого bitmap контекста context.
 * Нормировать и опубликовать с цветом rgb в пределах budget. При отказе
 * сохранить старую сетку. Только в потоке владельца. */
FVM_Result fvm_preview_import_stl(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, unsigned long rgb, size_t budget, bool text = false);


/* [GC:] EN: Borrow a rooted writable bitmap and size stable PLY bytes from
 * the context owner. Decode opaque polygons within budget, using rgb when
 * colors are absent. Return FVM status and publish only on success.
 * RU: Заимствовать закреплённый bitmap и size байтов PLY у владельца
 * context. Разобрать непрозрачные грани в пределах budget, без цветов
 * взять rgb. Вернуть код FVM, заменить модель лишь при успехе. */
FVM_Result fvm_preview_import_ply(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, unsigned long rgb, size_t budget);
#endif
