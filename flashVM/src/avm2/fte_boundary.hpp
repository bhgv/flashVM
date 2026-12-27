/* Copyright (c) 2026 bhgv
 * EN: Shared native method name mapping for TextBlock navigation.
 * RU: Общее сопоставление имён нативных методов навигации TextBlock.
 */
#ifndef FVM_AVM2_FTE_BOUNDARY_HPP
#define FVM_AVM2_FTE_BOUNDARY_HPP
#include "fte_boundary.h"

namespace fvm_avm2
{


/* EN: Resolve a declared method name to its operation; leave kind unchanged
 * on a miss. RU: Определить операцию метода по имени; при промахе kind неизменен. */
bool fte_boundary_method(const FVM_Value &name, FVM_FTEBoundaryKind &kind);
}
#endif
