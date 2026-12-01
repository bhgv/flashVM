/* Copyright (c) 2026 bhgv
 * EN: Shared NC64 layout, operands and handoff from the FIR 1.0 backends.
 * RU: Общие раскладки, операнды и передача кода из FIR 1.0 в линкер NC64. */
#ifndef FIR_DIS_IMAGE_H
#define FIR_DIS_IMAGE_H
#include "fir.h"
#include "fir_nc64.h"

enum { DIS_CELL = 8 }; /* NC64 frame/data cell width in bytes. */


/* EN: One object under construction. Allocation failures are retained until link.
 * RU: Объект в процессе построения. Ошибка выделения сохраняется до линковки. */
typedef struct
{
    FirNc64Module *module; /* Owned machine FIR storage. */
    unsigned next_label;  /* Next label for an internal lowering sequence. */
    int ok;               /* All records were successfully retained. */
} DisImage;


/* EN: Plain module-data cells that normalize native words to signed i32.
 * RU: Скалярные ячейки данных модуля для нормализации машинных слов в i32. */
typedef struct
{
    unsigned mask;      /* Byte offset of 0xffffffff. */
    unsigned sign;      /* Byte offset of 0x80000000. */
    int data_in_middle; /* Place the mask in the middle operand of AND and XOR. */
} DisIntLayout;


/* EN: Select plain, scalar or rooted instructions from the existing Dis opcode set.
 * RU: Коды обычных, скалярных и ссылочных инструкций существующего Dis. */
typedef enum
{
    LOAD = 8,  /* Load a signed module interface. */
    MCALL = 9, /* Invoke a module function. */
    MFRAME = 11, /* Prepare a checked native frame. */
    RET = 12,  /* Return from the current frame. */
    JMP = 13,  /* Unconditional code branch. */
    LEA = 39,  /* Address a caller return destination. */
    MOVP = 41, /* Retain/move a heap reference. */
    MOVW = 45, /* Copy one native word. */
    MOVF = 46, /* Copy binary64 payload bits. */
    ADDW = 58, /* Native addition. */
    ADDF = 59, /* Binary64 addition. */
    SUBW = 61, /* Native subtraction. */
    SUBF = 62, /* Binary64 subtraction. */
    MULW = 64, /* Native product. */
    MULF = 65, /* Binary64 product. */
    DIVW = 67, /* Native signed quotient. */
    DIVF = 68, /* Binary64 quotient. */
    MODW = 69, /* Native signed remainder. */
    ANDW = 72, /* Native word intersection. */
    ORW = 74,  /* Native word union. */
    XORW = 76, /* Native word exclusive-or. */
    INDC = 82, /* Index a Unicode scalar in a string. */
    ADDC = 83, /* Concatenate rooted strings. */
    LENC = 84, /* Count Unicode scalars. */
    BEQW = 93, /* Branch on native word equality. */
    BNEW = 94, /* Branch on native word inequality. */
    BLTW = 95, /* Branch on signed native word order. */
    BLEW = 96, /* Branch on signed native word less-or-equal. */
    BGTW = 97, /* Branch on signed native word greater-than. */
    BEQF = 99, /* Branch on IEEE equality. */
    BLTF = 101, /* Branch on ordered binary64 less-than. */
    BLEF = 102, /* Branch on ordered binary64 less-or-equal. */
    BEQC = 105, /* Branch on Unicode string equality. */
    BLTC = 107, /* Branch on Unicode string order. */
    SLICEC = 113, /* Replace a rooted destination with a half-open string slice. */
    MOVL = 118, /* Copy a signed 64-bit payload. */
    ADDL = 119, /* Modulo-2^64 addition. */
    SUBL = 120, /* Modulo-2^64 subtraction. */
    DIVL = 121, /* Signed big quotient. */
    MODL = 122, /* Signed big remainder. */
    MULL = 123, /* Modulo-2^64 multiplication. */
    ANDL = 124, /* Full-width bit intersection. */
    ORL = 125,  /* Full-width bit union. */
    XORL = 126, /* Full-width exclusive-or. */
    SHLL = 127, /* Checked full-width left shift. */
    SHRL = 128, /* Checked arithmetic right shift. */
    BLTL = 130, /* Branch on signed big order. */
    BEQL = 134  /* Branch on signed big equality. */
} DisOpcode;

extern const FirNc64Operand dis_absent; /* Missing operand in the instruction. */


/* EN: Return a direct FP-relative byte offset.
 * RU: Вернуть прямое смещение от FP в байтах. */
static inline FirNc64Operand dis_frame(unsigned offset)
{
    return (FirNc64Operand){FIR_NC64_FP, offset, 0, 0};
}


/* EN: Return an MP-relative byte offset.
 * RU: Вернуть смещение от MP в байтах. */
static inline FirNc64Operand dis_data(unsigned offset)
{
    return (FirNc64Operand){FIR_NC64_MP, offset, 0, 0};
}


/* EN: Return a literal operand; immediate code targets use dis_branch.
 * RU: Вернуть непосредственное значение. Цели переходов задаёт dis_branch. */
static inline FirNc64Operand dis_immediate(int value)
{
    return (FirNc64Operand){FIR_NC64_IMM, value, 0, 0};
}


/* EN: Address offset bytes from the frame pointer stored at base.
 * RU: Адресовать offset байтов от указателя на кадр в base. */
static inline FirNc64Operand dis_frame_member(unsigned base, unsigned offset)
{
    return (FirNc64Operand){FIR_NC64_FP_IND, base, offset, 0};
}


/* EN: Return the stable code label corresponding to one verified FIR block index.
 * RU: Вернуть постоянную метку кода для индекса проверенного блока FIR. */
static inline unsigned dis_block(int block)
{
    return (unsigned)block + 1;
}


/* EN: Start an image for a verified module. Frame and data sizes are bytes.
 * RU: Начать образ проверенного модуля. Размеры кадра и данных в байтах. */
DisImage dis_image(const FirModule *module, unsigned frame, unsigned data, unsigned flags);


/* EN: Finish through the linker, report failures and release the owned image.
 * RU: Передать образ линкеру, сообщить ошибку и освободить образ. */
int dis_link(DisImage *image, FILE *out, char *error, size_t capacity);


/* EN: Place a symbolic label before the next instruction, retaining any failure.
 * RU: Поставить символьную метку перед следующей инструкцией, сохранив ошибку. */
void dis_label(DisImage *image, unsigned label);


/* EN: Retain an instruction and its selected operands as machine FIR.
 * RU: Сохранить инструкцию и выбранные операнды в машинном FIR. */
void dis_code(DisImage *image, DisOpcode op, FirNc64Operand source, FirNc64Operand middle, FirNc64Operand destination);


/* EN: Retain a branch with a symbolic destination label.
 * RU: Сохранить инструкцию перехода с символьной меткой назначения. */
void dis_branch(DisImage *image, DisOpcode op, FirNc64Operand source, FirNc64Operand middle, unsigned label);


/* EN: Retain a nonnegative field for the linker's variable-width encoding.
 * RU: Сохранить неотрицательное поле для кодирования линкером. */
void dis_number(DisImage *image, unsigned value);


/* EN: Retain a fixed-width 32-bit signature or data field.
 * RU: Сохранить 32-битную сигнатуру или поле данных. */
void dis_word(DisImage *image, uint32_t value);


/* EN: Copy counted layout bytes into the image.
 * RU: Скопировать байты раскладки в образ. */
void dis_bytes(DisImage *image, const void *bytes, size_t size);


/* EN: Retain one data format byte.
 * RU: Сохранить один байт формата данных. */
void dis_octet(DisImage *image, unsigned value);


/* EN: Retain exact 64-bit data in Dis byte order.
 * RU: Сохранить точные 64 бита в порядке байтов Dis. */
void dis_bits64(DisImage *image, uint64_t bits);


/* EN: Append a descriptor and its meaningful GC map prefix. A null map has no roots.
 * RU: Добавить дескриптор и значащую часть карты GC. У null-карты корней нет. */
void dis_descriptor(DisImage *image, unsigned id, unsigned size, const unsigned char *map);


/* EN: Select the opcode for a verified numeric or string comparison or binary operation.
 * RU: Выбрать код проверенной двоичной операции или сравнения чисел либо строк. */
DisOpcode dis_numeric_opcode(FirOp op);


/* EN: Normalize the word at frame byte offset src into dst using layout's constant cells.
 * RU: Нормализовать слово из смещения кадра src в dst с константами из layout. */
void dis_normalize_int(DisImage *image, DisIntLayout layout, unsigned src, unsigned dst);


/* EN: Lower SHLL or SHRL with frame x/count/dst at byte offsets and layout's constants.
 * RU: Перевести SHLL или SHRL с x/count/dst в кадре и константами из layout. */
void dis_shift_int(DisImage *image, DisIntLayout layout, DisOpcode op, unsigned x, unsigned count, unsigned dst);


/* EN: Materialize the predicate of two frame values in dst as 0 or 1.
 * RU: Сохранить результат сравнения двух значений кадра в dst как 0 или 1. */
void dis_compare(DisImage *image, DisOpcode op, unsigned left, unsigned right, unsigned dst);


/* EN: Lower and link a verified scalar module to a borrowed stream.
 * RU: Перевести и слинковать проверенный скалярный модуль в заимствованный поток. */
int dis_scalar(FILE *output, const FirModule *module, char *error, size_t capacity);


/* EN: Lower and link a verified module with rooted tables or strings.
 * RU: Перевести и слинковать проверенный модуль с таблицами или строками. */
int dis_table(FILE *output, const FirModule *module, char *error, size_t capacity);
#endif
