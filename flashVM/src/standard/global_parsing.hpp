/* FlashVM: Built-in ActionScript objects: global parsing.
 * File: src/standard/global_parsing.hpp.
 */

#ifndef FVM_GLOBAL_PARSING_HPP
/* Define FVM GLOBAL PARSING HPP constant or compilation switch. */
#define FVM_GLOBAL_PARSING_HPP
#include "flashvm/value.h"

class FVM_ExecutionWorkScope; /* Optional shared budget for counted parsing. */


/* EN: Parse a counted integer prefix; radix is in UInt32 or Int32 range.
 * RU: Прочитать целый префикс с учётом длины; radix в диапазоне UInt32 или Int32. */
FVM_Result fvm_parse_integer_text(const FVM_Value &, double radix, bool legacy_octal,
                                  FVM_ExecutionWorkScope *, FVM_Value &);


/* EN: Parse the longest decimal prefix with bounds and optional work charging.
 * RU: Прочитать самый длинный десятичный префикс с проверкой границ и бюджета. */
FVM_Result fvm_parse_decimal_text(FVM_Context *, const FVM_Value &, FVM_ExecutionWorkScope *, FVM_Value &);


/* Parse builtin int. */
FVM_Result fvm_builtin_parse_int(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* Parse builtin float. */
FVM_Result fvm_builtin_parse_float(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* Implement builtin string for this subsystem. */
FVM_Result fvm_builtin_string(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
#endif
