/* Copyright (c) 2026 bhgv
 * EN: Calculate a complete register iteration's work bound before the native leaf can write.
 * RU: Рассчитать границу работы целой регистровой итерации до машинной записи значений.
 */
#include "register_loop.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <algorithm>
#include <cstring>
#include <limits>
#include <new>

namespace fvm_avm2
{
namespace
{


/* EN: Evaluate a binary work operation without overflowing the native budget counter.
 * RU: Вычислить двоичную операцию без переполнения счётчика машинного бюджета. */
bool calculate(RegisterWorkOp opcode, size_t left, size_t right, size_t &result)
{
    switch (opcode)
    {
    case WorkAdd:
        if (right <= std::numeric_limits<size_t>::max() - left)
        {
            result = left + right;
            return true;
        }
        break;
    case WorkMaximum:
        result = std::max(left, right);
        return true;
    case WorkMultiply:
        if (!right || left <= std::numeric_limits<size_t>::max() / right)
        {
            result = left * right;
            return true;
        }
        break;
    case WorkBeforeExit:
        result = left ? left - 1 : 0;
        return true;
    case WorkIfVisited:
        result = right ? left : 0;
        return true;
    default:
        break;
    }
    return false;
}


/* EN: Read an unboxed work constant or a previously evaluated reservation expression.
 * RU: Прочитать константу работы или уже вычисленное выражение резерва. */
size_t value_of(const RegisterWork &work, const size_t *values)
{
    return work.expression ? values[work.expression - 1] : work.fixed;
}


/* [GC:] EN: Read a guarded integer endpoint without coercion or calls into guest code.
 * RU: Прочитать проверенную целую границу без приведения и вызовов гостевого кода. */
bool endpoint(const FVM_Value *locals, const RegisterCountInput &input, int32_t &value)
{
    value = input.literal;
    if (input.local != NoRegisterValue && !register_word(locals[input.local], value))
    {
        return false;
    }
    return !input.unsigned_conversion || value >= 0;
}


/* EN: Evaluate the postorder expression list in caller-owned scratch memory.
 * RU: Вычислить список выражений в обратном топологическом порядке в памяти вызывающего. */
bool evaluate(const FVM_Value *locals, const unsigned char *ranges, const unsigned char *expressions,
              const RegisterLoopHeader &header, size_t *values, size_t &required)
{
    for (size_t i = 0; i < header.work_expressions; ++i)
    {
        RegisterWorkExpression expression;
        std::memcpy(&expression, expressions + i * sizeof(expression), sizeof(expression));
        if (expression.opcode == WorkCount || expression.opcode == WorkTrips)
        {
            RegisterCountRange range;
            std::memcpy(&range, ranges + expression.count * sizeof(range), sizeof(range));
            int32_t initial, limit;
            size_t trips;
            if (!endpoint(locals, range.initial, initial) || !endpoint(locals, range.limit, limit) ||
                !register_trip_count(range, initial, limit, trips))
            {
                return false;
            }
            values[i] = trips - (trips && expression.opcode == WorkCount);
        }
        else if (!calculate(expression.opcode, value_of(expression.left, values),
                            value_of(expression.right, values), values[i]))
        {
            return false;
        }
    }
    required = value_of(header.maximum_work, values);
    return true;
}
}


/* EN/RU: See register_budget.hpp. / См. register_budget.hpp. */
bool combine_register_work(RegisterLoop &loop, RegisterWorkOp opcode, RegisterWork &left, const RegisterWork &right)
{
    if (!left.expression && !right.expression)
    {
        return calculate(opcode, left.fixed, right.fixed, left.fixed);
    }
    if (!right.expression && right.fixed == (opcode == WorkMultiply ? 1U : 0U))
    {
        return true;
    }
    if (!left.expression && left.fixed == (opcode == WorkMultiply ? 1U : 0U))
    {
        left = right;
        return true;
    }
    if (opcode == WorkMultiply && ((!left.expression && !left.fixed) || (!right.expression && !right.fixed)))
    {
        left = RegisterWork();
        return true;
    }
    const RegisterWorkExpression expression = {opcode, left, right, 0};
    loop.work_expressions.push_back(expression);
    left.fixed = 0;
    left.expression = loop.work_expressions.size();
    return true;
}


/* EN/RU: See register_budget.hpp. / См. register_budget.hpp. */
bool register_trip_count(const RegisterCountRange &range, int32_t initial, int32_t limit, size_t &trips)
{
    if (range.test == CountToZero)
    {
        if (initial <= 0)
        {
            return false;
        }
        trips = static_cast<size_t>(initial);
        return true;
    }
    if ((range.test == CountThrough && limit == std::numeric_limits<int32_t>::max()) ||
        (!range.top_tested && initial == std::numeric_limits<int32_t>::max()))
    {
        return false;
    }
    const int64_t difference = static_cast<int64_t>(limit) - initial + (range.test == CountThrough ? 1 : 0);
    trips = difference > 0 ? static_cast<size_t>(difference) : static_cast<size_t>(!range.top_tested);
    return true;
}


/* EN/RU: See register_budget.hpp. / См. register_budget.hpp. */
RegisterWork reserve_register_count(RegisterLoop &loop, const RegisterCountRange &range, bool all_visits)
{
    const RegisterWork empty = {0, 0};
    const RegisterWorkExpression expression = {all_visits ? WorkTrips : WorkCount, empty, empty, loop.count_ranges.size()};
    loop.count_ranges.push_back(range);
    loop.work_expressions.push_back(expression);
    const RegisterWork result = {0, loop.work_expressions.size()};
    return result;
}


/* EN/RU: See register_budget.hpp. / См. register_budget.hpp. */
bool resolve_register_work(const FVM_Value *locals, const unsigned char *source,
                           const RegisterLoopHeader &header, size_t &required)
{
    const unsigned char *ranges = source + sizeof(header) + header.homes * sizeof(RegisterHome) +
        header.fields * sizeof(RegisterField) + header.field_uses * sizeof(RegisterFieldUse) +
        header.calls * sizeof(RegisterCall) + header.borrows * sizeof(RegisterBorrow) + header.texts * sizeof(RegisterText);
    const unsigned char *expressions = ranges + header.count_ranges * sizeof(RegisterCountRange);
    const size_t inline_expressions = 16; /* Larger reservation graphs use the same evaluator with allocated scratch. */
    size_t values[inline_expressions];
    if (header.work_expressions <= inline_expressions)
    {
        return evaluate(locals, ranges, expressions, header, values, required);
    }
    try
    {
        fvm_detail::vector<size_t> expanded(header.work_expressions);
        return evaluate(locals, ranges, expressions, header, expanded.begin(), required);
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }
}
}
#endif
