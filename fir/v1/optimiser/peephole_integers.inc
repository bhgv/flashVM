/* Copyright (c) 2026 bhgv
 * EN: Fold integer identities and values with verified operand facts.
 * RU: Вычислять целочисленные тождества и значения по проверенным сведениям об операндах.
 */


/* Replace a verified integer result with a same-type literal. in is owner-local
 * IR, wide selects i64 rather than i32, and value preserves the full signed
 * payload (including the big sign bit). Producers are not removed here: their
 * throw/write/ownership effects remain visible to the ordinary DCE pass. */
static void integer_literal(FirInstruction *in, int wide, int64_t value)
{
    in->op = wide ? O_I64 : O_I32;
    in->integer = wide ? 0 : (int32_t)value;
    in->big = value;
    in->a = in->b = -1;
}


/* Fold reflexive and extreme-bound comparisons of verified integer SSA values.
 * in is owner-local IR; a/b are borrowed definitions of its typed operands.
 * Return one after replacing the comparison by a normalized bool, zero when
 * no proof applies. Integer equality is reflexive and signed less-than is
 * irreflexive; no integer is below MIN or above MAX. Producer effects remain
 * the responsibility of ordinary DCE. Floating NaNs, reference comparisons,
 * cross-value range inference and source-level reevaluation are excluded. */
static int simplify_integer_comparison(FirInstruction *in, const FirInstruction *a, const FirInstruction *b)
{
    int wide;          /* Compare the full big width rather than int32. */
    int equality;      /* Equality produces true for the same SSA operand. */
    int left_constant; /* Only exact same-type literals prove bounds. */
    int right_constant;
    int64_t left;
    int64_t right;
    if (in->op != O_EQ && in->op != O_LT && in->op != O_BIG_EQ && in->op != O_BIG_LT)
    {
        return 0;
    }
    wide = in->op == O_BIG_EQ || in->op == O_BIG_LT;
    equality = in->op == O_EQ || in->op == O_BIG_EQ;
    left_constant = a && a->op == (wide ? O_I64 : O_I32);
    right_constant = b && b->op == (wide ? O_I64 : O_I32);
    left = left_constant ? (wide ? a->big : a->integer) : 0;
    right = right_constant ? (wide ? b->big : b->integer) : 0;
    if (in->a != in->b && (equality || !((left_constant && left == (wide ? INT64_MAX : INT32_MAX)) ||
                                         (right_constant && right == (wide ? INT64_MIN : INT32_MIN)))))
    {
        return 0;
    }
    in->op = O_BOOL;
    in->integer = equality;
    in->a = in->b = -1;
    return 1;
}


/* Apply only total integer identities to borrowed verified IR operands. Return
 * one after rewriting in, zero otherwise. Division/shift checks disappear only
 * for a proven nontrapping constant divisor/count; evaluating each operand still
 * happens in its original producer. Never apply these rules to floating values,
 * dynamic AS addition, memory loads, reference owners or unknown zero divisors. */
static int simplify_integer_identity(FirInstruction *in, const FirInstruction *a, const FirInstruction *b)
{
    int wide;
    int left_constant;
    int right_constant;
    int64_t left;
    int64_t right;
    int copy = -1;
    switch (in->op)
    {
    case O_ADD:
    case O_SUB:
    case O_MUL:
    case O_I32_DIV:
    case O_I32_MOD:
    case O_I32_AND:
    case O_I32_OR:
    case O_I32_XOR:
    case O_I32_SHL:
    case O_I32_SHR:
        wide = 0;
        break;
    case O_BIG_ADD:
    case O_BIG_SUB:
    case O_BIG_MUL:
    case O_BIG_DIV:
    case O_BIG_MOD:
    case O_BIG_AND:
    case O_BIG_OR:
    case O_BIG_XOR:
    case O_BIG_SHL:
    case O_BIG_SHR:
        wide = 1;
        break;
    default:
        return 0;
    }
    left_constant = a && a->op == (wide ? O_I64 : O_I32);
    right_constant = b && b->op == (wide ? O_I64 : O_I32);
    left = left_constant ? (wide ? a->big : a->integer) : 0;
    right = right_constant ? (wide ? b->big : b->integer) : 0;
    switch (in->op)
    {
    case O_ADD:
    case O_BIG_ADD:
    case O_I32_OR:
    case O_BIG_OR:
    case O_I32_XOR:
    case O_BIG_XOR:
        if (right_constant && right == 0)
        {
            copy = in->a;
        }
        else if (left_constant && left == 0)
        {
            copy = in->b;
        }
        else if (in->a == in->b && (in->op == O_I32_XOR || in->op == O_BIG_XOR))
        {
            integer_literal(in, wide, 0);
            return 1;
        }
        else if (in->a == in->b && (in->op == O_I32_OR || in->op == O_BIG_OR))
        {
            copy = in->a;
        }
        else if ((in->op == O_I32_OR || in->op == O_BIG_OR) &&
                 ((left_constant && left == -1) || (right_constant && right == -1)))
        {
            integer_literal(in, wide, -1);
            return 1;
        }
        break;
    case O_SUB:
    case O_BIG_SUB:
        if (right_constant && right == 0)
        {
            copy = in->a;
        }
        else if (in->a == in->b)
        {
            integer_literal(in, wide, 0);
            return 1;
        }
        break;
    case O_MUL:
    case O_BIG_MUL:
        if ((left_constant && left == 0) || (right_constant && right == 0))
        {
            integer_literal(in, wide, 0);
            return 1;
        }
        if (right_constant && right == 1)
        {
            copy = in->a;
        }
        else if (left_constant && left == 1)
        {
            copy = in->b;
        }
        break;
    case O_I32_AND:
    case O_BIG_AND:
        if ((left_constant && left == 0) || (right_constant && right == 0))
        {
            integer_literal(in, wide, 0);
            return 1;
        }
        if ((right_constant && right == -1) || in->a == in->b)
        {
            copy = in->a;
        }
        else if (left_constant && left == -1)
        {
            copy = in->b;
        }
        break;
    case O_I32_DIV:
    case O_BIG_DIV:
        if (right_constant && right == 1)
        {
            copy = in->a;
        }
        else if (right_constant && right == -1)
        {
            in->op = wide ? O_BIG_MUL : O_MUL;
            return 1; /* MIN/-1 wraps exactly like multiplication by minus one. */
        }
        break;
    case O_I32_MOD:
    case O_BIG_MOD:
        if (right_constant && (right == 1 || right == -1))
        {
            integer_literal(in, wide, 0);
            return 1;
        }
        break;
    case O_I32_SHL:
    case O_I32_SHR:
    case O_BIG_SHL:
    case O_BIG_SHR:
        if (b && b->op == O_I32 && b->integer == 0)
        {
            copy = in->a;
        }
        break;
    default:
        return 0;
    }
    if (copy < 0)
    {
        return 0;
    }
    in->op = O_COPY;
    in->a = copy;
    in->b = -1;
    return 1;
}


/* Decide whether unused verified scalar arithmetic has no observable effects.
 * m/in are borrowed owner-local IR; facts is fresh successful-evaluation
 * scratch for the retained graph. Return one for statically pure operations
 * or checked integer divide/mod/shift with literal/known-bit proof of no trap.
 * Producers are never retired here: reverse DCE checks each of their own
 * effects separately. No memory, ownership, conversion, suspension or control
 * effect is narrowed; the public conservative fir_effects table is unchanged. */
static int scalar_is_total_for_dce(const FirModule *m, const FirInstruction *in, const FirIntegerFacts *facts)
{
    const FirInstruction *right;
    unsigned effects = fir_effects(in->op);
    if (effects == 0)
    {
        if (in->op == O_STRING && in->result >= 0 &&
            !strncmp(m->values[in->result].name, FVM_FIR_SOURCE_VALUE, sizeof(FVM_FIR_SOURCE_VALUE) - 1))
        {
            return 0;
        }
        return 1;
    }
    if (effects != FIR_MAY_THROW || in->b < 0)
    {
        return 0;
    }
    right = &m->instructions[m->values[in->b].definition];
    if (right->removed)
    {
        return 0;
    }
    switch (in->op)
    {
    case O_I32_DIV:
    case O_I32_MOD:
        return fir_integer_nonzero(facts, in->b);
    case O_BIG_DIV:
    case O_BIG_MOD:
        return fir_big_nonzero(facts, in->b);
    case O_I32_SHL:
    case O_I32_SHR:
        return fir_integer_shift_count(facts, in->b, 32);
    case O_BIG_SHL:
    case O_BIG_SHR:
        return fir_integer_shift_count(facts, in->b, 64);
    default:
        return 0;
    }
}


/* Compare borrowed integer operands without evaluating or moving producers.
 * m is verified owner-local IR; left/right are SSA IDs. Return one for the
 * same value or exact equal-width integer literals, zero for every other case.
 * No computed/float/reference equivalence or memory inference is performed. */
static int same_integer_operand(const FirModule *m, int left, int right)
{
    const FirInstruction *a;
    const FirInstruction *b;
    if (left < 0 || right < 0)
    {
        return 0;
    }
    if (left == right)
    {
        return 1;
    }
    a = &m->instructions[m->values[left].definition];
    b = &m->instructions[m->values[right].definition];
    if (a->removed || b->removed || a->op != b->op)
    {
        return 0;
    }
    return (a->op == O_I32 && a->integer == b->integer) || (a->op == O_I64 && a->big == b->big);
}


/* Cancel paired wrapping integer operations and apply bit absorption.
 * m/in are borrowed owner-local verified IR; a/b are operand definitions.
 * Return one after replacing in by a copy, zero without change otherwise.
 * Exact SSA/literal equality makes these total for i32/big, including overflow.
 * Only the outer result changes here; DCE preserves every producer's effects.
 * No floating, dynamic coercion, reference or reassociation rule is introduced. */
static int
simplify_integer_pairs(const FirModule *m, FirInstruction *in, const FirInstruction *a, const FirInstruction *b)
{
    FirOp add, sub, bitand, bitor, bitxor;
    int copy = -1;
    FirOp opposite;
    switch (in->op)
    {
    case O_ADD:
    case O_SUB:
    case O_I32_AND:
    case O_I32_OR:
    case O_I32_XOR:
        add = O_ADD;
        sub = O_SUB;
        bitand = O_I32_AND;
        bitor = O_I32_OR;
        bitxor = O_I32_XOR;
        break;
    case O_BIG_ADD:
    case O_BIG_SUB:
    case O_BIG_AND:
    case O_BIG_OR:
    case O_BIG_XOR:
        add = O_BIG_ADD;
        sub = O_BIG_SUB;
        bitand = O_BIG_AND;
        bitor = O_BIG_OR;
        bitxor = O_BIG_XOR;
        break;
    default:
        return 0;
    }
    if (!a || !b)
    {
        return 0;
    }
    if (in->op == sub && a->op == add)
    {
        if (same_integer_operand(m, a->b, in->b))
        {
            copy = a->a;
        }
        else if (same_integer_operand(m, a->a, in->b))
        {
            copy = a->b;
        }
    }
    else if (in->op == add)
    {
        if (a->op == sub && same_integer_operand(m, a->b, in->b))
        {
            copy = a->a;
        }
        else if (b->op == sub && same_integer_operand(m, b->b, in->a))
        {
            copy = b->a;
        }
    }
    else if (in->op == bitxor)
    {
        if (a->op == bitxor && same_integer_operand(m, a->b, in->b))
        {
            copy = a->a;
        }
        else if (a->op == bitxor && same_integer_operand(m, a->a, in->b))
        {
            copy = a->b;
        }
        else if (b->op == bitxor && same_integer_operand(m, b->b, in->a))
        {
            copy = b->a;
        }
        else if (b->op == bitxor && same_integer_operand(m, b->a, in->a))
        {
            copy = b->b;
        }
    }
    else if (in->op == bitand || in->op == bitor)
    {
        opposite = in->op == bitand? bitor : bitand;
        if (a->op == in->op && (same_integer_operand(m, a->a, in->b) || same_integer_operand(m, a->b, in->b)))
        {
            copy = in->a;
        }
        else if (b->op == in->op && (same_integer_operand(m, b->a, in->a) || same_integer_operand(m, b->b, in->a)))
        {
            copy = in->b;
        }
        else if (a->op == opposite && (same_integer_operand(m, a->a, in->b) || same_integer_operand(m, a->b, in->b)))
        {
            copy = in->b;
        }
        else if (b->op == opposite && (same_integer_operand(m, b->a, in->a) || same_integer_operand(m, b->b, in->a)))
        {
            copy = in->a;
        }
    }
    if (copy < 0)
    {
        return 0;
    }
    in->op = O_COPY;
    in->a = copy;
    in->b = -1;
    return 1;
}


/* Materialize a fully proven modular integer result without evaluating producers.
 * in is verified mutable IR and facts describes the equivalent current graph.
 * Return1 on rewrite,0 otherwise. Only admitted modular/bit operations and legal
 * checked shifts and nonzero-divisor division qualify; each operand producer
 * retains its own effects. A successful-result fact alone never removes a trap. */
static int fold_known_integer_result(FirInstruction *in, const FirIntegerFacts *facts)
{
    int wide = in->type == T_I64;
    uint64_t zero;
    uint64_t one;
    switch (in->op)
    {
    case O_I32_DIV:
    case O_I32_MOD:
        if (!fir_integer_nonzero(facts, in->b))
        {
            return 0;
        }
        break;
    case O_BIG_DIV:
    case O_BIG_MOD:
        if (!fir_big_nonzero(facts, in->b))
        {
            return 0;
        }
        break;
    case O_ADD:
    case O_SUB:
    case O_BIG_ADD:
    case O_BIG_SUB:
    case O_TO_INT:
    case O_TO_BIG:
    case O_MUL:
    case O_BIG_MUL:
    case O_BIG_NEG:
    case O_I32_AND:
    case O_I32_OR:
    case O_I32_XOR:
    case O_I32_SHL:
    case O_I32_SHR:
    case O_BIG_AND:
    case O_BIG_OR:
    case O_BIG_XOR:
    case O_BIG_NOT:
    case O_BIG_SHL:
    case O_BIG_SHR:
        break;
    default:
        return 0;
    }
    zero = wide ? facts->big_zero[in->result] : facts->zero[in->result];
    one = wide ? facts->big_one[in->result] : facts->one[in->result];
    if ((zero | one) != (wide ? UINT64_MAX : UINT32_MAX))
    {
        return 0;
    }
    integer_literal(in, wide, wide ? signed_big_bits(one) : signed_bits((uint32_t)one));
    return 1;
}
