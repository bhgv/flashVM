/* Copyright (c) 2026 bhgv
 * EN: Lower scalar and rooted values using the table profile's mapped frame.
 * RU: Перевод скаляров и ссылок с использованием карты кадров табличного профиля. */
#include "table.h"


/* EN/RU: See table.h. / См. table.h. */
void table_copy(TableEmitter *e, const FirModule *module, int destination, int source)
{
    FirType type = module->values[source].type;
    unsigned a = e->offsets[source];
    unsigned d = e->offsets[destination];
    unsigned index;
    const FirInstruction *slot = type == T_TABLE_SLOT ? table_location(module, source) : NULL;
    FirType key = slot ? module->values[slot->b].type : T_VOID;
    for (index = 0; index < table_cells(module, source); index++)
    {
        int pointer = index == 0 && type != T_F64 && type != T_I64 && type != T_I32 && type != T_BOOL &&
                      type != T_BOOL_SLOT && type != T_I32_SLOT && type != T_F64_SLOT && type != T_BIG_SLOT &&
                      type != T_BIG_RANGE;
        if (type == T_TABLE_SLOT && index == 1)
        {
            pointer = key == T_STRING || key == T_TABLE_KEY;
        }
        dis_code(&e->image, pointer ? MOVP : type == T_F64 ? MOVF : MOVL,
                 dis_frame(a + index * DIS_CELL), dis_absent, dis_frame(d + index * DIS_CELL));
    }
}


/* EN/RU: See table.h. / См. table.h. */
int table_value(TableEmitter *e, const FirModule *module, const FirInstruction *in)
{
    unsigned d = in->result < 0 ? 0 : e->offsets[in->result];
    unsigned a = in->a < 0 ? 0 : e->offsets[in->a];
    unsigned b = in->b < 0 ? 0 : e->offsets[in->b];
    switch (in->op)
    {
    case O_IF:
        dis_branch(&e->image, BEQW, dis_frame(a), dis_immediate(1), dis_block(in->yes));
        dis_branch(&e->image, JMP, dis_absent, dis_absent, dis_block(in->no));
        break;
    case O_JUMP:
        dis_branch(&e->image, JMP, dis_absent, dis_absent, dis_block(in->yes));
        break;
    case O_STRING_CONCAT:
        dis_code(&e->image, ADDC, dis_frame(b), dis_frame(a), dis_frame(d));
        break;
    case O_STRING_LEN:
        dis_code(&e->image, LENC, dis_frame(a), dis_absent, dis_frame(d));
        break;
    case O_STRING_AT:
        dis_code(&e->image, INDC, dis_frame(a), dis_frame(b), dis_frame(d));
        break;
    case O_STRING_SLICE:
        /* [GC:] Retain the source in a distinct rooted destination. SLICEC
         * can replace only that root, preserving all original string aliases. */
        dis_code(&e->image, MOVP, dis_frame(a), dis_absent, dis_frame(d));
        dis_code(&e->image, SLICEC, dis_frame(b), dis_frame(b + DIS_CELL), dis_frame(d));
        break;
    case O_REF_NIL:
        /* [GC:] The loader initializes the mapped source to canonical nil.
         * Retaining MOVP also releases an old owner on repeated execution. */
        dis_code(&e->image, MOVP, dis_data(e->nil_reference), dis_absent, dis_frame(d));
        if (in->type == T_KEY_CELL)
        {
            dis_code(&e->image, MOVL, dis_immediate(0), dis_absent, dis_frame(d + DIS_CELL));
        }
        break;
    case O_REF_LOCAL:
    case O_REF_LOAD:
        /* [GC:] Both the cell and returned SSA payload have independent roots.
         * MOVP retains first, then releases any previous destination owner. */
        table_copy(e, module, in->result, in->a);
        break;
    case O_REF_STORE:
        /* [GC:] A captured old value remains rooted even when its cell changes. */
        table_copy(e, module, in->a, in->b);
        break;
    case O_BIG_LOCAL:
        dis_code(&e->image, MOVL, dis_immediate(0), dis_absent, dis_frame(d));
        break;
    case O_BIG_STORE:
        dis_code(&e->image, MOVL, dis_frame(b), dis_absent, dis_frame(a));
        break;
    case O_BIG_LOAD:
        dis_code(&e->image, MOVL, dis_frame(a), dis_absent, dis_frame(d));
        break;
    case O_I32_LOCAL:
        dis_code(&e->image, MOVW, dis_immediate(0), dis_absent, dis_frame(d));
        break;
    case O_F64_LOCAL:
        dis_code(&e->image, MOVL, dis_immediate(0), dis_absent, dis_frame(d));
        break;
    case O_I32_STORE:
    case O_F64_STORE:
        dis_code(&e->image, in->op == O_I32_STORE ? MOVW : MOVF, dis_frame(b), dis_absent, dis_frame(a));
        break;
    case O_I32_LOAD:
    case O_F64_LOAD:
        dis_code(&e->image, in->op == O_I32_LOAD ? MOVW : MOVF, dis_frame(a), dis_absent, dis_frame(d));
        break;
    case O_BOOL_LOCAL:
        dis_code(&e->image, MOVW, dis_immediate(0), dis_absent, dis_frame(d));
        break;
    case O_BOOL_STORE:
        dis_code(&e->image, MOVW, dis_frame(b), dis_absent, dis_frame(a));
        break;
    case O_BOOL_LOAD:
        dis_code(&e->image, MOVW, dis_frame(a), dis_absent, dis_frame(d));
        break;
    case O_FADD:
    case O_FSUB:
    case O_FMUL:
    case O_FDIV:
        dis_code(&e->image, dis_numeric_opcode(in->op),
                 dis_frame(b), dis_frame(a), dis_frame(d));
        break;
    case O_BOOL_NOT:
        dis_code(&e->image, XORW, dis_frame(a), dis_immediate(1U), dis_frame(d));
        break;
    case O_ADD:
    case O_SUB:
    case O_MUL:
    case O_I32_AND:
    case O_I32_OR:
    case O_I32_XOR:
    case O_I32_DIV:
    case O_I32_MOD:
        dis_code(&e->image, dis_numeric_opcode(in->op),
                 dis_frame(b), dis_frame(a), dis_frame(d));
        dis_normalize_int(&e->image, e->integers, d, d);
        break;
    case O_I32_SHL:
    case O_I32_SHR:
        dis_shift_int(&e->image, e->integers, dis_numeric_opcode(in->op), a, b, d);
        break;
    case O_TO_INT:
        dis_normalize_int(&e->image, e->integers, a, d);
        break;
    case O_BIG_SHL:
    case O_BIG_SHR:
        dis_code(&e->image, dis_numeric_opcode(in->op), dis_frame(b), dis_frame(a), dis_frame(d));
        break;
    case O_F64_EQ:
    case O_F64_LT:
    case O_F64_LE:
    case O_BOOL_EQ:
    case O_LT:
    case O_EQ:
    case O_BIG_LT:
    case O_BIG_EQ:
    case O_STRING_LT:
    case O_STRING_EQ:
        dis_compare(&e->image, dis_numeric_opcode(in->op), a, b, d);
        break;
    case O_BIG_ADD:
    case O_BIG_SUB:
    case O_BIG_MUL:
    case O_BIG_DIV:
    case O_BIG_MOD:
    case O_BIG_AND:
    case O_BIG_OR:
    case O_BIG_XOR:
        dis_code(&e->image, dis_numeric_opcode(in->op),
                 dis_frame(b), dis_frame(a), dis_frame(d));
        break;
    case O_BIG_NOT:
        dis_code(&e->image, XORL,
                 dis_frame(a), dis_data((2U * e->traces + (unsigned)in->result) * DIS_CELL), dis_frame(d));
        break;
    case O_BIG_NEG:
        dis_code(&e->image, SUBL, dis_frame(a), dis_immediate(0), dis_frame(d));
        break;
    case O_F64:
    case O_BOOL:
    case O_I32:
    case O_I64:
        dis_code(&e->image, in->op == O_F64 ? MOVF : MOVL,
                 dis_data((2U * e->traces + (unsigned)in->result) * DIS_CELL), dis_absent, dis_frame(d));
        break;
    case O_STRING:
        dis_code(&e->image, MOVP, dis_data(e->strings[in->result]), dis_absent, dis_frame(d));
        break;
    case O_COPY:
        table_copy(e, module, in->result, in->a);
        break;
    case O_TRACE:
        dis_code(&e->image, MOVL, dis_frame(a), dis_absent, dis_data(e->next_trace * DIS_CELL));
        dis_code(&e->image, MOVW, dis_immediate(1), dis_absent, dis_data((e->traces + e->next_trace) * DIS_CELL));
        e->next_trace++;
        break;
    case O_RETURN:
        dis_code(&e->image, RET, dis_absent, dis_absent, dis_absent);
        break;
    default:
        return 0;
    }
    return 1;
}
