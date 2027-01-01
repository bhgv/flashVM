/* Copyright (c) 2027 bhgv
 * EN: Shared draw of the rooted BitmapData model, after camera validation.
 * RU: Общий вывод удерживаемой модели BitmapData после проверки камеры.
 */
#ifndef FVM_BITMAP_MODEL_RENDER_HPP
#define FVM_BITMAP_MODEL_RENDER_HPP
#include "../capi/preview_mesh.hpp"
#include "../core/execution_work_scope.hpp"

namespace fvm_avm2
{
/* [GC:] EN: Render target's retained geometry with a previously validated
 * camera on the owner thread; wire selects edges and cpu_wire allows CPU fallback. Charge
 * work, publish completed pixels and write the standard path code to out.
 * Caller holds the target root. No guest calls. RU: Вывести модель target
 * проверенной камерой в потоке владельца; wire выбирает рёбра, cpu_wire разрешает CPU. Учесть
 * work, опубликовать готовые пиксели и код пути в out. Вызывающий удерживает
 * target; без вызова гостя. */
FVM_Result draw_preview_model(FVM_Object &target, const FvmPreviewCamera &camera,
    bool wire, FVM_ExecutionWorkScope &work, FVM_Value &out, bool cpu_wire = false);
}
#endif
