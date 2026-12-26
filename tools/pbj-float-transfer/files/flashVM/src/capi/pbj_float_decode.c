/* Copyright (c) 2026 bhgv
 * EN: Validate finite float operations and decode wire lanes/immediates into IR.
 * RU: Проверить конечные float-команды и декодировать каналы/константы в IR.
 */

#include <float.h>
#include <math.h>
#include "pbj_float_private.h"

#define PBJF_WIRE_OP_BYTES 8           /* EN: Normal record length; RU: длина обычной записи. */
#define PBJF_SRC_COUNT_MASK 3U         /* EN: Source lane count minus one; RU: число каналов минус один. */
#define PBJF_MATRIX_MASK 12U           /* EN: Matrix mode bits; RU: биты режима матрицы. */
#define PBJF_SWIZZLE_MASK 3U           /* EN: One swizzle lane; RU: один канал swizzle. */
#define PBJF_BINARY32_SIGN 0x80000000UL /* EN: Sign bit; RU: знак. */
#define PBJF_BINARY32_EXPONENT 255UL   /* EN: Exponent field mask; RU: маска экспоненты. */
#define PBJF_BINARY32_FRACTION 0x7fffffUL /* EN: Fraction bits; RU: биты дроби. */
#define PBJF_BINARY32_HIDDEN 0x800000UL /* EN: Normal hidden bit; RU: скрытый бит нормального числа. */
#define PBJF_BINARY32_SHIFT 23         /* EN: Exponent offset; RU: смещение экспоненты. */
#define PBJF_BINARY32_SUB_EXP (-149)   /* EN: Subnormal fraction scale; RU: масштаб субнормальной дроби. */
#define PBJF_BINARY32_NORMAL_BIAS 150  /* EN: Bias plus fraction bits; RU: смещение плюс биты дроби. */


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
static unsigned int pbjf_register(const unsigned char *bytes)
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
    unsigned long fraction;
    unsigned int exponent;
    double number;

    word = ((unsigned long)bytes[0] << 24) | ((unsigned long)bytes[1] << 16) |
           ((unsigned long)bytes[2] << 8) | (unsigned long)bytes[3];
    exponent = (unsigned int)((word >> PBJF_BINARY32_SHIFT) & PBJF_BINARY32_EXPONENT);
    fraction = word & PBJF_BINARY32_FRACTION;
    if (exponent == PBJF_BINARY32_EXPONENT) {
        return 0;
    }
    if (exponent == 0) {
        number = ldexp((double)fraction, PBJF_BINARY32_SUB_EXP);
    } else {
        number = ldexp((double)(fraction | PBJF_BINARY32_HIDDEN), (int)exponent - PBJF_BINARY32_NORMAL_BIAS);
    }
    if (word & PBJF_BINARY32_SIGN) {
        number = -number;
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
           opcode == PBJF_OP_MIN || opcode == PBJF_OP_MAX;
}


/* EN: Recognize the exact admitted unary opcode subset.
 * RU: Распознать точное подмножество допустимых унарных кодов.
 */
static int pbjf_unary(unsigned int opcode)
{
    return opcode == PBJF_OP_MOV || opcode == PBJF_OP_RCP ||
           opcode == PBJF_OP_ABS || opcode == PBJF_OP_FLOOR ||
           opcode == PBJF_OP_CEIL;
}


/* EN: Decode record bytes. Validate source mask/swizzle, initialized channels
 * and register bounds; preserve snapshot ordering for aliased operands.
 * RU: Декодировать байты record. Проверить маску/swizzle источника,
 * инициализацию каналов и предел регистров; сохранить порядок при aliasing.
 */
FVM_Result pbjf_decode(const FVM_PbjRecord *record, unsigned char *initialized,
                       PbjfOp *op)
{
    const unsigned char *bytes;
    unsigned int dst_mask;
    unsigned int src_mask;
    unsigned int src_count;
    unsigned int dst;
    unsigned int src;
    unsigned int i;

    if (record->size != PBJF_WIRE_OP_BYTES || (!pbjf_unary(record->opcode) &&
        !pbjf_binary(record->opcode) && record->opcode != FVM_PBJ_OP_LOAD)) {
        return FVM_UNSUPPORTED;
    }

    bytes = record->bytes;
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
        src = pbjf_register(bytes + 4);
        src_count = (bytes[3] & PBJF_SRC_COUNT_MASK) + 1;
        if ((bytes[3] & PBJF_MATRIX_MASK) != 0 || (src & PBJF_INTEGER_BANK) != 0 ||
            src >= FVM_PBJ_FLOAT_REGISTERS || src_count != op->count ||
            bytes[7] != 0) {
            return FVM_UNSUPPORTED;
        }
        op->src = (unsigned short)src;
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
