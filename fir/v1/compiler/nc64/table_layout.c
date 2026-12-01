/* Copyright (c) 2026 bhgv
 * EN: Build root maps and byte layouts for table and string values.
 * RU: Построение карт корней и байтовых раскладок таблиц и строк. */
#include "table.h"


/* EN: Set the GC bit for one aligned reference at byte offset.
 * RU: Выставить бит GC для ссылки по выровненному смещению offset. */
static void root(unsigned char *map, unsigned offset)
{
    unsigned cell = offset / DIS_CELL;
    map[cell / 8U] |= (unsigned char)(128U >> (cell % 8U));
}


/* EN/RU: See table.h. / См. table.h. */
const FirInstruction *table_location(const FirModule *module, int value)
{
    int step;
    for (step = 0; step < FIR_LIMIT; step++)
    {
        int defining;
        const FirInstruction *in;
        if (value < 0 || value >= module->value_count)
        {
            return NULL;
        }
        defining = module->values[value].definition;
        if (defining < 0)
        {
            return NULL;
        }
        in = &module->instructions[defining];
        if (in->op == O_TABLE_INDEX)
        {
            return in;
        }
        if (in->op != O_COPY)
        {
            return NULL;
        }
        value = in->a;
    }
    return NULL;
}


/* EN/RU: See table.h. / См. table.h. */
unsigned table_cells(const FirModule *module, int value)
{
    FirType type = module->values[value].type;
    if (type == T_TABLE_RANGE || type == T_STRING_RANGE)
    {
        return 3U;
    }
    if (type == T_TABLE_SLOT)
    {
        const FirInstruction *in = table_location(module, value);
        return in && module->values[in->b].type == T_TABLE_KEY ? 3U : 2U;
    }
    return type == T_BIG_RANGE || type == T_TABLE_KEY || type == T_KEY_CELL ? 2U : 1U;
}


/* EN/RU: See table.h. / См. table.h. */
int table_layout(TableEmitter *e, const FirModule *module, char *error, size_t capacity)
{
    unsigned offset = MODULE_SLOT + DIS_CELL;
    unsigned strings = 1; /* The imported module path is always the first String root. */
    int i;
    unsigned nil_roots = 0;
    if (module->channels)
    {
        snprintf(error, capacity, "Dis table backend does not implement channel requirements");
        return 0;
    }
    e->import_count = SLICE + 1U;
    root(e->frame_map, MODULE_SLOT);
    for (i = 0; i < module->value_count; i++)
    {
        FirType type = module->values[i].type;
        e->offsets[i] = offset;
        if (type == T_TABLE_BIG || type == T_KEYS || type == T_STRING || type == T_TABLE_KEY || type == T_TABLE_RANGE ||
            type == T_STRING_RANGE || (type >= T_STRING_CELL && type <= T_KEY_CELL))
        {
            root(e->frame_map, offset);
        }
        else if (type == T_TABLE_SLOT)
        {
            const FirInstruction *in = table_location(module, i);
            if (!in)
            {
                snprintf(error, capacity, "unsupported Dis table location provenance");
                return 0;
            }
            root(e->frame_map, offset);
            if (module->values[in->b].type == T_STRING || module->values[in->b].type == T_TABLE_KEY)
            {
                root(e->frame_map, offset + DIS_CELL);
            }
        }
        else if (type != T_F64 && type != T_I64 && type != T_I32 && type != T_BOOL && type != T_BOOL_SLOT &&
                 type != T_I32_SLOT && type != T_F64_SLOT && type != T_BIG_SLOT && type != T_BIG_RANGE)
        {
            snprintf(error, capacity, "type outside Dis table backend coverage");
            return 0;
        }
        offset += table_cells(module, i) * DIS_CELL;
    }
    e->call_frame = offset;
    e->status = offset + DIS_CELL;
    e->frame_size = offset + 3U * DIS_CELL; /* Raw frame pointer plus scalar (status,big) pair. */
    for (i = 0; i < module->count; i++)
    {
        const FirInstruction *in = &module->instructions[i];
        if (in->removed)
        {
            continue;
        }
        if (((in->op >= O_TABLE_COUNT && in->op <= O_TABLE_DELETE) || in->op == O_TABLE_INDEX ||
             (in->op >= O_TABLE_RANGE && in->op <= O_RUNE_TEXT)) &&
            e->import_count < RUNE_TEXT + 1U)
        {
            e->import_count = RUNE_TEXT + 1U;
        }
        if (in->op == O_TABLE_LOCK || in->op == O_TABLE_UNLOCK)
        {
            e->import_count = RELEASE + 1U;
        }
        if (in->op == O_REF_NIL)
        {
            nil_roots = 1;
        }
        if (in->op == O_STRING)
        {
            strings++;
        }
        else if (in->op == O_TRACE)
        {
            if (module->values[in->a].type != T_I64 && module->values[in->a].type != T_I32 &&
                module->values[in->a].type != T_BOOL)
            {
                snprintf(error, capacity, "Dis table trace requires big or bool");
                return 0;
            }
            e->traces++;
        }
    }
    e->plain_cells = 2U * e->traces + (unsigned)module->value_count;
    e->integers = (DisIntLayout){e->plain_cells * DIS_CELL, (e->plain_cells + 1U) * DIS_CELL, 1};
    e->plain_cells += 2U;
    offset = e->plain_cells * DIS_CELL;
    root(e->data_map, offset);
    offset += DIS_CELL;
    for (i = 0; i < module->count; i++)
    {
        const FirInstruction *in = &module->instructions[i];
        if (!in->removed && in->op == O_STRING)
        {
            e->strings[in->result] = offset;
            root(e->data_map, offset);
            offset += DIS_CELL;
        }
    }
    if (nil_roots)
    {
        e->nil_reference = offset;
        root(e->data_map, offset);
    }
    e->data_size = (e->plain_cells + strings + nil_roots) * DIS_CELL;
    return 1;
}
