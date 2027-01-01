/* Copyright (c) 2027 bhgv
 * [GC:] EN: Shared BitmapData transfer without guest coercion.
 * RU: Общий перенос пикселей BitmapData без скриптового преобразования.
 */
#ifndef FVM_BITMAP_TRANSFER_HPP
#define FVM_BITMAP_TRANSFER_HPP
#include "bitmap_state.hpp"
class FVM_ExecutionWorkScope;


/* [GC:] EN: Copy from live input and optional mask into rooted self.
 * Borrow XYWH box, destination XY and mask origin XY. With work, charge
 * clipped visits and request presentation before any store. Limit temporary
 * pixels to budget bytes. No user callbacks. Return a public FVM status.
 * RU: Копировать input с необязательной маской в закреплённый self.
 * Заимствовать прямоугольник XYWH, точку вывода и начало маски XY.
 * При work учесть видимые пиксели и запросить показ до записи. Лимит
 * временных данных budget байт. Без вызовов гостя. Вернуть код FVM. */
FVM_Result fvm_bitmap_transfer(FVM_Object &self, const FVM_BitmapState &input,
    const FVM_BitmapState *alpha, const double *box, const double *destination,
    const double *alpha_point, bool merge, size_t budget, FVM_ExecutionWorkScope *work);


/* [GC:] EN: Fill the rounded XYWH box on a live rooted target. Optional
 * work charges clipped pixels before publishing the edit. Return FVM status.
 * RU: Залить округлённый XYWH закреплённого растра. При work учитывать
 * видимую площадь до публикации. Вернуть код FVM. */
FVM_Result fvm_bitmap_fill_box(FVM_Object &bitmap, const double *box, uint32_t color,
    FVM_ExecutionWorkScope *work);
#endif
