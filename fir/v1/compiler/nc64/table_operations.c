/* Copyright (c) 2026 bhgv
 * EN: Lower typed table and string operations through the native Bigtable ABI.
 * RU: Перевод типизированных операций над таблицами и строками через ABI Bigtable. */
#include "table.h"


/* EN: Prepare the typed callee frame for the selected import ordinal.
 * RU: Подготовить кадр вызова для выбранного номера импорта. */
static void call_begin(TableEmitter *e, unsigned import)
{
    dis_code(&e->image, MFRAME, dis_frame(MODULE_SLOT), dis_immediate(import), dis_frame(e->call_frame));
}


/* EN: Copy source's frame cell into argument index using the selected retain/move opcode.
 * RU: Скопировать ячейку source в аргумент index выбранной командой перемещения. */
static void argument(TableEmitter *e, DisOpcode op, unsigned source, unsigned index)
{
    dis_code(&e->image, op, dis_frame(source), dis_absent, dis_frame_member(e->call_frame, ARGUMENTS + index * DIS_CELL));
}


/* EN: Call import with the prepared frame and optional destination byte offset (-1 omits it).
 * RU: Вызвать import с подготовленным кадром и байтовым смещением результата (-1 пропускает его). */
static void call_end(TableEmitter *e, unsigned import, int destination)
{
    if (destination >= 0)
    {
        dis_code(&e->image, LEA,
                 dis_frame((unsigned)destination), dis_absent, dis_frame_member(e->call_frame, RETURN_ADDRESS));
    }
    dis_code(&e->image, MCALL, dis_frame(e->call_frame), dis_immediate(import), dis_frame(MODULE_SLOT));
}


/* EN: Check the native call status before publishing a value to the destination.
 * RU: Проверить статус нативного вызова перед публикацией значения. */
static void require_ok(TableEmitter *e)
{
    call_begin(e, REQUIRE_OK);
    argument(e, MOVW, e->status, 0);
    call_end(e, REQUIRE_OK, -1);
}


/* EN/RU: See table.h. / См. table.h. */
int table_operation(TableEmitter *e, const FirModule *module, const FirInstruction *in)
{
    unsigned d = in->result < 0 ? 0 : e->offsets[in->result];
    unsigned a = in->a < 0 ? 0 : e->offsets[in->a];
    unsigned b = in->b < 0 ? 0 : e->offsets[in->b];
    unsigned import;
    const FirInstruction *slot;
    switch (in->op)
    {
    case O_TABLE_LOCK:
    case O_TABLE_UNLOCK:
        import = in->op == O_TABLE_LOCK ? ACQUIRE : RELEASE;
        call_begin(e, import);
        argument(e, MOVP, a, 0);
        call_end(e, import, -1);
        break;
    case O_TABLE_NEW:
        call_begin(e, CREATE);
        call_end(e, CREATE, (int)d);
        break;
    case O_TABLE_INDEX:
        if (module->values[in->b].type == T_I64)
        {
            call_begin(e, RESOLVE_INDEX);
            argument(e, MOVP, a, 0);
            argument(e, MOVL, b, 1);
            call_end(e, RESOLVE_INDEX, (int)(d + DIS_CELL));
        }
        dis_code(&e->image, MOVP, dis_frame(a), dis_absent, dis_frame(d));
        if (module->values[in->b].type != T_I64)
        {
            dis_code(&e->image, module->values[in->b].type == T_STRING || module->values[in->b].type == T_TABLE_KEY ? MOVP : MOVL,
                     dis_frame(b), dis_absent, dis_frame(d + DIS_CELL));
        }
        if (module->values[in->b].type == T_TABLE_KEY)
        {
            dis_code(&e->image, MOVL, dis_frame(b + DIS_CELL), dis_absent, dis_frame(d + 2U * DIS_CELL));
        }
        break;
    case O_TABLE_HAS:
    case O_TABLE_DELETE:
    case O_TABLE_LOAD:
    case O_TABLE_STORE:
        slot = table_location(module, in->a);
        if (module->values[slot->b].type == T_TABLE_KEY)
        {
            import = in->op == O_TABLE_STORE ? SET_KEY : in->op == O_TABLE_DELETE ? DEL_KEY : GET_KEY;
        }
        else
        {
            import = in->op == O_TABLE_STORE    ? (module->values[slot->b].type == T_STRING ? SET_TEXT : SET_INDEX)
                     : in->op == O_TABLE_DELETE ? (module->values[slot->b].type == T_STRING ? DEL_TEXT : DEL_INDEX)
                                                : (module->values[slot->b].type == T_STRING ? GET_TEXT : GET_INDEX);
        }
        call_begin(e, import);
        argument(e, MOVP, a, 0);
        argument(e,
                 module->values[slot->b].type == T_STRING || module->values[slot->b].type == T_TABLE_KEY ? MOVP
                                                                                                         : MOVL,
                 a + DIS_CELL,
                 1);
        if (module->values[slot->b].type == T_TABLE_KEY)
        {
            argument(e, MOVL, a + 2U * DIS_CELL, 2);
        }
        if (in->op == O_TABLE_STORE)
        {
            argument(e, MOVL, b, module->values[slot->b].type == T_TABLE_KEY ? 3 : 2);
        }
        call_end(e, import, (int)e->status);
        if (in->op == O_TABLE_HAS || in->op == O_TABLE_DELETE)
        {
            call_begin(e, PRESENT);
            argument(e, MOVW, e->status, 0);
            call_end(e, PRESENT, (int)d);
        }
        else
        {
            require_ok(e);
        }
        if (in->op == O_TABLE_LOAD)
        {
            dis_code(&e->image, MOVL, dis_frame(e->status + DIS_CELL), dis_absent, dis_frame(d));
        }
        break;
    case O_TO_BIG:
    case O_TO_TEXT:
        if ((in->op == O_TO_BIG && (module->values[in->a].type == T_I64 || module->values[in->a].type == T_I32 ||
                                    module->values[in->a].type == T_BOOL)) ||
            (in->op == O_TO_TEXT && module->values[in->a].type == T_STRING))
        {
            table_copy(e, module, in->result, in->a);
        }
        else
        {
            FirType type = module->values[in->a].type;
            import = type == T_TABLE_KEY ? (in->op == O_TO_BIG ? KEY_BIG : KEY_TEXT)
                                         : (in->op == O_TO_BIG ? BIG_FROM_TEXT : TEXT_FROM_BIG);
            call_begin(e, import);
            argument(e, type == T_I64 || type == T_I32 || type == T_BOOL ? MOVL : MOVP, a, 0);
            if (type == T_TABLE_KEY)
            {
                argument(e, MOVL, a + DIS_CELL, 1);
            }
            call_end(e, import, (int)d);
        }
        break;
    case O_VALUE_TYPE:
        if (module->values[in->a].type == T_TABLE_KEY)
        {
            call_begin(e, KEY_TYPE);
            argument(e, MOVP, a, 0);
            argument(e, MOVL, a + DIS_CELL, 1);
            call_end(e, KEY_TYPE, (int)d);
        }
        else
        {
            FirType type = module->values[in->a].type;
            unsigned kind = (type == T_I32 || type == T_BOOL) ? 4U
                            : type == T_I64                   ? 0U
                            : type == T_STRING                ? 1U
                            : type == T_TABLE_BIG             ? 2U
                                                              : 3U;
            call_begin(e, TYPE_NAME);
            dis_code(&e->image, MOVW, dis_immediate(kind), dis_absent, dis_frame_member(e->call_frame, ARGUMENTS));
            call_end(e, TYPE_NAME, (int)d);
        }
        break;
    case O_KEYS_AT:
        call_begin(e, KEY_CHECK);
        argument(e, MOVP, a, 0);
        argument(e, MOVL, b, 1);
        call_end(e, KEY_CHECK, -1);
        dis_code(&e->image, MOVP, dis_frame(a), dis_absent, dis_frame(d));
        dis_code(&e->image, MOVL, dis_frame(b), dis_absent, dis_frame(d + DIS_CELL));
        break;
    case O_TABLE_COUNT:
    case O_TABLE_LEN:
    case O_TABLE_KEYS:
    case O_KEYS_LEN:
        import = in->op == O_TABLE_COUNT  ? COUNT
                 : in->op == O_TABLE_LEN  ? LENGTH
                 : in->op == O_TABLE_KEYS ? KEYS_OF
                                          : KEY_LEN;
        call_begin(e, import);
        argument(e, MOVP, a, 0);
        call_end(e, import, (int)d);
        break;
    case O_BIG_RANGE:
        call_begin(e, RANGE_CHECK);
        argument(e, MOVL, a, 0);
        argument(e, MOVL, b, 1);
        call_end(e, RANGE_CHECK, -1);
        dis_code(&e->image, MOVL, dis_frame(a), dis_absent, dis_frame(d));
        dis_code(&e->image, MOVL, dis_frame(b), dis_absent, dis_frame(d + DIS_CELL));
        break;
    case O_RUNE_TEXT:
        call_begin(e, RUNE_TEXT);
        argument(e, MOVW, a, 0);
        call_end(e, RUNE_TEXT, (int)d);
        break;
    case O_STRING_CHAR_RANGE:
        call_begin(e, STRING_INDEX);
        argument(e, MOVP, a, 0);
        argument(e, MOVW, b, 1);
        call_end(e, STRING_INDEX, (int)(d + DIS_CELL));
        dis_code(&e->image, MOVP, dis_frame(a), dis_absent, dis_frame(d));
        break;
    case O_STRING_RANGE:
    case O_TABLE_RANGE:
        import = in->op == O_STRING_RANGE ? STRING_RANGE : SLICE_RANGE;
        call_begin(e, import);
        argument(e, MOVP, a, 0);
        argument(e, MOVL, b, 1);
        argument(e, MOVL, b + DIS_CELL, 2);
        call_end(e, import, (int)(d + DIS_CELL));
        dis_code(&e->image, MOVP, dis_frame(a), dis_absent, dis_frame(d));
        break;
    case O_STRING_SPLICE:
    case O_TABLE_SPLICE:
        import = in->op == O_STRING_SPLICE ? STRING_SPLICE : SPLICE;
        call_begin(e, import);
        argument(e, MOVP, a, 0);
        argument(e, MOVL, a + DIS_CELL, 1);
        argument(e, MOVL, a + 2U * DIS_CELL, 2);
        argument(e, MOVP, b, 3);
        call_end(e, import, in->op == O_STRING_SPLICE ? (int)d : (int)e->status);
        if (in->op == O_STRING_SPLICE)
        {
            break;
        }
        call_begin(e, REQUIRE_OK);
        argument(e, MOVW, e->status, 0);
        call_end(e, REQUIRE_OK, -1);
        break;
    case O_TABLE_SLICE:
        call_begin(e, SLICE);
        argument(e, MOVP, a, 0);
        argument(e, MOVL, b, 1);
        argument(e, MOVL, b + DIS_CELL, 2);
        call_end(e, SLICE, (int)d);
        break;
    default:
        return 0;
    }
    return 1;
}
