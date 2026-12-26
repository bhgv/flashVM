/* Copyright (c) 2026 bhgv
 * EN: Private finite-float plan representation and wire semantic helpers.
 * RU: Внутреннее представление плана конечных float и помощники семантики формата.
 */

#ifndef FVM_PBJ_FLOAT_PRIVATE_H
#define FVM_PBJ_FLOAT_PRIVATE_H

#include "flashvm/pbj_sample_plan.h"

#define PBJF_OP_SUB 0x02       /* EN: Subtract; RU: вычитание. */
#define PBJF_OP_MUL 0x03       /* EN: Multiply; RU: умножение. */
#define PBJF_OP_RCP 0x04       /* EN: Reciprocal; RU: обратное. */
#define PBJF_OP_DIV 0x05       /* EN: Divide; RU: деление. */
#define PBJF_OP_MIN 0x09       /* EN: Minimum; RU: минимум. */
#define PBJF_OP_MAX 0x0a       /* EN: Maximum; RU: максимум. */
#define PBJF_OP_ABS 0x18       /* EN: Absolute value; RU: модуль. */
#define PBJF_OP_FLOOR 0x1a     /* EN: Round down; RU: округление вниз. */
#define PBJF_OP_CEIL 0x1b      /* EN: Round up; RU: округление вверх. */
#define PBJF_OP_MOV 0x1d       /* EN: Copy; RU: копирование. */
#define PBJF_LANES 4           /* EN: Channels per register; RU: каналов на регистр. */
#define PBJF_MASK_R 8          /* EN: First channel bit; RU: бит первого канала. */
#define PBJF_MASK_ALL 15       /* EN: All channel bits; RU: все биты каналов. */
#define PBJF_INTEGER_BANK 0x8000U /* EN: Integer register tag; RU: признак целого регистра. */
#define PBJF_QUAL_INPUT 1      /* EN: Input declaration; RU: объявление входа. */
#define PBJF_TEXTURES 256     /* EN: Wire texture-index space; RU: пространство индекса текстуры. */
#define PBJF_QUAL_OUTPUT 2     /* EN: Output declaration; RU: объявление выхода. */


/* EN: Channel address in validated float bank.
 * RU: Адрес канала в проверенном float-банке.
 */
typedef struct PbjfCell {
    unsigned short reg;        /* EN: Register index; RU: индекс регистра. */
    unsigned char lane;        /* EN: Zero-based lane; RU: канал с нуля. */
} PbjfCell;


/* EN: Decoded straight-line operation; packed lane lists preserve source swizzle
 * and destination mask ordering. All referenced registers are bounded.
 * RU: Декодированная прямолинейная команда; списки каналов сохраняют swizzle
 * и порядок маски назначения. Все регистры ограничены.
 */
typedef struct PbjfOp {
    unsigned char opcode;       /* EN: Admitted opcode; RU: допустимый код. */
    unsigned char count;        /* EN: Written lane count; RU: число записанных каналов. */
    unsigned short dst;         /* EN: Destination register; RU: регистр назначения. */
    unsigned short src;         /* EN: Source register; RU: регистр источника. */
    unsigned char dst_lane[PBJF_LANES]; /* EN: Ordered write lanes; RU: каналы записи по порядку. */
    unsigned char src_lane[PBJF_LANES]; /* EN: Source swizzle; RU: перестановка источника. */
    unsigned char texture;      /* EN: Wire texture index; RU: индекс текстуры. */
    float immediate;            /* EN: LOAD value; RU: значение LOAD. */
} PbjfOp;


/* EN: Immutable executable plan with explicit bounded input/output addresses.
 * RU: Неизменяемый исполняемый план с явными ограниченными адресами входа/выхода.
 */
struct FVM_PbjFloatPlan {
    FVM_PbjFloatInfo info;          /* EN: Counts in cells/ops; RU: числа ячеек/команд. */
    PbjfCell inputs[FVM_PBJ_FLOAT_INPUTS]; /* EN: Flattened input map; RU: карта входов. */
    PbjfCell outputs[PBJF_LANES];   /* EN: Output map; RU: карта выхода. */
    unsigned char textures[PBJF_TEXTURES]; /* EN: Channel count per index or zero; RU: каналы по индексу или ноль. */
    size_t texture_count;         /* EN: Declared textures; RU: объявленные текстуры. */
    PbjfOp *ops;                   /* EN: Owned decoded instructions; RU: собственные команды. */
};


/* EN: Return register-channel count and write ordered lanes for four-bit mask.
 * RU: Вернуть число каналов и записать их порядок для четырёхбитной маски.
 */
unsigned int pbjf_lanes(unsigned int mask, unsigned char *lanes);


/* EN: Nonzero for finite representable float value (including signed zero).
 * RU: Ненулевое значение для конечного float (включая знаковый ноль).
 */
int pbjf_finite(float value);


/* EN: Nonzero when an opcode reads destination as first operand.
 * RU: Ненулевое значение, если код читает назначение как первый операнд.
 */
int pbjf_binary(unsigned int opcode);


/* EN: Decode record into op against initialized channel masks, updating
 * initialized only on success. Reject unknown semantics before execution.
 * RU: Декодировать record в op с масками initialized; обновить initialized
 * только при успехе. Неизвестная семантика отвергается до исполнения.
 */
FVM_Result pbjf_decode(const FVM_PbjRecord *record, unsigned char *initialized,
                       PbjfOp *op);

/* EN: Decode a supported two-coordinate sample against the texture table.
 * RU: Декодировать допущенную выборку двух координат по таблице текстур. */
FVM_Result pbjf_decode_sample(const FVM_PbjRecord *record, unsigned char *initialized,
    const unsigned char *textures, PbjfOp *op);

#endif
