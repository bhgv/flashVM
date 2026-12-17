/* Copyright (c) 2026 bhgv
 * EN: Classify Player 9 string utilities for direct and reflected invocation.
 * RU: Распознавать строковые функции Player 9 для прямого вызова и рефлексии.
 */
#ifndef FVM_AVM2_URI_UTILITIES_HPP
#define FVM_AVM2_URI_UTILITIES_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget of a tick. */

namespace fvm_avm2
{
class Activation; /* Uses the current script's coercion and work budget. */

/* EN: Match a counted public name in the approved package.
 * RU: Найти открытое имя с длиной в разрешённом пакете. */
GlobalNative uri_utility(const FVM_Value &name, unsigned int packages);
bool is_uri_utility(GlobalNative id);
const char *uri_utility_name(GlobalNative id);


/* [GC:] EN: Decode the rooted counted string with the multibyte URI codec.
 * RU: Декодировать удерживаемую строку с длиной многобайтовым кодеком URI. */
FVM_Result unescape_multibyte(FVM_Context *context, FVM_ExecutionWorkScope &work,
                             const FVM_Value &text, FVM_Value &out);
}
#endif
