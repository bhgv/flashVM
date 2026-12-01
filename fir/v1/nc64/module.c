/* Copyright (c) 2026 bhgv
 * EN: Own typed machine instructions, data and relocations until linking.
 * RU: Хранение машинных инструкций, данных и релокаций до линковки. */
#include "fir_nc64.h"
#include <stdlib.h>
#include <string.h>


/* EN: Own storage and code cardinality for one module under construction.
 * RU: Память и число инструкций одного строящегося модуля. */
struct FirNc64Module
{
    FirNc64Record *records; /* Owned records in module section order. */
    size_t count;          /* Number of initialized records. */
    size_t capacity;       /* Number of allocated records. */
    unsigned char *bytes;  /* Owned storage for initialized data and names. */
    size_t used;           /* Number of initialized bytes. */
    size_t byte_capacity;  /* Number of allocated bytes. */
    unsigned code_count;   /* Number of retained machine instructions. */
    unsigned label_count;  /* Symbolic label limit and the distinguished end label. */
};


/* EN: Grow a contiguous array without truncating large sizes or discarding its old allocation.
 * RU: Расширить массив без усечения размера и потери прежнего выделения. */
static void *reserve(void *data, size_t *capacity, size_t count, size_t stride)
{
    size_t size = *capacity ? *capacity : 128;
    void *grown;
    if (count <= *capacity)
    {
        return data;
    }
    if (count > SIZE_MAX / stride)
    {
        return NULL;
    }
    while (size < count && size <= SIZE_MAX / stride / 2)
    {
        size *= 2;
    }
    if (size < count)
    {
        size = count;
    }
    grown = realloc(data, size * stride);
    if (grown)
    {
        *capacity = size;
    }
    return grown;
}


/* EN: Reserve one record whose fields the caller fills before publishing more records.
 * RU: Выделить запись, которую вызывающий заполнит до добавления следующих записей. */
static FirNc64Record *append(FirNc64Module *module, FirNc64Kind kind)
{
    FirNc64Record *records;
    if (module->count == SIZE_MAX)
    {
        return NULL;
    }
    records = reserve(module->records, &module->capacity, module->count + 1, sizeof(*records));
    if (!records)
    {
        return NULL;
    }
    module->records = records;
    records[module->count].kind = kind;
    return &records[module->count++];
}


/* EN/RU: See fir_nc64.h. / См. fir_nc64.h. */
FirNc64Module *fir_nc64_create(unsigned label_count)
{
    FirNc64Module *unit = calloc(1, sizeof(*unit));
    if (unit)
    {
        unit->label_count = label_count;
    }
    return unit;
}


/* EN/RU: See fir_nc64.h. / См. fir_nc64.h. */
void fir_nc64_destroy(FirNc64Module *unit)
{
    if (unit)
    {
        free(unit->records);
        free(unit->bytes);
        free(unit);
    }
}


/* EN/RU: See fir_nc64.h. / См. fir_nc64.h. */
int fir_nc64_number(FirNc64Module *unit, FirNc64Kind kind, int64_t value)
{
    FirNc64Record *record;
    if (kind < FIR_NC64_SIGNED || kind > FIR_NC64_CODE_COUNT ||
        (kind == FIR_NC64_CODE_COUNT && value) ||
        (kind == FIR_NC64_LABEL && (value < 0 || value >= unit->label_count)))
    {
        return 0;
    }
    record = append(unit, kind);
    if (record)
    {
        record->value.number = value;
    }
    return record != NULL;
}


/* EN/RU: See fir_nc64.h. / См. fir_nc64.h. */
int fir_nc64_code(FirNc64Module *unit, const FirNc64Instruction *code)
{
    FirNc64Record *record;
    if (!code || unit->code_count == UINT_MAX ||
        (code->label != FIR_NC64_NO_LABEL && code->label >= unit->label_count))
    {
        return 0;
    }
    record = append(unit, FIR_NC64_INSTRUCTION);
    if (record)
    {
        record->value.code = *code;
        unit->code_count++;
    }
    return record != NULL;
}


/* EN/RU: See fir_nc64.h. / См. fir_nc64.h. */
int fir_nc64_bytes(FirNc64Module *unit, const void *source, size_t size)
{
    unsigned char *bytes;
    FirNc64Record *record;
    if (!size)
    {
        return 1;
    }
    if (!source || size > SIZE_MAX - unit->used)
    {
        return 0;
    }
    bytes = reserve(unit->bytes, &unit->byte_capacity, unit->used + size, 1);
    if (!bytes)
    {
        return 0;
    }
    unit->bytes = bytes;
    record = unit->count ? &unit->records[unit->count - 1] : NULL;
    if (!record || record->kind != FIR_NC64_BYTES)
    {
        record = append(unit, FIR_NC64_BYTES);
        if (!record)
        {
            return 0;
        }
        record->value.bytes.offset = unit->used;
        record->value.bytes.size = 0;
    }
    memcpy(bytes + unit->used, source, size);
    unit->used += size;
    record->value.bytes.size += size;
    return 1;
}


/* EN/RU: See fir_nc64.h. / См. fir_nc64.h. */
FirNc64View fir_nc64_view(const FirNc64Module *unit)
{
    return (FirNc64View){unit->records, unit->bytes, unit->count, unit->used, unit->code_count, unit->label_count};
}
