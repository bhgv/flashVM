/* Copyright (c) 2027 bhgv
 * EN: Identify numeric ABC operands and their rooted call receivers.
 * RU: Находить числовые операнды ABC и удерживаемых получателей вызовов.
 */


/* EN: Identify one postfix expression ending at cursor. Record the rooted
 * receiver loads separately from numeric inputs. Each recursive step consumes
 * an instruction inside the caller's existing poll interval.
 * RU: Найти постфиксное выражение до cursor. Отметить загрузки удерживаемых
 * получателей отдельно от чисел. Каждый шаг расходует команду в интервале опроса. */
static bool chain_expression(const Instruction *code, size_t floor, size_t &cursor,
                             unsigned char *receivers, size_t &calls)
{
    if (cursor == floor)
    {
        return false;
    }
    const Instruction &ins = code[--cursor];
    switch (ins.opcode)
    {
    case GetLocal: case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
        return true;
    case Coerce:
        if (ins.index != NumberType && ins.index != IntType && ins.index != UIntType)
        {
            return false;
        }
        /* fall through */
    case Negate: case NegateInt: case Increment: case Decrement: case IncrementInt: case DecrementInt:
        return chain_expression(code, floor, cursor, receivers, calls);
    case Add: case Subtract: case Multiply: case Divide:
    case AddInt: case SubtractInt: case MultiplyInt:
        return chain_expression(code, floor, cursor, receivers, calls) &&
            chain_expression(code, floor, cursor, receivers, calls);
    case CallStatic: case CallProperty:
        if (ins.arguments >= cursor - floor)
        {
            return false;
        }
        for (size_t i = 0; i < ins.arguments; ++i)
        {
            if (!chain_expression(code, floor, cursor, receivers, calls))
            {
                return false;
            }
        }
        if (cursor == floor || code[--cursor].opcode != GetLocal)
        {
            return false;
        }
        receivers[cursor - floor] = 1;
        ++calls;
        return true;
    default:
        return false;
    }
}
