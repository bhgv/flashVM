/* Copyright (c) 2027 bhgv
 * [GC:] EN: Atomic publication of native bind meshes for the paired viewer.
 * RU: Атомарная публикация исходной сетки для парного просмотрщика.
 */
#ifndef FVM_BITMAP_SKIN_IMPORT_HPP
#define FVM_BITMAP_SKIN_IMPORT_HPP
#include "../standard/bitmap_state.hpp"
#include "../core/execution_work_scope.hpp"

#define FVM_SKIN_FIT 5U         /* Center XYZ, radius, faces / Центр XYZ, радиус, грани. */
#define FVM_SKIN_BONE_ROW 9U    /* Name, parent, XYZ, XYZW / Имя, родитель, XYZ, XYZW. */
#define FVM_SKIN_DEFAULT_RGB 0x55c6cbUL /* Preview tint / Цвет просмотра. */

namespace fvm_avm2
{


/* [GC:] EN: On the movie owner, consume private skin in first-use order.
 * Fill the first five slots of row, then copy count scalars into out under
 * work. On failure keep bitmap unchanged. Caller roots bitmap across GC.
 * RU: В потоке owner принять skin в порядке первого использования точек.
 * Заполнить первые пять полей row, скопировать count значений в out с учётом
 * work. При отказе сохранить bitmap. Вызывающий удерживает bitmap при GC. */
FVM_Result publish_skin(FVM_Context &owner, FVM_BitmapState &bitmap, FvmBitmapSkin &skin,
    FVM_ExecutionWorkScope &work, FVM_Value *row, size_t count, FVM_Value &out);


/* [GC:] EN: Borrow size GLB bytes from the trusted owner. Charge work and
 * the remaining byte budget. Return the fitted joint table in out or leave
 * its zero sentinel on refusal. No file reads or guest callbacks.
 * RU: Заимствовать size байтов GLB у доверенного owner. Учесть work и бюджет
 * budget в байтах. Выдать суставы в out либо оставить ноль при отказе.
 * Без чтения файлов и вызовов гостя. */
FVM_Result import_glb_skin(FVM_Context &owner, FVM_BitmapState &bitmap, const void *data,
    size_t size, size_t budget, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Read animation index from size trusted GLB bytes in data.
 * Return a copied array in out within budget, preserving the current mesh.
 * RU: Прочитать анимацию index из size байт доверенного GLB data.
 * Выдать копию массива в out в пределах budget, сохраняя текущую сетку. */
FVM_Result import_glb_motion(FVM_Context &owner, const void *data, size_t size, size_t index,
    size_t budget, FVM_ExecutionWorkScope &work, FVM_Value &out);
}
#endif
