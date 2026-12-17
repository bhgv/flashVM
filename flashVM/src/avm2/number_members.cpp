/* Copyright (c) 2026 bhgv
 * EN: Expose numeric constants and format primitive Number, int and uint values.
 * RU: Предоставить числовые константы и форматировать значения Number, int и uint.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/numeric_constants.h"
#include "../standard/parsing_constants.h"
#include "flashvm/standard.h"
#include <cmath>
#include <limits>

namespace fvm_avm2
{
namespace
{


#include "number_format.inc"


/* EN: Format the integer part of a finite value in a checked nondecimal radix.
 * Copy the counted stack buffer into managed string storage before returning.
 * RU: Вывести целую часть конечного числа в проверенном недесятичном основании.
 * Перед возвратом скопировать строку известной длины из стека в управляемую память. */
FVM_Result format_radix(FVM_Context *context, double value, unsigned int radix, FVM_Value &out)
{
    const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    char text[std::numeric_limits<double>::max_exponent + 1];
    size_t position = sizeof(text);
    double magnitude = std::floor(std::fabs(value));
    do
    {
        const unsigned int digit = static_cast<unsigned int>(std::fmod(magnitude, radix));
        if (!position || digit >= radix)
        {
            return FVM_ERROR;
        }
        text[--position] = digits[digit];
        magnitude = std::floor(magnitude / radix);
    } while (magnitude);
    if (value < 0)
    {
        text[--position] = '-';
    }
    FVM_Value buffer;
    const FVM_Result result = fvm_value_string_bytes(&buffer, text + position, sizeof(text) - position);
    return result == FVM_OK ? fvm_value_to_string(context, &buffer, &out) : result;
}
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
FVM_Result read_number_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out)
{
    if (id != NativeNumber && id != NativeInt && id != NativeUInt)
    {
        return FVM_NOT_FOUND;
    }
    double value;
    if (core_name(key, "MIN_VALUE"))
    {
        value = id == NativeNumber ? std::numeric_limits<double>::denorm_min() :
            id == NativeInt ? FVM_INT32_MIN_NUMBER : 0;
    }
    else if (core_name(key, "MAX_VALUE"))
    {
        value = id == NativeNumber ? std::numeric_limits<double>::max() :
            id == NativeInt ? FVM_INT32_MAX_NUMBER : FVM_UINT32_MAX_NUMBER;
    }
    else if (id == NativeNumber && core_name(key, "NaN"))
    {
        value = std::numeric_limits<double>::quiet_NaN();
    }
    else if (id == NativeNumber && core_name(key, "POSITIVE_INFINITY"))
    {
        value = std::numeric_limits<double>::infinity();
    }
    else if (id == NativeNumber && core_name(key, "NEGATIVE_INFINITY"))
    {
        value = -std::numeric_limits<double>::infinity();
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_number(&out, value);
    return FVM_OK;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
size_t number_member_arity(const FVM_Value &key)
{
    if (core_name(key, "toString") || decimal_format(key) != NoDecimalFormat)
    {
        return 1;
    }
    return core_name(key, "valueOf") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_number_member(const FVM_Value &receiver, const FVM_Value &key,
                                         size_t count, const FVM_Value *args, FVM_Value &out)
{
    const size_t arity = number_member_arity(key);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = script_.context;
    if (count > arity)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of numeric method arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!arity)
    {
        out = receiver;
        return FVM_OK;
    }
    const DecimalFormat format = decimal_format(key);
    if (format != NoDecimalFormat)
    {
        /* Omitting the argument uses decimal conversion for toPrecision and
         * zero fractional digits for the other two methods. */
        if (format == SignificantDecimal && (!count || args[0].type == FVM_VALUE_UNDEFINED))
        {
            return fvm_value_to_string(context, &receiver, &out);
        }
        FVM_Value digits;
        fvm_value_number(&digits, 0);
        if (count)
        {
            digits = args[0];
        }
        const FVM_Result result = coerce_operand(digits, IntType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        const bool precision = format == SignificantDecimal;
        if (digits.number < (precision ? 1 : 0) ||
            digits.number > (precision ? FVM_AVM2_SIGNIFICANT_DIGITS_MAX : FVM_AVM2_FRACTION_DIGITS_MAX))
        {
            return raise_error(context, NativeRangeError, "Invalid number of decimal digits", FVM_AVM2_NUMBER_FORMAT_RANGE);
        }
        return format_decimal(context, receiver, format, static_cast<unsigned int>(digits.number), out);
    }
    unsigned int radix = FVM_PARSING_RADIX_DECIMAL;
    if (count)
    {
        FVM_Value argument = args[0];
        const FVM_Result result = coerce_operand(argument, IntType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        if (argument.number < FVM_PARSING_RADIX_MIN || argument.number > FVM_PARSING_RADIX_MAX)
        {
            return raise_error(context, NativeRangeError, "The radix argument must be between 2 and 36",
                               FVM_AVM2_NUMBER_RADIX_ERROR);
        }
        radix = static_cast<unsigned int>(argument.number);
    }
    const double value = receiver.number;
    if (radix == FVM_PARSING_RADIX_DECIMAL || value != value ||
        std::fabs(value) == std::numeric_limits<double>::infinity())
    {
        return fvm_value_to_string(context, &receiver, &out);
    }
    return format_radix(context, value, radix, out);
}
}
