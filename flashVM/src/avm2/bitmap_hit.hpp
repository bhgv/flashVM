/* Copyright (c) 2027 bhgv
 * EN: Shared pixel hit test for AVM2 and local extensions.
 * RU: Общая проверка пересечения для AVM2 и локальных расширений.
 */
#ifndef FVM_AVM2_BITMAP_HIT_HPP
#define FVM_AVM2_BITMAP_HIT_HPP
#include "../standard/bitmap_state.hpp"
class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Borrow live, rooted buffers. Supply integral relative coordinates,
 * a false result and the exact second bitmap dimensions when present.
 * RU: Передать живые удерживаемые буферы, целые относительные координаты,
 * результат false и точные размеры второго растра при его наличии.
 * EN: Clip box to first, then scan both sources using box's translated origin.
 * If second is null, only the first bitmap's alpha controls each hit.
 * RU: Обрезать box по first и проверить растр с учётом сдвига box. При
 * отсутствии second проверять только альфу первого изображения. */
FVM_Result bitmap_overlap(FVM_ExecutionWorkScope &work, const FVM_BitmapState &first, unsigned int threshold,
                   const double *box, const FVM_BitmapState *second, unsigned int second_threshold, FVM_Value &out);
}
#endif
