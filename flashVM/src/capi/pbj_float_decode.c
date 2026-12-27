/* Copyright (c) 2026 bhgv
 * EN: Validate finite float operations and decode wire lanes/immediates into IR.
 * RU: Проверить конечные float-команды и декодировать каналы/константы в IR.
 */

#include <float.h>
#include "flashvm/pbj_info.h"
#include "pbj_float_private.h"

#define PBJF_WIRE_OP_BYTES 8           /* EN: Normal record length; RU: длина обычной записи. */



/* EN: Convert mask into increasing R/G/B/A lane indices stored in lanes.
 * RU: Преобразовать mask в возрастающие индексы каналов R/G/B/A в lanes.
 */
unsigned int pbjf_lanes(unsigned int mask, unsigned char *lanes)
{
    unsigned int lane;
    unsigned int count;

    count = 0;
    for (lane = 0; lane < PBJF_LANES; ++lane) {
        if (mask & (PBJF_MASK_R >> lane)) {
            lanes[count++] = (unsigned char)lane;
        }
    }
    return count;
}


/* EN: 2x2 occupies four lanes of one register. Larger matrices use one
 * register per column; the alpha lane of a 3x3 is not part of the matrix.
 * RU: 2x2 занимает четыре канала регистра. Большие матрицы используют по
 * регистру на столбец; alpha-канал 3x3 не входит в матрицу.
 */
int pbjf_matrix_range(unsigned int reg, unsigned int side)
{
    return side >= 2 && side <= 4 && reg < FVM_PBJ_FLOAT_REGISTERS &&
        (side == 2 || side <= FVM_PBJ_FLOAT_REGISTERS - reg);
}


PbjfCell pbjf_matrix_cell(unsigned int reg, unsigned int side, unsigned int index)
{
    PbjfCell cell;

    cell.reg = (unsigned short)(reg + (side == 2 ? 0 : index / side));
    cell.lane = (unsigned char)(side == 2 ? index : index % side);
    return cell;
}


/* EN: Check finite float via comparisons, rejecting NaN and infinities.
 * RU: Проверить конечность float сравнением, отвергнув NaN и бесконечности.
 */
int pbjf_finite(float value)
{
    return value >= -FLT_MAX && value <= FLT_MAX;
}


/* EN: Decode an LE16 wire register word at bytes (two accessible bytes).
 * RU: Декодировать слово регистра LE16 из bytes (два доступных байта).
 */
unsigned int pbjf_register(const unsigned char *bytes)
{
    return (unsigned int)bytes[0] | ((unsigned int)bytes[1] << 8);
}


/* EN: Decode finite binary32 big-endian scalar from bytes into value.
 * Reject infinity/NaN, do not alias or depend on host byte order.
 * RU: Декодировать конечный binary32 big-endian из bytes в value.
 * Отвергнуть бесконечность/NaN, без aliasing или зависимости от порядка байтов.
 */
static int pbjf_immediate(const unsigned char *bytes, float *value)
{
    unsigned long word;
    double number;

    word = ((unsigned long)bytes[0] << 24) | ((unsigned long)bytes[1] << 16) |
           ((unsigned long)bytes[2] << 8) | (unsigned long)bytes[3];
    if (fvm_pbj_binary32_number(word, &number) != FVM_OK) {
        return 0;
    }
    *value = (float)number;
    return pbjf_finite(*value);
}


/* EN: Determine if opcode is binary read-modify-write.
 * RU: Определить, читает ли код назначение перед записью.
 */
int pbjf_binary(unsigned int opcode)
{
    return opcode == FVM_PBJ_OP_ADD || opcode == PBJF_OP_SUB ||
           opcode == PBJF_OP_MUL || opcode == PBJF_OP_DIV ||
           opcode == PBJF_OP_MIN || opcode == PBJF_OP_MAX ||
           opcode == PBJF_OP_ATAN2 || opcode == PBJF_OP_POW ||
           opcode == PBJF_OP_MOD || opcode == PBJF_OP_STEP ||
           opcode == PBJF_OP_DISTANCE || opcode == PBJF_OP_DOT || opcode == PBJF_OP_CROSS;
}


/* EN: Recognize the exact admitted unary opcode subset.
 * RU: Распознать точное подмножество допустимых унарных кодов.
 */
static int pbjf_unary(unsigned int opcode)
{
    return opcode == PBJF_OP_MOV || opcode == PBJF_OP_RCP ||
           opcode == PBJF_OP_ABS || opcode == PBJF_OP_FLOOR ||
           opcode == PBJF_OP_CEIL || opcode == PBJF_OP_SIGN || opcode == PBJF_OP_FRACT ||
           (opcode >= PBJF_OP_SIN && opcode <= PBJF_OP_RSQRT) ||
           opcode == PBJF_OP_NORMALIZE || opcode == PBJF_OP_LENGTH;
}


/* EN: Admit exact matrix encodings, checking all read cells before marking
 * writes. A matrix source has neither a swizzle nor vector source arity.
 * RU: Допустить точные матричные кодировки, проверив все читаемые ячейки
 * перед отметкой записи. Матричный источник без swizzle и векторной арности.
 */
static FVM_Result pbjf_decode_matrix(const FVM_PbjRecord *record,
    unsigned char *initialized, PbjfOp *op, unsigned int side)
{
    const unsigned char *bytes;
    unsigned int dst;
    unsigned int src;
    unsigned int mask;
    unsigned int i;
    int matrix_dst;
    PbjfCell cell;

    bytes = record->bytes;
    dst = pbjf_register(bytes + 1);
    src = pbjf_register(bytes + 4);
    mask = bytes[3] >> 4;
    matrix_dst = record->opcode == PBJF_OP_MOV || record->opcode == PBJF_OP_MATMAT;
    if ((bytes[3] & PBJF_SRC_COUNT_MASK) != 0 || bytes[6] != 0 || bytes[7] != 0 ||
        !pbjf_matrix_range(src, side) || dst >= FVM_PBJ_FLOAT_REGISTERS) {
        return FVM_UNSUPPORTED;
    }
    if (matrix_dst) {
        if (mask != 0 || !pbjf_matrix_range(dst, side)) {
            return FVM_UNSUPPORTED;
        }
        op->count = (unsigned char)(side * side);
    } else {
        if (record->opcode != PBJF_OP_VECMAT && record->opcode != PBJF_OP_MATVEC) {
            return FVM_UNSUPPORTED;
        }
        op->count = (unsigned char)pbjf_lanes(mask, op->dst_lane);
        if (op->count != side) {
            return FVM_UNSUPPORTED;
        }
    }
    for (i = 0; i < side * side; ++i) {
        cell = pbjf_matrix_cell(src, side, i);
        if (!(initialized[cell.reg] & (PBJF_MASK_R >> cell.lane))) {
            return FVM_INVALID_ARGUMENT;
        }
        if (record->opcode == PBJF_OP_MATMAT) {
            cell = pbjf_matrix_cell(dst, side, i);
            if (!(initialized[cell.reg] & (PBJF_MASK_R >> cell.lane))) {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    if (!matrix_dst && (initialized[dst] & mask) != mask) {
        return FVM_INVALID_ARGUMENT;
    }
    op->opcode = (unsigned char)record->opcode;
    op->matrix_side = (unsigned char)side;
    op->dst = (unsigned short)dst;
    op->src = (unsigned short)src;
    if (matrix_dst) {
        for (i = 0; i < side * side; ++i) {
            cell = pbjf_matrix_cell(dst, side, i);
            initialized[cell.reg] |= (unsigned char)(PBJF_MASK_R >> cell.lane);
        }
    } else {
        initialized[dst] |= (unsigned char)mask;
    }
    return FVM_OK;
}


/* EN: Decode record bytes. Validate source mask/swizzle, initialized channels
 * and register bounds; preserve snapshot ordering for aliased operands.
 * RU: Декодировать байты record. Проверить маску/swizzle источника,
 * инициализацию каналов и предел регистров; сохранить порядок при aliasing.
 */
FVM_Result pbjf_decode(const FVM_PbjRecord *record, unsigned char *initialized,
                       unsigned char *int_initialized, PbjfOp *op)
{
    const unsigned char *bytes;
    unsigned int dst_mask;
    unsigned int src_mask;
    unsigned int src_count;
    unsigned int dst;
    unsigned int src;
    unsigned int i;

    if (record->size != PBJF_WIRE_OP_BYTES) {
        return FVM_UNSUPPORTED;
    }
    bytes = record->bytes;
    op->matrix_side = 0;
    op->bank_mode = 0;
    /* EN: LOAD float payload bytes are not a register word.
     * RU: Байты константы LOAD float не являются словом регистра. */
    if ((pbjf_register(bytes + 1) & PBJF_INTEGER_BANK) != 0 ||
        (record->opcode != FVM_PBJ_OP_LOAD &&
         (pbjf_register(bytes + 4) & PBJF_INTEGER_BANK) != 0) ||
        pbjf_typed_opcode(record->opcode)) {
        return pbjf_decode_typed(record, initialized, int_initialized, op);
    }
    /* EN: LOAD has a different immediate layout; never dispatch it as matrix.
     * RU: LOAD имеет отдельный формат константы; не считать его матрицей. */
    if (record->opcode != FVM_PBJ_OP_LOAD && (bytes[3] & PBJF_MATRIX_MASK) != 0) {
        return pbjf_decode_matrix(record, initialized, op,
            ((bytes[3] & PBJF_MATRIX_MASK) >> 2) + 1);
    }
    if (!pbjf_unary(record->opcode) && !pbjf_binary(record->opcode) &&
        record->opcode != FVM_PBJ_OP_LOAD) {
        return FVM_UNSUPPORTED;
    }
    dst = pbjf_register(bytes + 1);
    dst_mask = bytes[3] >> 4;
    if ((dst & PBJF_INTEGER_BANK) != 0 || dst >= FVM_PBJ_FLOAT_REGISTERS ||
        dst_mask == 0) {
        return FVM_UNSUPPORTED;
    }
    op->opcode = (unsigned char)record->opcode;
    op->dst = (unsigned short)dst;
    op->count = (unsigned char)pbjf_lanes(dst_mask, op->dst_lane);
    if (record->opcode == FVM_PBJ_OP_LOAD) {
        if ((bytes[3] & PBJF_MASK_ALL) != 0 ||
            !pbjf_immediate(bytes + 4, &op->immediate)) {
            return FVM_UNSUPPORTED;
        }
    } else {
        /* EN: Ordinary MOV tail is padding, not an operand.
         * RU: Последний байт обычной MOV — заполнение, не операнд. */
        src = pbjf_register(bytes + 4);
        src_count = (bytes[3] & PBJF_SRC_COUNT_MASK) + 1;
        if ((bytes[3] & PBJF_MATRIX_MASK) != 0 || (src & PBJF_INTEGER_BANK) != 0 ||
            src >= FVM_PBJ_FLOAT_REGISTERS ||
            (record->opcode != PBJF_OP_LENGTH && src_count != op->count) ||
            (record->opcode == PBJF_OP_CROSS && src_count != 3) ||
            (record->opcode != PBJF_OP_MOV && bytes[7] != 0)) {
            return FVM_UNSUPPORTED;
        }
        op->src = (unsigned short)src;
        op->src_count = (unsigned char)src_count;
        src_mask = 0;
        for (i = 0; i < src_count; ++i) {
            op->src_lane[i] = (unsigned char)((bytes[6] >> (6 - 2 * i)) & PBJF_SWIZZLE_MASK);
            src_mask |= PBJF_MASK_R >> op->src_lane[i];
        }
        if ((initialized[src] & src_mask) != src_mask) {
            return FVM_INVALID_ARGUMENT;
        }
        if (pbjf_binary(record->opcode) && (initialized[dst] & dst_mask) != dst_mask) {
            return FVM_INVALID_ARGUMENT;
        }
    }
    initialized[dst] |= (unsigned char)dst_mask;
    return FVM_OK;
}


/* EN: Match a texture sample's two coordinate lanes and destination arity.
 * An RGBA destination may also receive fewer declared channels.
 * RU: Сопоставить две координатные ячейки выборки и арность назначения.
 * Назначение RGBA также может принять меньшее число объявленных каналов.
 */
FVM_Result pbjf_decode_sample(const FVM_PbjRecord *record, unsigned char *initialized,
    const unsigned char *textures, PbjfOp *op)
{
    const unsigned char *bytes;
    unsigned int src;
    unsigned int dst;
    unsigned int dst_mask;
    unsigned int src_mask;
    unsigned int texture;

    if (record->size != PBJF_WIRE_OP_BYTES ||
        (record->opcode != FVM_PBJ_OP_SAMPLE_NEAREST &&
         record->opcode != FVM_PBJ_OP_SAMPLE_LINEAR)) {
        return FVM_UNSUPPORTED;
    }
    bytes = record->bytes;
    src = pbjf_register(bytes + 4);
    dst = pbjf_register(bytes + 1);
    dst_mask = bytes[3] >> 4;
    op->matrix_side = 0;
    op->bank_mode = 0;
    texture = bytes[7];
    if (src >= FVM_PBJ_FLOAT_REGISTERS || dst >= FVM_PBJ_FLOAT_REGISTERS ||
        dst_mask == 0 || textures[texture] == 0) {
        return FVM_UNSUPPORTED;
    }
    op->opcode = (unsigned char)record->opcode;
    op->dst = (unsigned short)dst;
    op->src = (unsigned short)src;
    op->texture = (unsigned char)texture;
    op->count = (unsigned char)pbjf_lanes(dst_mask, op->dst_lane);
    op->texture_channels = textures[texture];
    if (op->count != op->texture_channels && op->count != PBJF_LANES) {
        return FVM_UNSUPPORTED;
    }
    op->src_lane[0] = (unsigned char)((bytes[6] >> 6) & PBJF_SWIZZLE_MASK);
    op->src_lane[1] = (unsigned char)((bytes[6] >> 4) & PBJF_SWIZZLE_MASK);
    src_mask = (PBJF_MASK_R >> op->src_lane[0]) | (PBJF_MASK_R >> op->src_lane[1]);
    if ((initialized[src] & src_mask) != src_mask) {
        return FVM_INVALID_ARGUMENT;
    }
    initialized[dst] |= (unsigned char)dst_mask;
    return FVM_OK;
}
