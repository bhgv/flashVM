/* Copyright (c) 2026 bhgv
 * EN: Encode AVM1 comparisons while rejecting unordered NaN predicates.
 * RU: Сформировать сравнения AVM1 и отклонить неупорядоченные сравнения с NaN.
 */

#define FIR_AVM1_NOT 0x12U
#define FIR_AVM1_LESS2 0x48U
#define FIR_AVM1_EQUALS2 0x49U
#define FIR_AVM1_STRICT_EQUALS 0x66U
#define FIR_AVM1_GREATER 0x67U
#define FIR_AVM1_PUSH_BOOL 5U

/* Push the ordered predicate left >= right using numeric SSA operands.
 * b owns staged bytes; m/operand identities are borrowed verified FIR values.
 * Less2 preserves unordered as undefined; comparing that result with false
 * rejects NaN without relying on the loaded player's numeric NaN equality.
 * No operand expression is reevaluated; buffer failure remains sticky in b. */
static void ordered_not_less(Bytes *b, const FirModule *m, int left, int right)
{
    load(b, m, left);
    load(b, m, right);
    byte(b, 0x48);
    byte(b, 0x96);
    word(b, 2);
    byte(b, 5);
    byte(b, 0);
    byte(b, 0x49);
}


/* EN: Emit a dynamic comparison of the two captured operands.
 * AVM1 returns undefined for unordered comparisons. Test against Boolean
 * false for inclusive ordering. For strict ordering, coerce it to false.
 * RU: Сравнить два сохранённых операнда, нормализуя неупорядоченный результат. */
static void dynamic_compare(Bytes *b, const FirModule *m, const FirInstruction *in)
{
    load(b, m, in->a);
    load(b, m, in->b);
    switch (in->op)
    {
    case O_AS_EQ:
        byte(b, FIR_AVM1_EQUALS2);
        break;
    case O_AS_STRICT_EQ:
        byte(b, FIR_AVM1_STRICT_EQUALS);
        break;
    case O_AS_LT:
    case O_AS_GT:
        byte(b, in->op == O_AS_LT ? FIR_AVM1_LESS2 : FIR_AVM1_GREATER);
        byte(b, FIR_AVM1_NOT);
        byte(b, FIR_AVM1_NOT);
        break;
    case O_AS_LE:
    case O_AS_GE:
        byte(b, in->op == O_AS_LE ? FIR_AVM1_GREATER : FIR_AVM1_LESS2);
        byte(b, FVM_AVM1_SOURCE_PUSH);
        word(b, 2);
        byte(b, FIR_AVM1_PUSH_BOOL);
        byte(b, 0);
        byte(b, FIR_AVM1_STRICT_EQUALS);
        break;
    default:
        break;
    }
}
