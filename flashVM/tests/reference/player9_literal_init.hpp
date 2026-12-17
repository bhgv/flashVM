/* Copyright (c) 2026 bhgv
 * EN: Recover scalar literals from straight-line class initializers in the Player 9 SDK.
 * RU: Извлекать скалярные литералы из линейных инициализаторов классов SDK Player 9.
 */
#ifndef FLASHVM_TEST_PLAYER9_LITERAL_INIT_HPP
#define FLASHVM_TEST_PLAYER9_LITERAL_INIT_HPP
#include "../../src/avm2/constants.hpp"
#include "../../src/avm2/opcodes.hpp"
#include "../../src/avm2/reader.hpp"
#include <limits>
#include <map>

namespace player9
{

typedef std::map<unsigned long, FVM_Value> Literals; /* Borrowed scalar values keyed by the assigned ABC name. */


/* EN: Read the next ordinary opcode from code, consuming only well-formed debug records.
 * RU: Прочитать обычную инструкцию из code, пропуская только корректные отладочные записи. */
inline bool opcode(FVM_ABCReader &code, unsigned int &out)
{
    using namespace fvm_avm2;
    while (code.byte(out))
    {
        unsigned long index;
        unsigned int byte;
        switch (out)
        {
        case Debug:
            if (!code.byte(byte) || !code.number(index) || !code.byte(byte) || !code.number(index))
            {
                return false;
            }
            break;
        case DebugLine:
        case DebugFile:
            if (!code.number(index))
            {
                return false;
            }
            break;
        default:
            return true;
        }
    }
    return false;
}


/* EN: Decode the operand of the recognized scalar push op. Strings in out borrow pool.
 * RU: Прочитать операнд известной загрузки скаляра op. Строки в out заимствуют pool. */
inline bool push_value(FVM_ABCReader &code, unsigned int op, const fvm_avm2::Constants &pool, FVM_Value &out)
{
    using namespace fvm_avm2;
    unsigned long index = 0;
    unsigned int kind;
    switch (op)
    {
    case PushString:
        kind = FVM_ABC_UTF8;
        break;
    case PushInt:
        kind = FVM_ABC_INTEGER;
        break;
    case PushUInt:
        kind = FVM_ABC_UINTEGER;
        break;
    case PushDouble:
        kind = FVM_ABC_DOUBLE;
        break;
    case PushTrue:
    case PushFalse:
        fvm_value_boolean(&out, op == PushTrue);
        return true;
    case PushNull:
        out.type = FVM_VALUE_NULL;
        return true;
    case PushNaN:
        fvm_value_number(&out, std::numeric_limits<double>::quiet_NaN());
        return true;
    case PushByte:
    {
        unsigned int byte;
        if (!code.byte(byte))
        {
            return false;
        }
        fvm_value_number(&out, byte < 128 ? double(byte) : double(byte) - 256);
        return true;
    }
    case PushShort:
        if (!code.number(index, 15))
        {
            return false;
        }
        index &= 0xffffUL;
        fvm_value_number(&out, index < 0x8000UL ? double(index) : double(index) - 65536);
        return true;
    default:
        return false;
    }
    bool namespace_literal;
    return code.number(index) && constant_value(pool, kind, index, out, namespace_literal) == FVM_OK;
}


/* EN: Recognize the complete literal initializer, including its scope and return.
 * On failure leave out empty, since branches or calls can change the final values.
 * RU: Распознать полный литеральный инициализатор, включая область и выход.
 * При отказе оставить out пустым, поскольку переходы или вызовы могут изменить значения. */
inline bool class_literals(const FVM_ABCBody &body, const fvm_avm2::Constants &pool, Literals &out)
{
    using namespace fvm_avm2;
    if (!body.code || body.exception_count || body.trait_count)
    {
        return false;
    }
    FVM_ABCReader code(body.code, body.code_size, 0);
    unsigned int op;
    if (!opcode(code, op))
    {
        return false;
    }
    if (op == GetLocal0 && (!opcode(code, op) || op != PushScope || !opcode(code, op)))
    {
        return false;
    }
    Literals values;
    while (op != ReturnVoid)
    {
        unsigned long receiver = 0;
        if (op != GetLocal0 && ((op != FindProperty && op != FindPropStrict) || !code.number(receiver)))
        {
            return false;
        }
        FVM_Value value;
        unsigned long name;
        if (!opcode(code, op) || !push_value(code, op, pool, value) ||
            !opcode(code, op) || op != InitProperty || !code.number(name) ||
            !name || (receiver && receiver != name) || !values.insert(std::make_pair(name, value)).second ||
            !opcode(code, op))
        {
            return false;
        }
    }
    if (code.remaining())
    {
        return false;
    }
    out.swap(values);
    return true;
}
}
#endif
