/* Copyright (c) 2026 bhgv
 * EN: Share the counted UTF-16 conversion used by native String methods.
 * RU: Переиспользовать преобразование UTF-16 с известной длиной из методов String.
 */
#ifndef FVM_AVM2_STRING_RANGES_HPP
#define FVM_AVM2_STRING_RANGES_HPP
#include "../details/vector.hpp"
#include "flashvm/value.h"

namespace fvm_avm2
{
class Script; /* Calling movie context and execution budget. */
typedef fvm_detail::vector<unsigned int> Units; /* Copied UTF-16 code units, including lone surrogates. */


/* EN: Append text within the unit limit, charging the work budget in script.
 * RU: Дописать text в пределах limit и учесть работу в бюджете script. */
FVM_Result decode_text(Script &script, const FVM_Value &text, size_t limit, Units &units);

/* EN: Index a validated ASCII span with the AS3 charCodeAt numeric rules.
 * RU: Прочитать код из проверенного ASCII-буфера по числовым правилам charCodeAt. */
double ascii_char_code(const char *text, size_t length, double index);


/* [GC:] EN: Encode units in [begin, end) as a counted, context-owned string in out.
 * RU: Закодировать units из [begin, end) в строку контекста с известной длиной, записать её в out. */
FVM_Result encode_text(Script &script, const Units &units, size_t begin, size_t end, FVM_Value &out);
}
#endif
