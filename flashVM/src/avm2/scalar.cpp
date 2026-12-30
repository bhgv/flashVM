/* Copyright (c) 2026 bhgv
 * EN: Execute AVM2 scalar arithmetic, comparisons and conditional branches.
 * RU: Исполнять скалярную арифметику, сравнения и условные переходы AVM2.
 */
#include "handlers.hpp"
#include "bound_method.hpp"
#include "xml_value.hpp"
#include "../core/numeric_words.hpp"
#include "../core/value_compare.hpp"
#include "flashvm/standard.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Convert primitive operands to Number without entering authored code.
 * RU: Преобразовать скалярные операнды в Number без вызова кода AS3. */
FVM_Result numbers(FVM_Context *context, const FVM_Value &left, const FVM_Value &right, double &a, double &b)
{
    if (left.type == FVM_VALUE_OBJECT || right.type == FVM_VALUE_OBJECT)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Result result = fvm_value_to_number(context, &left, &a);
    return result == FVM_OK ? fvm_value_to_number(context, &right, &b) : result;
}


/* [GC:] EN: Convert scalar left and right to counted strings and publish their
 * concatenation as an owned result. The converted inputs stay rooted during allocation.
 * RU: Преобразовать скаляры left и right в строки с длиной и сохранить результат
 * в контексте. Удерживать преобразованные значения во время выделения памяти. */
FVM_Result concatenate(FVM_Context *context, const FVM_Value &left, const FVM_Value &right, FVM_Value &out)
{
    fvm_detail::vector<FVM_Value> text(2);
    FVM_ValueVectorRootScope roots(context, text);
    text[0] = left;
    text[1] = right;
    FVM_Result result = coerce(context, text[0], StringType, true);
    if (result == FVM_OK)
    {
        result = coerce(context, text[1], StringType, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t first = fvm_string_size(text[0]);
    const size_t second = fvm_string_size(text[1]);
    if (first == static_cast<size_t>(-1) || second > static_cast<size_t>(-1) - first - 1)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<char> bytes(first + second + 1);
    std::memcpy(bytes.begin(), text[0].string, first);
    std::memcpy(bytes.begin() + first, text[1].string, second);
    bytes[first + second] = 0;
    result = fvm_value_string_bytes(&out, bytes.begin(), first + second);
    return fvm_native_result(context, result, &out);
}


/* EN: Compare two scalar operands or object identities without coercing objects.
 * RU: Сравнить два скаляра либо идентичность объектов без преобразования. */
FVM_Result equality(FVM_Context *context, Opcode opcode, const FVM_Value &left, const FVM_Value &right, bool &matches)
{
    if (opcode == StrictEquals || left.type == right.type)
    {
        if (left.type == FVM_VALUE_OBJECT && right.type == FVM_VALUE_OBJECT &&
            left.object && right.object && left.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION &&
            right.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION)
        {
            matches = same_method(left.object, right.object);
            return FVM_OK;
        }
        matches = fvm_values_strict_equal(left, right);
        return FVM_OK;
    }
    const bool left_null = left.type == FVM_VALUE_NULL || left.type == FVM_VALUE_UNDEFINED;
    const bool right_null = right.type == FVM_VALUE_NULL || right.type == FVM_VALUE_UNDEFINED;
    if (left_null || right_null)
    {
        matches = left_null && right_null;
        return FVM_OK;
    }
    double a, b;
    const FVM_Result result = numbers(context, left, right, a, b);
    if (result == FVM_OK)
    {
        matches = a == b;
    }
    return result;
}


/* EN: Evaluate opcode on left and right and write the Boolean result to matches.
 * String pairs compare by UTF-16. Unordered numbers fail each positive relation.
 * RU: Выполнить сравнение opcode над left и right и записать результат в matches.
 * Строки сравниваются по UTF-16. Сравнения порядка с NaN дают false. */
FVM_Result compare(FVM_Context *context, Opcode opcode, const FVM_Value &left, const FVM_Value &right, bool &matches)
{
    if (opcode == Equals || opcode == StrictEquals)
    {
        return equality(context, opcode, left, right, matches);
    }
    double a, b;
    if (left.type == FVM_VALUE_STRING && right.type == FVM_VALUE_STRING)
    {
        int order;
        const FVM_Result result = fvm_string_order(left, right, order);
        if (result != FVM_OK)
        {
            return result;
        }
        a = order;
        b = 0;
    }
    else
    {
        const FVM_Result result = numbers(context, left, right, a, b);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    switch (opcode)
    {
    case LessThan:
        matches = a < b;
        break;
    case LessEqual:
        matches = a <= b;
        break;
    case GreaterThan:
        matches = a > b;
        break;
    case GreaterEqual:
        matches = a >= b;
        break;
    default:
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Select the corresponding scalar comparison for branch.
 * RU: Выбрать скалярное сравнение для перехода branch. */
Opcode branch_operation(Opcode branch)
{
    switch (branch)
    {
    case IfEqual:
    case IfNotEqual:
        return Equals;
    case IfStrictEqual:
    case IfStrictNotEqual:
        return StrictEquals;
    case IfLessThan:
    case IfNotLessThan:
        return LessThan;
    case IfLessEqual:
    case IfNotLessEqual:
        return LessEqual;
    case IfGreaterThan:
    case IfNotGreaterThan:
        return GreaterThan;
    case IfGreaterEqual:
    case IfNotGreaterEqual:
        return GreaterEqual;
    default:
        return Nop;
    }
}


/* EN: Apply opcode to two Number operands using modulo-2^32 words. Return a
 * signed result unless the opcode is the zero-filling right shift.
 * RU: Выполнить opcode над двумя числами как над 32-битными словами. Только
 * беззнаковый сдвиг вправо возвращает беззнаковый результат. */
double binary_word(Opcode opcode, double first, double second)
{
    const unsigned long a = fvm_numeric_word(first);
    const unsigned long b = fvm_numeric_word(second);
    const unsigned int shift = static_cast<unsigned int>(b & FVM_UINT32_SHIFT_MASK);
    switch (opcode)
    {
    case AddInt:
        return fvm_numeric_signed_word(a + b);
    case SubtractInt:
        return fvm_numeric_signed_word(a - b);
    case MultiplyInt:
        return fvm_numeric_signed_word(a * b);
    case BitAnd:
        return fvm_numeric_signed_word(a & b);
    case BitOr:
        return fvm_numeric_signed_word(a | b);
    case BitXor:
        return fvm_numeric_signed_word(a ^ b);
    case ShiftLeft:
        return fvm_numeric_signed_word(a << shift);
    case ShiftUnsigned:
        return static_cast<double>(a >> shift);
    case ShiftRight:
    {
        unsigned long bits = a >> shift;
        if (shift && (a & FVM_UINT32_SIGN_BIT))
        {
            bits |= FVM_UINT32_MASK << (FVM_UINT32_BIT_COUNT - shift);
        }
        return fvm_numeric_signed_word(bits);
    }
    default:
        return std::numeric_limits<double>::quiet_NaN();
    }
}


/* EN: Apply a verified scalar operator to left and right and set out on success.
 * RU: Выполнить проверенную операцию над left и right и записать результат в out при успехе. */
FVM_Result binary(FVM_Context *context, Opcode opcode, const FVM_Value &left, const FVM_Value &right, FVM_Value &out)
{
    if (opcode >= Equals && opcode <= GreaterEqual)
    {
        bool matches;
        const FVM_Result result = compare(context, opcode, left, right, matches);
        if (result == FVM_OK)
        {
            fvm_value_boolean(&out, matches);
        }
        return result;
    }
    if (opcode == Add && (left.type == FVM_VALUE_STRING || right.type == FVM_VALUE_STRING))
    {
        return concatenate(context, left, right, out);
    }
    double a, b;
    const FVM_Result result = numbers(context, left, right, a, b);
    if (result != FVM_OK)
    {
        return result;
    }
    double value;
    switch (opcode)
    {
    case Add:
        value = a + b;
        break;
    case Subtract:
        value = a - b;
        break;
    case Multiply:
        value = a * b;
        break;
    case Divide:
        value = a / b;
        break;
    case Modulo:
        value = std::fmod(a, b);
        break;
    default:
        value = binary_word(opcode, a, b);
        break;
    }
    fvm_value_number(&out, value);
    return FVM_OK;
}


/* EN: Apply a unary scalar or local opcode and keep input unchanged on failure.
 * RU: Выполнить унарную операцию opcode или изменение локальной переменной.
 * При ошибке сохранить прежнее значение input. */
FVM_Result unary(FVM_Context *context, Opcode opcode, FVM_Value &input)
{
    FVM_Value value = input;
    const FVM_Result result = coerce(context, value, NumberType);
    if (result != FVM_OK)
    {
        return result;
    }
    const double n = value.number;
    double output;
    switch (opcode)
    {
    case Negate:
        output = -n;
        break;
    case Increment:
    case IncLocal:
        output = n + 1;
        break;
    case Decrement:
    case DecLocal:
        output = n - 1;
        break;
    case IncrementInt:
    case IncLocalInt:
        output = fvm_numeric_signed_word(fvm_numeric_word(n) + 1);
        break;
    case DecrementInt:
    case DecLocalInt:
        output = fvm_numeric_signed_word(fvm_numeric_word(n) - 1);
        break;
    case NegateInt:
        output = fvm_numeric_signed_word(0UL - fvm_numeric_word(n));
        break;
    case BitNot:
        output = fvm_numeric_signed_word(~fvm_numeric_word(n));
        break;
    case SignExtend1:
    case SignExtend8:
    case SignExtend16:
    {
        const unsigned int width = opcode == SignExtend1 ? 1U : opcode == SignExtend8 ? 8U : 16U;
        const unsigned long modulus = 1UL << width;
        const unsigned long bits = fvm_numeric_word(n) & (modulus - 1UL);
        output = bits >= modulus / 2UL ? (double)bits - (double)modulus : (double)bits;
        break;
    }
    default:
        return FVM_ERROR;
    }
    fvm_value_number(&input, output);
    return FVM_OK;
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::scalar_pair(Opcode opcode, const FVM_Value &left, const FVM_Value &right, FVM_Value &out)
{
    if (opcode == Add && xml_value(script_.context, left) && xml_value(script_.context, right))
    {
        return xml_concat(*left.object, *right.object, script_.work, out);
    }
    if (opcode == Equals && (xml_value(script_.context, left) || xml_value(script_.context, right)))
    {
        bool matches = false;
        const FVM_Result status = XmlOperation(*this).equal(left, right, matches);
        if (status == FVM_OK)
        {
            fvm_value_boolean(&out, matches);
        }
        return status;
    }
    const bool object_left = left.type == FVM_VALUE_OBJECT;
    const bool object_right = right.type == FVM_VALUE_OBJECT;
    if ((!object_left && !object_right) || opcode == StrictEquals ||
        (opcode == Equals && ((object_left && object_right) || left.type == FVM_VALUE_NULL ||
            right.type == FVM_VALUE_NULL || left.type == FVM_VALUE_UNDEFINED || right.type == FVM_VALUE_UNDEFINED)))
    {
        return binary(script_.context, opcode, left, right, out);
    }

    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(script_.context, values);
    FVM_Result status = primitive(left, false, values[0]);
    if (status == FVM_OK)
    {
        status = primitive(right, false, values[1]);
    }
    return status == FVM_OK ? binary(script_.context, opcode, values[0], values[1], out) : status;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::numeric(const Instruction &ins)
{
    const bool local = is_local_numeric(ins.opcode);
    if (local || scalar_arity(ins.opcode) == 1)
    {
        FVM_Value number = local ? locals_[ins.index] : stack_.back();
        FVM_Result status = number.type == FVM_VALUE_OBJECT ?
            coerce_operand(number, NumberType, FVM_AVM2_NO_CLASS) : FVM_OK;
        if (status == FVM_OK)
        {
            status = unary(script_.context, ins.opcode, number);
            if (status == FVM_OK)
            {
                if (local)
                {
                    store_local(ins.index, number);
                }
                else
                {
                    stack_.set_back(number);
                }
            }
        }
        return status;
    }
    const size_t left = stack_.size() - 2;
    FVM_Value out;
    const FVM_Result result = scalar_pair(ins.opcode, stack_[left], stack_.back(), out);
    if (result == FVM_OK)
    {
        stack_.set(left, out);
        stack_.pop_back();
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::conditional(const Instruction &ins, Invocation &state)
{
    FVM_Result result;
    bool taken;
    if (ins.opcode == IfTrue || ins.opcode == IfFalse)
    {
        FVM_Value operand = stack_.back();
        result = coerce(script_.context, operand, BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
        taken = (operand.boolean != 0) == (ins.opcode == IfTrue);
    }
    else
    {
        FVM_Value comparison;
        result = scalar_pair(branch_operation(ins.opcode), stack_[stack_.size() - 2], stack_.back(), comparison);
        if (result != FVM_OK)
        {
            return result;
        }
        const bool negate = (ins.opcode >= IfNotLessThan && ins.opcode <= IfNotGreaterEqual) ||
            ins.opcode == IfNotEqual || ins.opcode == IfStrictNotEqual;
        taken = (comparison.boolean != 0) != negate;
        stack_.pop_back();
    }
    stack_.pop_back();
    state.condition = taken;
    if (taken)
    {
        state.next = ins.index;
    }
    return FVM_OK;
}
}
