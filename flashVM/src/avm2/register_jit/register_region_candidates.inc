/* Copyright (c) 2026 bhgv
 * EN: Recognize ABC operations that can contribute to a forward register region.
 * RU: Распознавать команды ABC, которые могут войти в прямой регистровый участок.
 */


/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_region_candidate(const FVM_AVM2Movie &movie, const Instruction &ins)
{
    switch (ins.opcode)
    {
    case Add: case Subtract: case Multiply: case Divide: case Negate:
    case AddInt: case SubtractInt: case MultiplyInt: case BitAnd: case BitOr: case BitXor:
    case ShiftLeft: case ShiftRight: case ShiftUnsigned: case BitNot:
    case Increment: case Decrement: case IncrementInt: case DecrementInt:
    case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
    case LessThan: case LessEqual: case GreaterThan: case GreaterEqual: case Equals: case StrictEquals:
        return true;
    case GetSlot: case SetSlot: case GetPublicLate: case SetPublicLate:
        return true;
    case GetProperty: case SetProperty:
        return register_public_binding(movie, movie.properties[ins.index]);
    case GetLex:
        return math_operand(movie, ins);
    case CallProperty:
        return register_char_call(movie, ins);
    default:
        return false;
    }
}
