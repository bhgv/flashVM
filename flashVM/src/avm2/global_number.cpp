/* Copyright (c) 2026 bhgv
 * EN: Run AS3 numeric utilities with rooted arguments and counted parsing.
 * RU: Выполнить числовые функции AS3 с удерживаемыми аргументами и учётом длины строк.
 */
#include "global_number.hpp"
#include "activation.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../standard/global_parsing.hpp"
#include <limits>

namespace fvm_avm2
{
namespace
{
const char *const Utilities[] = {"parseInt", "parseFloat", "isNaN", "isFinite"}; /* In GlobalNative order. */
}


/* EN/RU: See global_number.hpp. / См. global_number.hpp. */
GlobalNative number_utility(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Utilities) / sizeof(*Utilities); ++i)
    {
        if (core_name(name, Utilities[i]))
        {
            return static_cast<GlobalNative>(NativeParseInt + i);
        }
    }
    return NoNative;
}


/* EN/RU: See global_number.hpp. / См. global_number.hpp. */
bool is_number_utility(GlobalNative id)
{
    return id >= NativeParseInt && id <= NativeIsFinite;
}


/* EN/RU: See global_number.hpp. / См. global_number.hpp. */
FVM_Result bind_number_utility(Script &script, GlobalNative id, FVM_Value &out)
{
    FVM_Value key;
    fvm_value_string(&key, Utilities[id - NativeParseInt]);
    return bind_core_method(script, script.global(), key, id == NativeParseInt ? 2 : 1, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_number_utility(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (!count || count > (id == NativeParseInt ? 2U : 1U))
    {
        return raise_error(script_.context, NativeArgumentError, "Wrong number of numeric utility arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool parse = id == NativeParseInt || id == NativeParseFloat;
    fvm_detail::vector<FVM_Value> values(1);
    values[0] = args[0];
    FVM_ValueVectorRootScope roots(script_.context, values);
    FVM_Result result = coerce_operand(values[0], parse ? StringType : NumberType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (id == NativeParseInt)
    {
        FVM_Value radix;
        fvm_value_number(&radix, 0);
        if (count == 2)
        {
            radix = args[1];
            result = coerce_operand(radix, UIntType, FVM_AVM2_NO_CLASS);
        }
        return result == FVM_OK ? fvm_parse_integer_text(values[0], radix.number, false, &script_.work, out) : result;
    }
    if (id == NativeParseFloat)
    {
        return fvm_parse_decimal_text(script_.context, values[0], &script_.work, out);
    }
    const double value = values[0].number;
    const double largest = std::numeric_limits<double>::max();
    fvm_value_boolean(&out, id == NativeIsNaN ? value != value : value >= -largest && value <= largest);
    return FVM_OK;
}
}
