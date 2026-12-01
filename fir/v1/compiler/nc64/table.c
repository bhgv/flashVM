/* Copyright (c) 2026 bhgv
 * EN: Assemble and link a typed table or string module with its checked import table.
 * RU: Сборка и линковка модуля таблиц или строк с проверяемым импортом. */
#include "table.h"
#include <stdlib.h>
#include <string.h>


/* EN: Exact names and structural signatures for the fixed Bigtable import ordinals.
 * RU: Имена и структурные сигнатуры для фиксированных номеров импорта Bigtable. */
typedef struct
{
    const char *name;   /* Exact exported function name. */
    uint32_t signature; /* Checked structural signature from the matching bigtable.m contract. */
} Import;


static const Import imports[] = {
    {"create", UINT32_C(0xf9bff31f)},       {"getindex", UINT32_C(0xd03b2e8c)},
    {"gettext", UINT32_C(0x7a1ec3e7)},      {"indexcheck", UINT32_C(0x93504811)},
    {"keylen", UINT32_C(0x6c3299de)},       {"keysof", UINT32_C(0xa4157ed7)},
    {"length", UINT32_C(0x6c3299de)},       {"rangecheck", UINT32_C(0xd039b06a)},
    {"requireok", UINT32_C(0xb1f25db6)},    {"setindex", UINT32_C(0xe420e8cf)},
    {"settext", UINT32_C(0xb244346a)},      {"keycheck", UINT32_C(0x6c3c4973)},
    {"getkey", UINT32_C(0x420ebc79)},       {"setkey", UINT32_C(0x9ea8730a)},
    {"bigfromtext", UINT32_C(0xbb695870)},  {"textfrombig", UINT32_C(0x72c1d264)},
    {"keybig", UINT32_C(0xa56b6949)},       {"keytext", UINT32_C(0x85cca8a1)},
    {"typename", UINT32_C(0xa9b8ab85)},     {"keytype", UINT32_C(0x85cca8a1)},
    {"slice", UINT32_C(0x71c4132a)},        {"count", UINT32_C(0x6c3299de)},
    {"delindex", UINT32_C(0xfff0be39)},     {"deltext", UINT32_C(0x9cbcf924)},
    {"delkey", UINT32_C(0x3c90594b)},       {"present", UINT32_C(0xe67bf126)},
    {"resolveindex", UINT32_C(0xa56b6949)}, {"slicerange", UINT32_C(0xf9209958)},
    {"splice", UINT32_C(0x85a03aad)},       {"stringrange", UINT32_C(0xeb01387b)},
    {"stringsplice", UINT32_C(0xe98bc080)}, {"stringindex", UINT32_C(0x8341f3aa)},
    {"runetext", UINT32_C(0xa9b8ab85)},     {"acquire", UINT32_C(0xd5819364)},
    {"release", UINT32_C(0xd5819364)}}; /* Loader checks every signature before any generated native call can run. */


/* EN: Append one copied UTF-8 literal at the mapped byte offset.
 * RU: Добавить копию литерала UTF-8 по указанному байтовому смещению. */
static void string_data(DisImage *image, unsigned offset, const char *text)
{
    size_t size = strlen(text);
    dis_octet(image, 3U << 4); /* Extended-count DEFS initializer. */
    dis_number(image, (unsigned)size);
    dis_number(image, offset);
    dis_bytes(image, text, size);
}


/* EN: Retain descriptors, initializers and checked imports in Dis section order.
 * RU: Сохранить дескрипторы, начальные значения и импорт в порядке секций Dis. */
static void module_data(TableEmitter *e, const FirModule *module)
{
    DisImage *image = &e->image;
    unsigned i;
    dis_descriptor(image, 0, e->data_size, e->data_map);
    dis_descriptor(image, 1, e->frame_size, e->frame_map);
    if (e->plain_cells)
    {
        dis_octet(image, 8U << 4); /* Existing extended-count DEFL initializer. */
        dis_number(image, e->plain_cells);
        dis_number(image, 0);
        for (i = 0; i < 2U * e->traces; i++)
        {
            dis_bits64(image, 0);
        }
        for (i = 0; i < (unsigned)module->value_count; i++)
        {
            int defining = module->values[i].definition;
            const FirInstruction *in = defining < 0 ? NULL : &module->instructions[defining];
            uint64_t real_bits = 0;
            if (in && in->op == O_F64)
            {
                memcpy(&real_bits, &in->real, sizeof(real_bits));
            }
            dis_bits64(image,
                 in && !in->removed ? (in->op == O_F64                         ? real_bits
                                       : in->op == O_I64                       ? (uint64_t)in->big
                                       : (in->op == O_BOOL || in->op == O_I32) ? (uint64_t)(int64_t)in->integer
                                       : in->op == O_BIG_NOT                   ? UINT64_MAX
                                                                               : 0)
                                    : 0);
        }
        dis_bits64(image, UINT64_C(4294967295));
        dis_bits64(image, UINT64_C(2147483648));
    }
    string_data(image, e->plain_cells * DIS_CELL, "$Bigtable");
    for (i = 0; i < (unsigned)module->count; i++)
    {
        const FirInstruction *in = &module->instructions[i];
        if (!in->removed && in->op == O_STRING)
        {
            string_data(image, e->strings[in->result], in->text);
        }
    }
    dis_octet(image, 0);   /* End data initializers. */
    dis_bytes(image, module->module, strlen(module->module) + 1);
    dis_number(image, 1); /* One import interface. */
    dis_number(image, e->import_count);
    for (i = 0; i < e->import_count; i++)
    {
        dis_word(image, imports[i].signature);
        dis_bytes(image, imports[i].name, strlen(imports[i].name) + 1);
    }
    dis_octet(image, 0); /* Existing import-list terminator. */
    dis_octet(image, 0); /* Empty source path; source FIRDBG1 remains a separate artifact. */
}


/* EN: Lower one verified module in physical block order. The linker resolves every edge.
 * RU: Перевести проверенный модуль в порядке блоков. Адреса переходов разрешит линкер. */
static int lower(TableEmitter *e, const FirModule *module, char *error, size_t capacity)
{
    int block = -1;
    int index;
    dis_code(&e->image, LOAD, dis_data(e->plain_cells * DIS_CELL), dis_immediate(0), dis_frame(MODULE_SLOT));
    for (index = 0; index < module->count; index++)
    {
        const FirInstruction *in = &module->instructions[index];
        if (in->removed)
        {
            continue;
        }
        if (in->block != block)
        {
            block = in->block;
            dis_label(&e->image, dis_block(block));
        }
        if (!table_value(e, module, in) && !table_operation(e, module, in))
        {
            snprintf(error, capacity, "line %d: operation outside Dis table backend coverage", in->line);
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See image.h. / См. image.h. */
int dis_table(FILE *output, const FirModule *module, char *error, size_t capacity)
{
    TableEmitter *e = calloc(1, sizeof(*e));
    int ok = 0;
    if (!e)
    {
        snprintf(error, capacity, "Dis table layout allocation failed");
        return 0;
    }
    if (table_layout(e, module, error, capacity))
    {
        e->image = dis_image(module, e->frame_size, e->data_size, HAS_IMPORTS);
        if (lower(e, module, error, capacity))
        {
            module_data(e, module);
            ok = dis_link(&e->image, output, error, capacity);
        }
        else
        {
            fir_nc64_destroy(e->image.module);
        }
    }
    free(e);
    return ok;
}
