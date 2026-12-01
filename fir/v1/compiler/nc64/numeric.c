/* Copyright (c) 2026 bhgv
 * EN: Shared lowering of i32 normalization, checked shifts and predicate values.
 * RU: Общий перевод нормализации i32, проверенных сдвигов и результатов сравнений. */
#include "image.h"


/* EN/RU: See image.h. / См. image.h. */
DisOpcode dis_numeric_opcode(FirOp op)
{
    static const DisOpcode operations[] = {
        [O_ADD] = ADDW,
        [O_SUB] = SUBW,
        [O_MUL] = MULW,
        [O_I32_DIV] = DIVW,
        [O_I32_MOD] = MODW,
        [O_I32_AND] = ANDW,
        [O_I32_OR] = ORW,
        [O_I32_XOR] = XORW,
        [O_FADD] = ADDF,
        [O_FSUB] = SUBF,
        [O_FMUL] = MULF,
        [O_FDIV] = DIVF,
        [O_BIG_ADD] = ADDL,
        [O_BIG_SUB] = SUBL,
        [O_BIG_MUL] = MULL,
        [O_BIG_DIV] = DIVL,
        [O_BIG_MOD] = MODL,
        [O_BIG_AND] = ANDL,
        [O_BIG_OR] = ORL,
        [O_BIG_XOR] = XORL,
        [O_BIG_SHL] = SHLL,
        [O_BIG_SHR] = SHRL,
        [O_I32_SHL] = SHLL,
        [O_I32_SHR] = SHRL,
        [O_F64_EQ] = BEQF,
        [O_F64_LT] = BLTF,
        [O_F64_LE] = BLEF,
        [O_BIG_LT] = BLTL,
        [O_BIG_EQ] = BEQL,
        [O_LT] = BLTW,
        [O_EQ] = BEQW,
        [O_BOOL_EQ] = BEQW,
        [O_STRING_LT] = BLTC,
        [O_STRING_EQ] = BEQC,
    }; /* Indexed by the operations selected by scalar.c and table_values.c. */
    return operations[op];
}


/* EN/RU: See image.h. / См. image.h. */
void dis_normalize_int(DisImage *image, DisIntLayout layout, unsigned src, unsigned dst)
{
    FirNc64Operand result = dis_frame(dst);
    if (layout.data_in_middle)
    {
        dis_code(image, ANDW, dis_frame(src), dis_data(layout.mask), result);
        dis_code(image, XORW, result, dis_data(layout.sign), result);
    }
    else
    {
        dis_code(image, ANDW, dis_data(layout.mask), dis_frame(src), result);
        dis_code(image, XORW, dis_data(layout.sign), result, result);
    }
    dis_code(image, SUBW, dis_data(layout.sign), result, result);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_shift_int(DisImage *image, DisIntLayout layout, DisOpcode op, unsigned x, unsigned count, unsigned dst)
{
    unsigned failed = image->next_label++;
    unsigned done = image->next_label++;
    dis_branch(image, BGTW, dis_immediate(0), dis_frame(count), failed);
    dis_branch(image, BLEW, dis_immediate(32), dis_frame(count), failed);
    dis_code(image, op, dis_frame(count), dis_frame(x), dis_frame(dst));
    dis_normalize_int(image, layout, dst, dst);
    dis_branch(image, JMP, dis_absent, dis_absent, done);
    dis_label(image, failed);
    /* Invalid i32 counts reach the VM's existing checked big-shift error. */
    dis_code(image, SHLL, dis_immediate(64), dis_frame(x), dis_frame(dst));
    dis_label(image, done);
}


/* EN/RU: See image.h. / См. image.h. */
void dis_compare(DisImage *image, DisOpcode op, unsigned left, unsigned right, unsigned dst)
{
    unsigned yes = image->next_label++;
    unsigned done = image->next_label++;
    dis_code(image, MOVW, dis_immediate(0), dis_absent, dis_frame(dst));
    dis_branch(image, op, dis_frame(left), dis_frame(right), yes);
    dis_branch(image, JMP, dis_absent, dis_absent, done);
    dis_label(image, yes);
    dis_code(image, MOVW, dis_immediate(1), dis_absent, dis_frame(dst));
    dis_label(image, done);
}
