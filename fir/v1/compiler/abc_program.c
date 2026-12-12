/* Copyright (c) 2026 bhgv
 * EN: Assemble an ABC 46.16 script after successful FIR lowering.
 * RU: Собрать скрипт ABC 46.16 после успешного понижения FIR.
 */
#include "abc_internal.h"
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
unsigned fir_abc_string(FirAbcProgram *program, const char *value)
{
    const size_t length = strlen(value);
    fir_abc_uint(&program->strings, (uint32_t)length);
    fir_abc_bytes(&program->strings, value, length);
    return ++program->string_count;
}


/* EN: Append a complete pool with the implicit default entry at index zero.
 * RU: Дописать пул с неявным значением по индексу ноль. */
static void pool(FirAbcBuffer *file, const FirAbcBuffer *entries, unsigned count)
{
    fir_abc_uint(file, count + 1);
    fir_abc_bytes(file, entries->data, entries->size);
}


/* EN: Append the shared trace QName, the script initializer and its body.
 * RU: Дописать общий QName trace, инициализатор скрипта и его тело. */
static void script(FirAbcBuffer *file, const FirAbcProgram *program, const FirModule *module)
{
    const unsigned char tables[] = {
        2, 0x16, 0,               /* Public PackageNamespace. / Публичное пространство. */
        1,                        /* No namespace sets. / Без наборов пространств. */
        2, 0x07, 1, 1,            /* QName(public, trace). */
        1, 0, 0, 0, 0,            /* One method with no parameters. / Метод без параметров. */
        0, 0,                     /* No metadata or classes. / Без метаданных и классов. */
        1, 0, 0,                  /* One script with no traits. / Скрипт без членов. */
        1, 0, 2                   /* One body, max stack two. / Тело со стеком из двух значений. */
    };
    fir_abc_bytes(file, tables, sizeof(tables));
    fir_abc_uint(file, (uint32_t)module->value_count + 1);
    fir_abc_byte(file, 0); /* Empty initial scopes. / Исходная область пуста. */
    fir_abc_byte(file, 1); /* One global scope. / Одна глобальная область. */
    fir_abc_uint(file, (uint32_t)program->code.size);
    fir_abc_bytes(file, program->code.data, program->code.size);
    fir_abc_byte(file, 0); /* No handlers. / Без обработчиков. */
    fir_abc_byte(file, 0); /* No activation traits. / Без членов активации. */
}


/* EN: Support one scalar FIR script and publish its complete ABC once assembled.
 * RU: Поддержать один скалярный скрипт FIR и выдать ABC после полной сборки. */
int fir_abc_debug(FILE *output, FirModule *module, const char *source, char *error, size_t capacity)
{
    if (!output || !module || module->avm1_frame || module->avm1_asinc || module->avm1_worker_count)
    {
        if (error && capacity)
        {
            snprintf(error, capacity, "ABC needs an ordinary top-level FIR script");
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
    fir_abc_string(program, "trace");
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
        script(&file, program, module);
        ok = !file.failed && fwrite(file.data, 1, file.size, output) == file.size;
        if (!ok && error && capacity)
        {
            snprintf(error, capacity, "could not write ABC");
        }
    }
    free(file.data);
    free(program->code.data);
    free(program->strings.data);
    free(program->doubles.data);
    free(program->ints.data);
    free(program);
    return ok;
}


/* EN/RU: See fir_abc.h. / См. fir_abc.h. */
int fir_abc(FILE *output, FirModule *module, char *error, size_t capacity)
{
    return fir_abc_debug(output, module, NULL, error, capacity);
}
