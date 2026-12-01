/* Copyright (c) 2026 bhgv
 * EN: Machine-level FIR for NC64 modules after instruction selection.
 * RU: Машинное представление FIR для модулей NC64 после выбора инструкций. */
#ifndef FIR_NC64_H
#define FIR_NC64_H
#include <stddef.h>
#include <stdint.h>
#include <limits.h>

#define FIR_NC64_NO_LABEL UINT_MAX /* Unlabelled instruction. Labels may also be placed between records. */


/* EN: Legal addressing forms for Dis instruction operands.
 * RU: Допустимые режимы адресации операндов Dis. */
typedef enum
{
    FIR_NC64_MP = 0,     /* Address relative to module data. */
    FIR_NC64_FP = 1,     /* Address relative to the activation frame. */
    FIR_NC64_IMM = 2,    /* Literal, descriptor/import index or symbolic code target. */
    FIR_NC64_NONE = 3,   /* Absent operand. */
    FIR_NC64_MP_IND = 4, /* Pointer in module data plus a member offset. */
    FIR_NC64_FP_IND = 5  /* Pointer in a frame plus a member offset. */
} FirNc64Mode;


/* EN: Machine operand with optional relocation or indirect offset.
 * RU: Машинный операнд с возможной релокацией или косвенным смещением. */
typedef struct
{
    FirNc64Mode mode; /* Dis addressing form. */
    int64_t first;    /* Immediate value, frame/module offset or code label ID. */
    int64_t member;   /* Second offset for indirect addresses. */
    int target;      /* Resolve first as a code label at link time. */
} FirNc64Operand;


/* EN: Selected machine instruction and its address-independent label.
 * RU: Выбранная машинная инструкция и её независимая от адреса метка. */
typedef struct
{
    unsigned opcode;           /* Selected native instruction. */
    unsigned label;            /* Symbolic identifier or FIR_NC64_NO_LABEL. */
    FirNc64Operand source;      /* Source operand. */
    FirNc64Operand middle;      /* Optional third operand. */
    FirNc64Operand destination; /* Destination or code label. */
} FirNc64Instruction;


/* EN: Records retained in Dis section order before encoding.
 * RU: Записи в порядке секций Dis до кодирования. */
typedef enum
{
    FIR_NC64_BYTES,        /* Counted bytes of data, names or GC maps. */
    FIR_NC64_SIGNED,       /* Integral signed30 operand or metadata field. */
    FIR_NC64_WORD,         /* Fixed big-endian 32-bit field, e.g. an import signature. */
    FIR_NC64_TARGET,       /* Code label in a signed30 field. */
    FIR_NC64_TARGET_WORD,  /* Code label in a fixed-width module-data field. */
    FIR_NC64_LABEL,        /* Define a label at the current instruction position. */
    FIR_NC64_CODE_COUNT,   /* Write the final instruction count as a signed30 field. */
    FIR_NC64_INSTRUCTION  /* Symbolic native instruction before address encoding. */
} FirNc64Kind;


/* EN: One item in the ordered stream of instructions, data and relocations.
 * RU: Элемент упорядоченного потока инструкций, данных и релокаций. */
typedef struct
{
    FirNc64Kind kind; /* Choice of instruction, layout or relocation record. */
    union
    {
        int64_t number;           /* Scalar payload or label ID. */
        FirNc64Instruction code; /* Typed instruction with symbolic addresses. */
        struct
        {
            size_t offset; /* Start in the module's owned data storage. */
            size_t size;   /* Number of initialized bytes. */
        } bytes;
    } value;
} FirNc64Record;


typedef struct FirNc64Module FirNc64Module; /* Opaque owner of one FIR module. */


/* EN: Immutable slice of a module for a synchronous link.
 * RU: Неизменяемое представление модуля для синхронной линковки. */
typedef struct
{
    const FirNc64Record *records; /* Ordered records borrowed until the next mutation. */
    const unsigned char *bytes;   /* Borrowed initialized data used by byte records. */
    size_t count;                /* Number of ordered records. */
    size_t byte_count;           /* Number of initialized data bytes. */
    unsigned code_count;         /* Number of machine instructions. */
    unsigned label_count;        /* Label IDs below this limit. This ID represents code end. */
} FirNc64View;


/* EN: Create an owned module with a label namespace below label_count or return NULL.
 * The linker assigns the special label label_count to the exclusive end of code.
 * RU: Создать модуль с пространством меток до label_count либо вернуть NULL.
 * Линкер назначает особой метке label_count исключающую границу кода. */
FirNc64Module *fir_nc64_create(unsigned label_count);


/* EN: Release the unit and all retained records. NULL is allowed.
 * RU: Освободить единицу и её записи. Допустим NULL. */
void fir_nc64_destroy(FirNc64Module *module);


/* EN: Append a numeric, relocation, label or code count record. For a code count
 * record pass zero as value. Return 0 on allocation or argument failure.
 * RU: Добавить число, релокацию, метку или поле числа инструкций. Для числа
 * инструкций передать нулевой value. При ошибке выделения или аргумента вернуть 0. */
int fir_nc64_number(FirNc64Module *module, FirNc64Kind kind, int64_t value);


/* EN: Append one instruction; copy all operand and label fields into the unit.
 * RU: Добавить инструкцию, скопировав её операнды и идентификатор метки. */
int fir_nc64_code(FirNc64Module *module, const FirNc64Instruction *code);


/* EN: Copy size bytes from data. Return zero on allocation or argument failure.
 * RU: Скопировать size байтов из data. Вернуть ноль при ошибке ввода или памяти. */
int fir_nc64_bytes(FirNc64Module *module, const void *data, size_t size);


/* EN: Borrow an immutable view for linking. The caller owns the module and its lifetime.
 * RU: Заимствовать неизменяемое представление для линковки. Единицей владеет вызывающий. */
FirNc64View fir_nc64_view(const FirNc64Module *module);
#endif
