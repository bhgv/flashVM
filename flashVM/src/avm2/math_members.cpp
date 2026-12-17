/* Copyright (c) 2026 bhgv
 * EN: Evaluate AS3 Math with AVM2 coercion and the context-local random state.
 * RU: Вычислять Math AS3 с преобразованиями AVM2 и генератором текущего контекста.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "math_values.hpp"
#include "../core/random.hpp"
#include <cmath>
#include <limits>

namespace fvm_avm2
{
/* EN: Select the extremum, preferring the correct sign when zeros compare equal.
 * RU: Выбрать экстремум с нужным знаком при равенстве двух нулей. */
double math_extremum(double current, double value, bool minimum)
{
    if (current != current || value != value)
    {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (value == 0 && current == 0)
    {
        const bool negative = minimum ? std::signbit(current) || std::signbit(value) :
            std::signbit(current) && std::signbit(value);
        return negative ? -0.0 : 0.0;
    }
    return (minimum ? value < current : value > current) ? value : current;
}


namespace
{


/* EN: Round ties toward positive infinity while retaining negative zero.
 * RU: Округлить середину к положительной бесконечности с сохранением минус нуля. */
double round_number(double value)
{
    if (value == 0 || value != value)
    {
        return value;
    }
    if (value < 0 && value >= -0.5)
    {
        return -0.0;
    }
    const double lower = std::floor(value);
    return value - lower >= 0.5 ? lower + 1 : lower;
}


/* EN: Handle AS3 pow's exceptional unit bases before calling libm.
 * RU: Обработать особые основания AS3 pow перед вызовом libm. */
double power_number(double base, double exponent)
{
    if (exponent != exponent ||
        (std::fabs(base) == 1 && std::fabs(exponent) == std::numeric_limits<double>::infinity()))
    {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return exponent == 0 ? 1 : std::pow(base, exponent);
}


typedef double (*Unary)(double);
typedef double (*Binary)(double, double);


/* EN: Select a unary primitive by its counted method name.
 * RU: Выбрать унарную операцию по имени с заданной длиной. */
Unary unary_math(const FVM_Value &key)
{
    const char *const names[] = {"abs", "acos", "asin", "atan", "ceil", "cos", "exp", "floor",
        "log", "round", "sin", "sqrt", "tan"};
    const Unary methods[] = {std::fabs, std::acos, std::asin, std::atan, std::ceil, std::cos,
        std::exp, std::floor, std::log, round_number, std::sin, std::sqrt, std::tan};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (core_name(key, names[i]))
        {
            return methods[i];
        }
    }
    return 0;
}


/* EN: Select a binary primitive by name. / RU: Выбрать бинарную операцию по имени. */
Binary binary_math(const FVM_Value &key)
{
    return core_name(key, "pow") ? power_number :
        core_name(key, "atan2") ? static_cast<Binary>(std::atan2) : 0;
}
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
size_t math_member_arity(const FVM_Value &key)
{
    if (core_name(key, "max") || core_name(key, "min") || binary_math(key))
    {
        return 2;
    }
    return unary_math(key) ? 1 : core_name(key, "random") ? 0 : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_math(const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const bool minimum = core_name(key, "min");
    if (minimum || core_name(key, "max"))
    {
        double result = minimum ? std::numeric_limits<double>::infinity() : -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < count; ++i)
        {
            FVM_Result status = script_.work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_Value argument = args[i];
            status = coerce_operand(argument, NumberType, FVM_AVM2_NO_CLASS);
            if (status != FVM_OK)
            {
                return status;
            }
            result = math_extremum(result, argument.number, minimum);
        }
        fvm_value_number(&out, result);
        return FVM_OK;
    }
    const Unary unary = unary_math(key);
    const Binary binary = binary_math(key);
    const bool random = core_name(key, "random");
    if (!unary && !binary && !random)
    {
        return FVM_NOT_FOUND;
    }
    const size_t arity = unary ? 1 : binary ? 2 : 0;
    if (count != arity)
    {
        return raise_error(script_.context, NativeArgumentError, "Wrong number of Math arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    double values[2];
    for (size_t i = 0; i < arity; ++i)
    {
        FVM_Value argument = args[i];
        const FVM_Result status = coerce_operand(argument, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        values[i] = argument.number;
    }
    fvm_value_number(&out, unary ? unary(values[0]) : binary ? binary(values[0], values[1]) :
        static_cast<double>(fvm_random_next(script_.context)) / FVM_UINT32_MODULUS);
    return FVM_OK;
}
}
