/* Copyright (c) 2026 bhgv
 * EN: Evaluate parsed owner-thread conditions without coercion or calls.
 * RU: Вычислять разобранные условия владельца без приведения типов и вызовов.
 */
#include "debug_condition.hpp"
#include <cstring>

namespace
{


/* EN: Use scalar truth and object identity without user-defined conversion.
 * RU: Использовать истинность скаляров и тождество объектов без пользовательского преобразования. */
bool truth(const FVM_Value &value)
{
    switch (value.type)
    {
    case FVM_VALUE_BOOLEAN:
        return value.boolean != 0;
    case FVM_VALUE_NUMBER:
        return value.number != 0 && value.number == value.number;
    case FVM_VALUE_STRING:
        return fvm_value_string_size(&value) != 0;
    case FVM_VALUE_OBJECT:
        return value.object != 0;
    default:
        return false;
    }
}


/* EN: Compare values by type, treating NaN as unordered.
 * RU: Сравнить значения по типу. NaN не имеет порядка. */
bool compare(FVM_DebugTestOp op, const FVM_Value &left, const FVM_Value &right)
{
    if (left.type != right.type)
    {
        return op == FVM_TEST_NE;
    }
    if (left.type == FVM_VALUE_NUMBER)
    {
        switch (op)
        {
        case FVM_TEST_EQ: return left.number == right.number;
        case FVM_TEST_NE: return left.number != right.number;
        case FVM_TEST_LT: return left.number < right.number;
        case FVM_TEST_LE: return left.number <= right.number;
        case FVM_TEST_GT: return left.number > right.number;
        case FVM_TEST_GE: return left.number >= right.number;
        default: return false;
        }
    }
    bool equal = true;
    switch (left.type)
    {
    case FVM_VALUE_BOOLEAN:
        equal = left.boolean == right.boolean;
        break;
    case FVM_VALUE_OBJECT:
        equal = left.object == right.object;
        break;
    case FVM_VALUE_STRING:
    {
        const size_t size = fvm_value_string_size(&left);
        equal = size == fvm_value_string_size(&right) && (!size || !std::memcmp(left.string, right.string, size));
        break;
    }
    default:
        break;
    }
    return (op == FVM_TEST_EQ && equal) || (op == FVM_TEST_NE && !equal);
}


/* [GC:] EN: Borrow rooted values only for the duration of this expression.
 * RU: Заимствовать удерживаемые значения только на время вычисления условия. */
bool evaluate(FVM_Context *context, const FVM_DebugCondition &condition, unsigned index,
    const FVM_Value *returned, FVM_Value &value)
{
    const FVM_DebugTestNode &node = condition.nodes[index];
    switch (node.op)
    {
    case FVM_TEST_PATH:
        return fvm_debug_condition_path(context, node.text, 0, value);
    case FVM_TEST_RETURN:
        if (!returned)
        {
            return false;
        }
        return fvm_debug_condition_path(context, node.text, returned, value);
    case FVM_TEST_LITERAL:
        value = node.literal;
        if (value.type == FVM_VALUE_STRING)
        {
            value.string = node.text.data();
            value.string_size = node.text.size();
        }
        return true;
    default:
        break;
    }
    FVM_Value left;
    if (!evaluate(context, condition, node.left, returned, left))
    {
        return false;
    }
    if (node.op == FVM_TEST_NOT)
    {
        fvm_value_boolean(&value, !truth(left));
        return true;
    }
    if ((node.op == FVM_TEST_AND && !truth(left)) || (node.op == FVM_TEST_OR && truth(left)))
    {
        fvm_value_boolean(&value, truth(left));
        return true;
    }
    FVM_Value right;
    if (!evaluate(context, condition, node.right, returned, right))
    {
        return false;
    }
    const bool match = node.op == FVM_TEST_AND || node.op == FVM_TEST_OR ? truth(right) : compare(node.op, left, right);
    fvm_value_boolean(&value, match);
    return true;
}
} // namespace


/* EN/RU: See debug_condition.hpp. / См. debug_condition.hpp. */
bool fvm_debug_condition_matches(FVM_Context *context, const FVM_DebugCondition &condition, const FVM_Value *returned)
{
    if (condition.at_return && !returned)
    {
        return false;
    }
    FVM_Value result;
    return evaluate(context, condition, static_cast<unsigned>(condition.nodes.size() - 1), returned, result) &&
        truth(result);
}
