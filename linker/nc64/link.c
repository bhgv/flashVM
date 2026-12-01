/* Copyright (c) 2026 bhgv
 * EN: Resolve code labels and encode a native-cell Dis module for the caller.
 * RU: Разрешение меток и кодирование модуля Dis с нативными ячейками. */
#include "nc64_link.h"
#include "fir_nc64.h"
#include <stdlib.h>
#include <string.h>


enum { MAX_OPERAND = 536870911 }; /* Positive limit of the Dis signed30 form. */


/* EN: Owned destination for all resolved records before calling the writer.
 * RU: Буфер разрешённых записей до вызова функции записи. */
typedef struct
{
    unsigned char *bytes; /* Owned image staging area. */
    size_t size;          /* Written prefix. */
    size_t capacity;      /* Allocation size. */
} Image;


/* EN: Borrowed map from each symbolic label to the instruction's final PC.
 * RU: Заимствованная таблица итоговых PC для символьных меток. */
typedef struct
{
    const int32_t *pc;      /* Final PCs indexed by symbolic code label. */
    unsigned label_count;   /* Reserved index for the end of code. */
    unsigned code_count;    /* Exclusive upper bound on executable PCs. */
} Labels;


/* EN: Return a bounded diagnostic without invoking the output writer.
 * RU: Вернуть ограниченную диагностику без вызова записи результата. */
static int fail(char *error, size_t capacity, const char *message)
{
    if (error && capacity)
    {
        size_t used = strlen(message);
        if (used >= capacity)
        {
            used = capacity - 1;
        }
        memcpy(error, message, used);
        error[used] = 0;
    }
    return 0;
}


/* EN: Copy an already checked span into the staging buffer.
 * RU: Скопировать проверенный диапазон в промежуточный буфер. */
static int append(Image *image, const void *data, size_t size)
{
    size_t needed;
    if (!size)
    {
        return 1;
    }
    if (size > SIZE_MAX - image->size)
    {
        return 0;
    }
    needed = image->size + size;
    if (needed > image->capacity)
    {
        size_t capacity = image->capacity ? image->capacity : 4096;
        unsigned char *bytes;
        while (capacity < needed && capacity <= SIZE_MAX / 2)
        {
            capacity *= 2;
        }
        if (capacity < needed)
        {
            capacity = needed;
        }
        bytes = realloc(image->bytes, capacity);
        if (!bytes)
        {
            return 0;
        }
        image->bytes = bytes;
        image->capacity = capacity;
    }
    memcpy(image->bytes + image->size, data, size);
    image->size = needed;
    return 1;
}


/* EN: Encode the shortest signed30 Dis field, preserving all sign bits.
 * RU: Записать кратчайшее поле signed30 Dis с сохранением знака. */
static int operand(Image *image, int64_t value)
{
    unsigned char bytes[4];
    uint32_t bits;
    if (value < -INT64_C(536870912) || value > MAX_OPERAND)
    {
        return 0;
    }
    bits = (uint32_t)value;
    if (value >= -64 && value <= 63)
    {
        bytes[0] = (unsigned char)(bits & 127);
        return append(image, bytes, 1);
    }
    if (value >= -8192 && value <= 8191)
    {
        bytes[0] = (unsigned char)(0x80 | ((bits >> 8) & 63));
        bytes[1] = (unsigned char)bits;
        return append(image, bytes, 2);
    }
    bytes[0] = (unsigned char)(0xc0 | ((bits >> 24) & 63));
    bytes[1] = (unsigned char)(bits >> 16);
    bytes[2] = (unsigned char)(bits >> 8);
    bytes[3] = (unsigned char)bits;
    return append(image, bytes, 4);
}


/* EN: Encode a signature or relocated code PC as a big-endian Dis word.
 * RU: Закодировать сигнатуру или перемещённый PC в порядке байтов Dis. */
static int word(Image *image, uint32_t bits)
{
    const unsigned char bytes[4] = {(unsigned char)(bits >> 24), (unsigned char)(bits >> 16),
        (unsigned char)(bits >> 8), (unsigned char)bits};
    return append(image, bytes, sizeof(bytes));
}


/* EN: Translate a symbolic code address. End is allowed for an exception's exclusive bound.
 * RU: Разрешить символьный адрес кода. Конечная метка допустима как граница исключения. */
static int target(const Labels *labels, int64_t *value, int allow_end)
{
    if (*value < 0 || *value > labels->label_count)
    {
        return 0;
    }
    *value = labels->pc[*value];
    return *value >= 0 && (allow_end || *value < labels->code_count);
}


/* EN: Validate all code symbols and number the emitted instructions in physical order.
 * RU: Проверить метки кода и пронумеровать инструкции в порядке их записи. */
static int layout(FirNc64View view, int32_t *pc)
{
    size_t i;
    unsigned next = 0;
    for (i = 0; i < view.label_count; i++)
    {
        pc[i] = -1;
    }
    for (i = 0; i < view.count; i++)
    {
        const FirNc64Record *record = &view.records[i];
        unsigned label = FIR_NC64_NO_LABEL;
        if (record->kind == FIR_NC64_LABEL)
        {
            label = (unsigned)record->value.number;
        }
        else if (record->kind == FIR_NC64_INSTRUCTION)
        {
            label = record->value.code.label;
        }
        if (label != FIR_NC64_NO_LABEL)
        {
            if (label >= view.label_count || pc[label] >= 0)
            {
                return 0;
            }
            pc[label] = (int32_t)next;
        }
        if (record->kind == FIR_NC64_INSTRUCTION)
        {
            next++;
        }
    }
    pc[view.label_count] = (int32_t)next;
    return next == view.code_count;
}


/* EN: Resolve and encode one operand, with the narrower native middle/indirect ranges.
 * RU: Разрешить и записать операнд, учитывая диапазоны среднего и косвенного адреса. */
static int address(Image *image, const Labels *labels, FirNc64Operand value, int middle)
{
    int64_t first = value.first;
    if (value.mode == FIR_NC64_NONE)
    {
        return !value.target;
    }
    if (value.target && (value.mode != FIR_NC64_IMM || !target(labels, &first, 0)))
    {
        return 0;
    }
    if (middle)
    {
        if (value.mode == FIR_NC64_IMM ? (first < -32768 || first > 32767) : (first < 0 || first > 65535))
        {
            return 0;
        }
    }
    if (value.mode == FIR_NC64_MP_IND || value.mode == FIR_NC64_FP_IND)
    {
        if (first < 0 || first > 65535 || value.member < 0 || value.member > 65535)
        {
            return 0;
        }
        return operand(image, first) && operand(image, value.member);
    }
    return operand(image, first);
}


/* EN: Encode one resolved NC64 instruction using the selected addressing modes.
 * RU: Закодировать одну разрешённую инструкцию NC64 с выбранной адресацией. */
static int instruction(Image *image, const Labels *labels, const FirNc64Instruction *code)
{
    static const unsigned middle_modes[] = {192, 128, 64, 0};
    unsigned char header[2];
    if (code->opcode > 255 || (unsigned)code->source.mode > FIR_NC64_FP_IND ||
        (unsigned)code->middle.mode > FIR_NC64_NONE || (unsigned)code->destination.mode > FIR_NC64_FP_IND)
    {
        return 0;
    }
    header[0] = (unsigned char)code->opcode;
    header[1] = (unsigned char)((code->source.mode << 3) | code->destination.mode |
        middle_modes[code->middle.mode]);
    return append(image, header, sizeof(header)) &&
        address(image, labels, code->middle, 1) &&
        address(image, labels, code->source, 0) &&
        address(image, labels, code->destination, 0);
}


/* EN: Emit a typed FIR record after the linker has assigned every final PC.
 * RU: Записать типизированную запись FIR после назначения всех итоговых PC. */
static int emit(Image *image, const Labels *labels, FirNc64View view, const FirNc64Record *record)
{
    int64_t value;
    switch (record->kind)
    {
        case FIR_NC64_BYTES:
        {
            size_t offset = record->value.bytes.offset;
            size_t size = record->value.bytes.size;
            return offset <= view.byte_count && size <= view.byte_count - offset &&
                append(image, view.bytes + offset, size);
        }
        case FIR_NC64_INSTRUCTION:
            return instruction(image, labels, &record->value.code);
        case FIR_NC64_SIGNED:
            return operand(image, record->value.number);
        case FIR_NC64_WORD:
            return record->value.number >= INT32_MIN && record->value.number <= UINT32_MAX &&
                word(image, (uint32_t)record->value.number);
        case FIR_NC64_LABEL:
            return 1;
        case FIR_NC64_CODE_COUNT:
            return operand(image, view.code_count);
        case FIR_NC64_TARGET:
        case FIR_NC64_TARGET_WORD:
            value = record->value.number;
            return target(labels, &value, record->kind == FIR_NC64_TARGET) &&
                (record->kind == FIR_NC64_TARGET ? operand(image, value) : word(image, (uint32_t)value));
    }
    return 0;
}


/* EN/RU: See nc64_link.h. / См. nc64_link.h. */
int swl_link_nc64(const struct FirNc64Module *module, SwlWriter writer, void *context,
    char *error, size_t capacity)
{
    FirNc64View view;
    Image image = {0};
    int32_t *pc;
    Labels labels;
    size_t i;
    int ok;
    if (!module || !writer)
    {
        return fail(error, capacity, "missing NC64 linker input or writer");
    }
    view = fir_nc64_view(module);
    if (view.code_count > MAX_OPERAND || view.label_count > MAX_OPERAND ||
        (size_t)view.label_count + 1 > SIZE_MAX / sizeof(*pc))
    {
        return fail(error, capacity, "NC64 code section exceeds the operand range");
    }
    pc = malloc(((size_t)view.label_count + 1) * sizeof(*pc));
    if (!pc)
    {
        return fail(error, capacity, "NC64 code label allocation failed");
    }
    ok = layout(view, pc);
    labels = (Labels){pc, view.label_count, view.code_count};
    for (i = 0; ok && i < view.count; i++)
    {
        ok = emit(&image, &labels, view, &view.records[i]);
    }
    free(pc);
    if (!ok)
    {
        free(image.bytes);
        return fail(error, capacity, "invalid NC64 FIR layout, relocation or operand");
    }
    ok = writer(context, image.bytes, image.size);
    free(image.bytes);
    return ok ? 1 : fail(error, capacity, "NC64 image write failed");
}
