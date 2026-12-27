/* Copyright (c) 2026 bhgv
 * EN: Bind standard cursor requests to the portable C API.
 * RU: Связать стандартный запрос курсора с переносимым C API.
 */
#ifndef FVM_AVM2_LIBRARY_CURSOR_HPP
#define FVM_AVM2_LIBRARY_CURSOR_HPP
#include "names.hpp"

namespace fvm_avm2
{
/* EN: Read class constants and versioned static members of Mouse.
 * RU: Прочитать константы и версионные статические члены Mouse. */
FVM_Result read_cursor_member(FVM_Context *, GlobalNative, const FVM_Value &, FVM_Value &);

/* EN: Write known Mouse members after validating the calling profile.
 * RU: Записать известные члены Mouse после проверки профиля вызывающего. */
FVM_Result write_cursor_member(FVM_Context *, const FVM_Value &, const FVM_Value &);
}
#endif
