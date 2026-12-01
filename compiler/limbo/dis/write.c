/* Copyright (c) 2026 bhgv
 * EN: Lower checked instructions, layouts, linkage and literals into NC64 FIR.
 * RU: Перевод проверенных команд, раскладок, связей и литералов в FIR NC64. */
#include "internal.h"
#include "fir_nc64.h"
#include "nc64_link.h"
#include <string.h>


/* EN: Owned FIR unit and sticky allocation status for one output.
 * RU: Модуль FIR и признак ошибки выделения памяти для одного результата. */
typedef struct
{
    FirNc64Module *module; /* Built by this writer and borrowed by the linker. */
    int ok;               /* Every record was retained successfully. */
} Output;


/* EN: Copy size bytes into out, retaining the first failure.
 * RU: Скопировать size байтов в out с сохранением первой ошибки. */
static void bytes(Output *out, const void *data, size_t size)
{
    out->ok = out->ok && fir_nc64_bytes(out->module, data, size);
}


/* EN: Append the low octet of value to out.
 * RU: Добавить в out младший байт value. */
static void byte(Output *out, unsigned value)
{
    unsigned char octet = (unsigned char)value;
    bytes(out, &octet, sizeof(octet));
}


/* EN: Append count high-to-low bytes of value, with count at most eight.
 * RU: Добавить count байтов value от старшего к младшему, не более восьми. */
static void bits(Output *out, uint64_t value, unsigned count)
{
    unsigned char packed[8];
    unsigned index;
    for (index = 0; index < count; index++)
    {
        packed[index] = (unsigned char)(value >> ((count - index - 1) * 8));
    }
    bytes(out, packed, count);
}


/* EN: Add an ordinary signed field to out for link-time encoding.
 * RU: Добавить в out знаковое поле для кодирования линкером. */
static void signed_operand(Output *out, int value)
{
    out->ok = out->ok && fir_nc64_number(out->module, FIR_NC64_SIGNED, value);
}


/* EN: Add a code label to out, or an ordinary -1 field for a missing entry.
 * RU: Добавить в out метку кода либо обычное поле -1 при отсутствии точки входа. */
static void code_address(Output *out, int label)
{
    out->ok = out->ok && fir_nc64_number(out->module,
        label == -1 ? FIR_NC64_SIGNED : FIR_NC64_TARGET, label);
}


/* EN: Copy a Value's address fields, marking first as a label when relocatable is true.
 * RU: Скопировать поля адреса Value и отметить first как метку, если задан relocatable. */
static FirNc64Operand address(Value value, int relocatable)
{
    return (FirNc64Operand){(FirNc64Mode)value.mode, value.offset, value.extra, relocatable};
}


/* EN: Lower the instruction with label id, preserving branch targets and resolving import ordinals.
 * RU: Перевести команду с меткой id, сохранив цели перехода и номера импортов. */
static void instruction(const Compiler *c, Output *out, unsigned id)
{
    const Instruction *in = &c->code[id];
    Value target = in->dst;
    Value middle = in->mid;
    int relocatable = in->op == JMP || (in->op >= BEQB && in->op <= BGEC) ||
        (in->op >= BNEL && in->op <= BEQL);
    FirNc64Instruction code;
    if (in->op == CALL || in->op == SPAWN)
    {
        target.offset = (int)c->functions[target.offset - 1].entry;
        relocatable = 1;
    }
    if (in->op == MCALL || in->op == MFRAME || in->op == MSPAWN)
    {
        middle.offset = (int)c->imports[middle.offset].index;
    }
    code = (FirNc64Instruction){(unsigned)in->op, id, address(in->src, 0),
        address(middle, 0), address(target, relocatable)};
    out->ok = out->ok && fir_nc64_code(out->module, &code);
}


/* EN: Write a native descriptor with its trailing all-scalar map bytes omitted.
 * RU: Записать нативный дескриптор, опустив нулевые байты конца карты. */
static void descriptor(Output *out, unsigned id, unsigned size, const unsigned char *map)
{
    unsigned length = (size + CELL * 8 - 1) / (CELL * 8);
    while (length && !map[length - 1])
    {
        length--;
    }
    signed_operand(out, (int)id);
    signed_operand(out, (int)size);
    signed_operand(out, (int)length);
    bytes(out, map, length);
}


/* EN: Emit one NUL-terminated linkage spelling from its counted token.
 * RU: Записать имя связи и завершающий ноль. */
static void name(Output *out, Token token)
{
    bytes(out, token.text, token.size);
    byte(out, 0);
}


/* EN: Write initialized module data; the descriptor initializes traced nil cells.
 * RU: Записать литералы модуля; дескриптор инициализирует ссылочные ячейки nil. */
static void data(const Compiler *c, Output *out)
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
                bytes(out, datum->text, datum->length);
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
static void load_table(Compiler *c, Output *out)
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


/* EN: Fill a FIR unit in NC64 section order, retaining path in its source metadata.
 * RU: Заполнить FIR в порядке секций NC64, сохранив путь path в метаданных. */
static void lower(Compiler *c, Output *out, const char *path)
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
        return;
    }

    signed_operand(out, 819264); /* Native-cell Dis magic. */
    signed_operand(out, c->load_count ? 64 : 0); /* HASLDT when LOAD is used. */
    signed_operand(out, (int)(largest + 4096));
    signed_operand(out, (int)c->code_count);
    signed_operand(out, (int)(c->data_count * CELL));
    signed_operand(out, (int)(1 + c->function_count + c->descriptor_count));
    signed_operand(out, (int)exports);
    code_address(out, entry ? (int)entry->entry : -1);
    signed_operand(out, entry ? (int)entry->descriptor : -1);
    for (index = 0; index < c->code_count; index++)
    {
        instruction(c, out, index);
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
            code_address(out, (int)fn->entry);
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
}


/* EN: Write the linker's complete size-byte image to the borrowed staging stream.
 * RU: Записать полный образ линкера размером size в промежуточный поток. */
static int write_image(void *stream, const unsigned char *image, size_t size)
{
    return fwrite(image, 1, size, stream) == size;
}


/* EN: Lower c to FIR, then link into out. Return zero and set a diagnostic on failure.
 * The caller owns out and publication. path is the original source locator.
 * RU: Перевести c в FIR и слинковать в out. При ошибке вернуть ноль с диагностикой.
 * Вызывающий владеет out и публикацией, path указывает на исходный файл. */
int write_module(Compiler *c, FILE *out, const char *path)
{
    Output image = {fir_nc64_create(c->code_count), 1};
    char error[192];
    int ok = 0;
    if (image.module)
    {
        lower(c, &image, path);
    }
    if (!image.module || !image.ok)
    {
        compiler_error(c, (Site){0}, "could not retain NC64 FIR");
    }
    else if (!c->error[0])
    {
        ok = swl_link_nc64(image.module, write_image, out, error, sizeof(error));
        if (!ok)
        {
            compiler_error(c, (Site){0}, "NC64 link: %s", error);
        }
    }
    fir_nc64_destroy(image.module);
    return ok;
}
