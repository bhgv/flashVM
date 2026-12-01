/* Copyright (c) 2026 bhgv
 * EN: Select typed arithmetic, comparison and conversion instructions.
 * RU: Выбор команд для типизированной арифметики, сравнений и преобразований. */
#include "internal.h"


/* EN: Materialize an operand if the NC64 middle field cannot address it directly.
 * RU: Скопировать операнд в кадр, если среднее поле не может адресовать его напрямую. */
Value middle_value(Compiler *c, Site site, Value value)
{
    if (value.mode == INDIRECT_FP || value.mode == INDIRECT_MP ||
        (value.mode == IMMEDIATE && (value.offset < -32768 || value.offset > 32767)))
    {
        Value slot = temporary(c, value.type, site);
        move(c, site, value, slot);
        return slot;
    }
    return value;
}


/* EN: Emit a typed comparison and return its unresolved branch PC.
 * RU: Создать типизированное сравнение с незаполненным адресом перехода. */
int compare(Compiler *c, Site site, Token op, Value left, Value right)
{
    static const char *const names[] = {"==", "!=", "<", "<=", ">", ">="};
    static const int big_ops[] = {BEQL, BNEL, BLTL, BLEL, BGTL, BGEL};
    unsigned index;
    int base;
    int opcode;
    if (!left.type || !right.type)
    {
        return -1;
    }
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        if (token_is(op, names[index]))
        {
            break;
        }
    }
    if (index >= sizeof(names) / sizeof(names[0]) ||
        (left.type != right.type && !(left.type->pointer && right.type->pointer &&
            (left.type->kind == T_NIL || right.type->kind == T_NIL))))
    {
        compiler_error(c, site, "unsupported comparison");
        return -1;
    }
    switch (left.type->kind)
    {
        case T_BYTE:
            base = BEQB;
            break;
        case T_REAL:
            base = BEQF;
            break;
        case T_BIG:
            base = BEQL;
            break;
        case T_STRING:
            base = left.type == right.type ? BEQC : BEQW;
            break;
        case T_INT:
            base = BEQW;
            break;
        default:
            if (!left.type->pointer || index >= 2)
            {
                compiler_error(c, site, "only == and != are supported on these reference types");
                return -1;
            }
            base = BEQW;
            break;
    }
    if (index >= 2 && left.type->pointer && base != BEQC)
    {
        compiler_error(c, site, "references can only be compared for equality");
        return -1;
    }
    opcode = base == BEQL ? big_ops[index] : base + (int)index;
    right = middle_value(c, site, right);
    return emit(c, site, opcode, left, right, operand(IMMEDIATE, -1));
}


/* EN: Materialize an int 0/1 from a typed comparison.
 * RU: Получить int 0/1 из типизированного сравнения. */
static Value relation(Compiler *c, Site site, Token op, Value left, Value right)
{
    Value result = temporary(c, primitive(T_INT), site);
    int matched = compare(c, site, op, left, right);
    int done;
    move(c, site, integer(c, site, 0), result);
    done = jump(c, site);
    patch(c, matched, c->code_count);
    move(c, site, integer(c, site, 1), result);
    patch(c, done, c->code_count);
    return result;
}


/* EN: Lower one already bound binary operator or diagnose an unsupported overload.
 * RU: Транслировать связываемый бинарный оператор или сообщить о неподдержанной паре типов. */
Value binary(Compiler *c, Site site, Token op, Value left, Value right)
{
    static const struct
    {
        const char *name; /* Source operator spelling. */
        int word;        /* NC64 int instruction or zero. */
        int big;         /* Limbo big instruction or zero. */
        int real;        /* Binary64 instruction or zero. */
        int byte;        /* Byte instruction or zero. */
    } operations[] = {
        {"+", ADDW, ADDL, ADDF, ADDB},
        {"-", SUBW, SUBL, SUBF, SUBB},
        {"*", MULW, MULL, MULF, MULB},
        {"/", DIVW, DIVL, DIVF, DIVB},
        {"%", MODW, MODL, 0, MODB},
        {"&", ANDW, ANDL, 0, ANDB},
        {"|", ORW, ORL, 0, ORB},
        {"^", XORW, XORL, 0, XORB},
        {"<<", SHLW, SHLL, 0, SHLB},
        {">>", SHRW, SHRL, 0, SHRB}
    };
    unsigned index;
    int opcode = 0;
    Value result;
    if (!left.type || !right.type || c->error[0])
    {
        return (Value){0};
    }
    if (token_is(op, "==") || token_is(op, "!=") || token_is(op, "<") ||
        token_is(op, "<=") || token_is(op, ">") || token_is(op, ">="))
    {
        return relation(c, site, op, left, right);
    }
    if (left.type == right.type && left.type->kind == T_STRING && token_is(op, "+"))
    {
        opcode = ADDC;
    }
    for (index = 0; index < sizeof(operations) / sizeof(operations[0]); index++)
    {
        int shift = index >= 8;
        if (!token_is(op, operations[index].name))
        {
            continue;
        }
        if (shift ? right.type->kind != T_INT : left.type != right.type)
        {
            break;
        }
        switch (left.type->kind)
        {
            case T_INT:
                opcode = operations[index].word;
                break;
            case T_BIG:
                opcode = operations[index].big;
                break;
            case T_REAL:
                opcode = operations[index].real;
                break;
            case T_BYTE:
                opcode = operations[index].byte;
                break;
            default:
                break;
        }
        break;
    }
    if (!opcode)
    {
        compiler_error(c, site, "unsupported operands for %.*s", (int)op.size, op.text);
        return (Value){0};
    }
    result = temporary(c, left.type, site);
    emit(c, site, opcode, right, middle_value(c, site, left), result);
    return result;
}


/* EN: Convert value to the requested existing scalar or byte-array type.
 * RU: Преобразовать значение в указанный скалярный тип или массив байтов. */
Value convert(Compiler *c, Site site, const Type *target, Value value)
{
    static const struct
    {
        TypeKind from; /* Source scalar or byte-array kind. */
        TypeKind to;   /* Destination kind. */
        int op;        /* VM conversion instruction. */
    } conversions[] = {
        {T_INT, T_BYTE, CVTWB}, {T_BYTE, T_INT, CVTBW}, {T_INT, T_BIG, CVTWL}, {T_BIG, T_INT, CVTLW},
        {T_INT, T_REAL, CVTWF}, {T_REAL, T_INT, CVTFW}, {T_BIG, T_REAL, CVTLF}, {T_REAL, T_BIG, CVTFL},
        {T_INT, T_STRING, CVTWC}, {T_STRING, T_INT, CVTCW}, {T_BIG, T_STRING, CVTLC}, {T_STRING, T_BIG, CVTCL},
        {T_REAL, T_STRING, CVTFC}, {T_STRING, T_REAL, CVTCF}, {T_ARRAY, T_STRING, CVTAC}, {T_STRING, T_ARRAY, CVTCA}
    };
    unsigned index;
    if (!target || !value.type)
    {
        return (Value){0};
    }
    if (target == value.type)
    {
        return value;
    }
    for (index = 0; index < sizeof(conversions) / sizeof(conversions[0]); index++)
    {
        if (conversions[index].from == value.type->kind && conversions[index].to == target->kind &&
            (target->kind != T_ARRAY || target->element->kind == T_BYTE) &&
            (value.type->kind != T_ARRAY || value.type->element->kind == T_BYTE))
        {
            Value result = temporary(c, target, site);
            emit(c, site, conversions[index].op, value, operand(ABSENT, 0), result);
            return result;
        }
    }
    compiler_error(c, site, "unsupported type conversion");
    return (Value){0};
}


/* EN: Return the element or rune count of a typed value.
 * RU: Вернуть длину массива в элементах или строки в символах. */
Value length_of(Compiler *c, Site site, Value value)
{
    if (value.type && (value.type->kind == T_ARRAY || value.type->kind == T_STRING))
    {
        Value result = temporary(c, primitive(T_INT), site);
        emit(c, site, value.type->kind == T_ARRAY ? LENA : LENC, value, operand(ABSENT, 0), result);
        return result;
    }
    compiler_error(c, site, "len requires an array or string");
    return (Value){0};
}
