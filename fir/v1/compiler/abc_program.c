/* Copyright (c) 2026 bhgv
 * EN: Assemble an ABC 46.16 script after successful FIR lowering.
 * RU: Собрать скрипт ABC 46.16 после успешного понижения FIR.
 */
#include "abc_internal.h"
#include "fir_abc_names.h"
#include "fir_abc_project.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_bytes(FirAbcBuffer *buffer, const void *data, size_t size)
{
    if (buffer->failed || !size)
    {
        return;
    }
    if (size > FIR_ABC_LIMIT - buffer->size)
    {
        buffer->failed = 1;
        return;
    }
    const size_t required = buffer->size + size;
    if (required > buffer->capacity)
    {
        size_t reserve = buffer->capacity ? buffer->capacity : 256;
        while (reserve < required)
        {
            reserve *= 2;
        }
        unsigned char *allocation = realloc(buffer->data, reserve);
        if (!allocation)
        {
            buffer->failed = 1;
            return;
        }
        buffer->data = allocation;
        buffer->capacity = reserve;
    }
    memcpy(buffer->data + buffer->size, data, size);
    buffer->size = required;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_byte(FirAbcBuffer *buffer, unsigned value)
{
    const unsigned char byte = (unsigned char)value;
    fir_abc_bytes(buffer, &byte, 1);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_uint(FirAbcBuffer *buffer, uint32_t value)
{
    while (value >= 128)
    {
        fir_abc_byte(buffer, (unsigned)(value & 127) | 128);
        value >>= 7;
    }
    fir_abc_byte(buffer, (unsigned)value);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_operand(FirAbcBuffer *buffer, unsigned opcode, unsigned value)
{
    fir_abc_byte(buffer, opcode);
    fir_abc_uint(buffer, value);
}


/* EN: Append one counted UTF-8 spelling while borrowing its bytes.
 * RU: Дописать строку UTF-8 с длиной, заимствуя её байты. */
static unsigned string_bytes(FirAbcProgram *program, const char *value, size_t length)
{
    fir_abc_uint(&program->strings, (uint32_t)length);
    fir_abc_bytes(&program->strings, value, length);
    return ++program->string_count;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_string(FirAbcProgram *program, const char *value)
{
    return string_bytes(program, value, strlen(value));
}


/* EN: Save a package namespace and return its index after the implicit entry.
 * RU: Записать пространство пакета и вернуть индекс после неявной записи. */
static unsigned package(FirAbcProgram *program, unsigned text)
{
    fir_abc_byte(&program->spaces, 0x16);
    fir_abc_uint(&program->spaces, text);
    return ++program->space_count;
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
unsigned fir_abc_qname(FirAbcProgram *program, const char *qualified)
{
    const char *separator = strrchr(qualified, '.');
    unsigned space = program->space_count ? 1 : package(program, 0);
    if (separator)
    {
        space = package(program, string_bytes(program, qualified, (size_t)(separator - qualified)));
    }
    const unsigned name = fir_abc_string(program, separator ? separator + 1 : qualified);
    fir_abc_byte(&program->names, 0x07);
    fir_abc_uint(&program->names, space);
    fir_abc_uint(&program->names, name);
    return ++program->name_count;
}


/* EN: Append a complete pool with the implicit default entry at index zero.
 * RU: Дописать пул с неявным значением по индексу ноль. */
static void pool(FirAbcBuffer *file, const FirAbcBuffer *entries, unsigned count)
{
    fir_abc_uint(file, count + 1);
    fir_abc_bytes(file, entries->data, entries->size);
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_body(FirAbcBuffer *file, unsigned method, unsigned stack, unsigned locals,
    unsigned outer, unsigned scope, const unsigned char *code, size_t size)
{
    fir_abc_uint(file, method);
    fir_abc_uint(file, stack);
    fir_abc_uint(file, locals);
    fir_abc_uint(file, outer);
    fir_abc_uint(file, scope);
    fir_abc_uint(file, (uint32_t)size);
    fir_abc_bytes(file, code, size);
    fir_abc_byte(file, 0);
    fir_abc_byte(file, 0);
}


/* EN: Append signatures, the optional method trait and the owned script bodies.
 * RU: Дописать сигнатуры, необязательный член метода и тела скрипта. */
static void script(FirAbcBuffer *file, const FirAbcProgram *program, const FirModule *module)
{
    const int function = program->exported != 0;
    const unsigned char initializer[] = {0, 0, 0, 0}; /* Script signature. / Сигнатура скрипта. */
    fir_abc_byte(file, function ? 2 : 1);
    fir_abc_bytes(file, initializer, sizeof(initializer));
    if (function)
    {
        fir_abc_uint(file, program->parameters);
        fir_abc_uint(file, program->number);
        for (unsigned i = 0; i < program->parameters; ++i)
        {
            fir_abc_uint(file, program->number);
        }
        fir_abc_uint(file, program->label);
        fir_abc_byte(file, 0); /* Standard method flags. / Обычный метод. */
    }
    const unsigned char header[] = {0, 0, 1, 0}; /* No metadata/classes, one script. */
    fir_abc_bytes(file, header, sizeof(header));
    fir_abc_byte(file, function ? 1 : 0);
    if (function)
    {
        fir_abc_uint(file, program->exported);
        const unsigned char method_trait[] = {1, 0, 1}; /* Method trait, auto dispatch id, method 1. */
        fir_abc_bytes(file, method_trait, sizeof(method_trait));
    }
    fir_abc_byte(file, function ? 2 : 1);
    if (function)
    {
        const unsigned char ready[] = {0x47}; /* The trait supplies the method. / Метод задан членом. */
        fir_abc_body(file, 0, 0, 1, 0, 0, ready, sizeof(ready));
    }
    fir_abc_body(file, function ? 1 : 0, program->stack, (unsigned)module->value_count + 1 + program->parameters,
        function ? 1 : 0, 1, program->code.data, program->code.size);
}


/* EN: Verify, lower and write one complete block. The optional source unit
 * supplies the method signature, not the method body. All staging is private.
 * RU: Проверить, понизить и записать целый блок. Единица исходника задаёт
 * сигнатуру, тело берётся из module. Буферы остаются приватными. */
int fir_abc_module(FILE *output, FirModule *module, const FirAbcSourceUnit *unit,
    const char *source, char *error, size_t capacity)
{
    if (!output || !module || module->avm1_frame || module->avm1_asinc || module->avm1_worker_count ||
        (unit && (module->source_semantics != FIR_ABC_PROJECT || unit->parameters > FIR_AS_ARGUMENTS ||
            !memchr(unit->exported, 0, sizeof(unit->exported)) ||
            (unsigned)unit->base > FIR_ABC_MOVIECLIP ||
            (unit->base && (unit->parameters || !unit->exported[0])) ||
            (unit->exported[0] ? !fir_abc_name(unit->exported) : unit->parameters != 0))))
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "invalid scalar ABC script, function or document class");
        }
        return 0;
    }
    if (!fir_verify(module, error, capacity))
    {
        return 0;
    }
    FirAbcProgram *program = calloc(1, sizeof(*program));
    if (!program)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "out of memory for ABC program");
        }
        return 0;
    }
    FirAbcBuffer file = {0};
    fir_abc_qname(program, "trace");
    program->stack = 2;
    if (unit && unit->exported[0])
    {
        program->exported = fir_abc_qname(program, unit->exported);
        program->base = unit->base;
        if (program->base)
        {
            program->final_class = unit->final_class;
            fir_abc_class_names(program);
        }
        else
        {
            program->label = fir_abc_string(program, unit->exported);
            program->number = fir_abc_qname(program, "Number");
            program->parameters = unit->parameters;
        }
    }
    if (source && *source)
    {
        program->source_file = fir_abc_string(program, source);
    }
    int ok = fir_abc_lower(program, module, error, capacity);
    if (ok)
    {
        const unsigned char version[] = {16, 0, 46, 0};
        fir_abc_bytes(&file, version, sizeof(version));
        pool(&file, &program->ints, program->int_count);
        fir_abc_byte(&file, 1); /* No unsigned constants. / Без беззнаковых констант. */
        pool(&file, &program->doubles, program->double_count);
        pool(&file, &program->strings, program->string_count);
        pool(&file, &program->spaces, program->space_count);
        fir_abc_byte(&file, 1); /* No namespace sets. / Без наборов пространств. */
        pool(&file, &program->names, program->name_count);
        if (program->base)
        {
            fir_abc_class(&file, program, module);
        }
        else
        {
            script(&file, program, module);
        }
        ok = !file.failed && fwrite(file.data, 1, file.size, output) == file.size;
        if (!ok && error && capacity)
        {
            snprintf(error, capacity, "could not write ABC");
        }
    }
    free(file.data);
    free(program->code.data);
    free(program->names.data);
    free(program->spaces.data);
    free(program->strings.data);
    free(program->doubles.data);
    free(program->ints.data);
    free(program);
    return ok;
}


/* EN/RU: See fir_abc.h. / См. fir_abc.h. */
int fir_abc_debug(FILE *output, FirModule *module, const char *source, char *error, size_t capacity)
{
    return fir_abc_module(output, module, NULL, source, error, capacity);
}


/* EN/RU: See fir_abc.h. / См. fir_abc.h. */
int fir_abc(FILE *output, FirModule *module, char *error, size_t capacity)
{
    return fir_abc_debug(output, module, NULL, error, capacity);
}
