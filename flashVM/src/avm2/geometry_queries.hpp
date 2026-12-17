/* Copyright (c) 2026 bhgv
 * EN: Expose typed geometry operations with Player 9 Number semantics.
 * RU: Предоставлять операции типизированной геометрии по правилам Number в Player 9.
 */
#ifndef FVM_AVM2_GEOMETRY_QUERIES_HPP
#define FVM_AVM2_GEOMETRY_QUERIES_HPP
#include "names.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Evaluate a Rectangle query on rooted target and converted args.
 * Return FVM_NOT_FOUND for a method handled by the shared geometry adapter.
 * RU: Выполнить запрос к удерживаемому Rectangle с приведёнными args.
 * Вернуть FVM_NOT_FOUND для метода, который выполняет общий адаптер геометрии. */
FVM_Result rectangle_query(FVM_Object &target, const FVM_Value &name, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Scale a rooted Point to length, preserving it when unordered or zero.
 * RU: Нормировать удерживаемый Point до length и сохранить точку при нулевой длине или NaN. */
FVM_Result normalize_point(FVM_Object &point, double length, FVM_Value &out);
}
#endif
