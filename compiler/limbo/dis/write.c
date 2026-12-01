/* Copyright (c) 2026 bhgv
 * EN: Serialize resolved instructions, layouts, linkage and literals as NC64 Dis.
 * RU: Запись разрешённых команд, раскладок, связей и литералов в NC64 Dis. */
#include "internal.h"
#include <string.h>


/* EN: Write the low octet of value to the caller's staging stream.
 * RU: Записать младший байт value в промежуточный поток. */
static void byte(FILE *out, unsigned value)
{
    fputc((int)(value & 255U), out);
}


/* EN: Write count high-to-low payload bytes using the established Dis byte order.
 * RU: Записать count байтов от старшего к младшему в принятом порядке Dis. */
static void bits(FILE *out, uint64_t value, unsigned count)
{
    while (count)
    {
        count--;
        byte(out, (unsigned)(value >> (count * 8)));
    }
}


/* EN: Emit the shortest signed30 instruction/metadata operand.
 * RU: Записать кратчайшее представление операнда signed30. */
static void signed_operand(FILE *out, int value)
{
    unsigned pattern = (unsigned)value;
    if (value >= -64 && value <= 63)
    {
        byte(out, pattern & 127U);
    }
    else if (value >= -8192 && value <= 8191)
    {
        byte(out, 128U | ((pattern >> 8) & 63U));
        byte(out, pattern);
    }
    else
    {
        bits(out, UINT32_C(0xc0000000) | (pattern & UINT32_C(0x3fffffff)), 4);
    }
}


/* EN: Write one resolved source/destination address, including indirect offsets.
 * RU: Записать адрес источника/назначения, включая косвенные смещения. */
static void address(FILE *out, Value value)
{
    if (value.mode != ABSENT)
    {
        signed_operand(out, value.offset);
        if (value.mode == INDIRECT_FP || value.mode == INDIRECT_MP)
        {
            signed_operand(out, value.extra);
        }
    }
}


/* EN: Emit one instruction, resolving local call descriptor IDs to entry PCs.
 * RU: Записать команду, заменив идентификатор локального кадра адресом функции. */
static void instruction(Compiler *c, FILE *out, const Instruction *in)
{
    static const unsigned modes[] = {192, 128, 64, 0}; /* Encodings of MP, FP, immediate and absent. */
    Value target = in->dst;
    if (in->op == CALL || in->op == SPAWN)
    {
        target.offset = (int)c->functions[target.offset - 1].entry;
    }
    byte(out, (unsigned)in->op);
    byte(out, (unsigned)((in->src.mode << 3) | target.mode) | modes[in->mid.mode]);
    if (in->mid.mode != ABSENT)
    {
        int middle = in->mid.offset;
        if (in->op == MCALL || in->op == MFRAME || in->op == MSPAWN)
        {
            middle = (int)c->imports[middle].index;
        }
        signed_operand(out, middle);
    }
    address(out, in->src);
    address(out, target);
}


/* EN: Write a native descriptor with its trailing all-scalar map bytes omitted.
 * RU: Записать нативный дескриптор, опустив нулевые байты конца карты. */
static void descriptor(FILE *out, unsigned id, unsigned size, const unsigned char *map)
{
    unsigned length = (size + CELL * 8 - 1) / (CELL * 8);
    while (length && !map[length - 1])
    {
        length--;
    }
    signed_operand(out, (int)id);
    signed_operand(out, (int)size);
    signed_operand(out, (int)length);
    fwrite(map, 1, length, out);
}


/* EN: Emit one NUL-terminated linkage spelling from its counted token.
 * RU: Записать имя связи и завершающий ноль. */
static void name(FILE *out, Token token)
{
    fwrite(token.text, 1, token.size, out);
    byte(out, 0);
}


/* EN: Write initialized module data; the descriptor initializes traced nil cells.
 * RU: Записать литералы модуля; дескриптор инициализирует ссылочные ячейки nil. */
static void data(Compiler *c, FILE *out)
{
    unsigned index;
    for (index = 0; index < c->data_count; index++)
    {
        const Datum *datum = &c->data[index];
        if (!datum->type)
        {
            continue; /* Storage reserved for zero-initialized globals. */
        }
        switch (datum->type->kind)
        {
            case T_NIL:
                continue;
            case T_STRING:
                if (!datum->length)
                {
                    /* Empty Limbo strings have the native nil-string representation. */
                    continue;
                }
                byte(out, 3U << 4); /* DEFS with an explicit byte count. */
                signed_operand(out, (int)datum->length);
                signed_operand(out, (int)(index * CELL));
                fwrite(datum->text, 1, datum->length, out);
                break;
            default:
                byte(out, datum->type->kind == T_REAL ? 0x41 : 0x81); /* One DEFF or DEFL. */
                signed_operand(out, (int)(index * CELL));
                bits(out, datum->bits, CELL);
                break;
        }
    }
    byte(out, 0);
}


/* EN: Emit selected import signatures in each load site's ordinal order.
 * RU: Записать выбранные сигнатуры импорта в порядке номеров load. */
static void load_table(Compiler *c, FILE *out)
{
    unsigned table;
    signed_operand(out, (int)c->load_count);
    for (table = 0; table < c->load_count; table++)
    {
        unsigned index;
        for (index = 0; index < c->module_count; index++)
        {
            Module *module = &c->modules[index];
            if (module->import_index == (int)table)
            {
                Import *ordered[IMPORT_LIMIT];
                unsigned count = ordered_imports(c, module, ordered);
                unsigned function;
                signed_operand(out, (int)count);
                for (function = 0; function < count; function++)
                {
                    bits(out, ordered[function]->prototype.signature, 4);
                    name(out, ordered[function]->prototype.name);
                }
                break;
            }
        }
    }
    byte(out, 0);
}


/* EN: Write a fully lowered c to out, with path as the original source locator.
 * Returns zero on staging I/O failure; the caller owns streams and publication.
 * RU: Записать скомпилированный модуль с путём path. Вернуть ноль при ошибке записи. */
int write_module(Compiler *c, FILE *out, const char *path)
{
    unsigned index;
    unsigned exports = 0;
    unsigned largest = 0;
    unsigned char roots[DATA_LIMIT / 8] = {0};
    Function *entry = NULL;
    for (index = 0; index < c->function_count; index++)
    {
        Function *fn = &c->functions[index];
        if (fn->exported)
        {
            exports++;
            if (token_is(fn->prototype.name, "init"))
            {
                entry = fn;
            }
        }
        if (fn->extent > largest)
        {
            largest = fn->extent;
        }
    }
    if (entry && (entry->prototype.count || entry->prototype.result->kind != T_VOID))
    {
        compiler_error(c, entry->body, "NC64 runnable init must have no arguments or result");
        return 0;
    }

    signed_operand(out, 819264); /* Native-cell Dis magic. */
    signed_operand(out, c->load_count ? 64 : 0); /* HASLDT when LOAD is used. */
    signed_operand(out, (int)(largest + 4096));
    signed_operand(out, (int)c->code_count);
    signed_operand(out, (int)(c->data_count * CELL));
    signed_operand(out, (int)(1 + c->function_count + c->descriptor_count));
    signed_operand(out, (int)exports);
    signed_operand(out, entry ? (int)entry->entry : -1);
    signed_operand(out, entry ? (int)entry->descriptor : -1);
    for (index = 0; index < c->code_count; index++)
    {
        instruction(c, out, &c->code[index]);
    }
    for (index = 0; index < c->data_count; index++)
    {
        if (c->data[index].type)
        {
            map_type(roots, c->data[index].type, index * CELL);
        }
    }
    for (index = 0; index < c->global_count; index++)
    {
        Value slot = c->globals[index].value;
        map_type(roots, slot.type, (unsigned)slot.offset);
    }
    descriptor(out, 0, c->data_count * CELL, roots);
    for (index = 0; index < c->function_count; index++)
    {
        Function *fn = &c->functions[index];
        descriptor(out, fn->descriptor, fn->extent, fn->roots);
    }
    for (index = 0; index < c->descriptor_count; index++)
    {
        const Descriptor *desc = &c->descriptors[index];
        descriptor(out, c->function_count + 1 + index, desc->size, desc->roots);
    }
    data(c, out);
    name(out, c->implemented->name);
    for (index = 0; index < c->function_count; index++)
    {
        Function *fn = &c->functions[index];
        if (fn->exported)
        {
            signed_operand(out, (int)fn->entry);
            signed_operand(out, (int)fn->descriptor);
            bits(out, fn->prototype.signature, 4);
            name(out, fn->prototype.name);
        }
    }
    if (c->load_count)
    {
        load_table(c, out);
    }
    name(out, (Token){path, strlen(path)});
    return !ferror(out);
}
