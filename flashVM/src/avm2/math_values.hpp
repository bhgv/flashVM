/* Copyright (c) 2026 bhgv
 * EN: Share the AS3 Number extremum operation with typed geometry.
 * RU: Использовать операцию экстремума Number AS3 в типизированной геометрии.
 */
#ifndef FVM_AVM2_MATH_VALUES_HPP
#define FVM_AVM2_MATH_VALUES_HPP

namespace fvm_avm2
{


/* EN: Select the AS3 minimum or maximum, propagating NaN and signed zero.
 * RU: Выбрать минимум или максимум AS3 с учётом NaN и знака нуля. */
double math_extremum(double left, double right, bool minimum);
}
#endif
