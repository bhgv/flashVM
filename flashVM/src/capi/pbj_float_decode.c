/* Copyright (c) 2026 bhgv
 * EN: Validate finite float operations and decode wire lanes/immediates into IR.
 * RU: Проверить конечные float-команды и декодировать каналы/константы в IR.
 */

#include <float.h>
#include "flashvm/pbj_info.h"
#include "pbj_float_private.h"

#define PBJF_WIRE_OP_BYTES 8           /* EN: Normal record length; RU: длина обычной записи. */
#define PBJF_SRC_COUNT_MASK 3U         /* EN: Source lane count minus one; RU: число каналов минус один. */
#define PBJF_MATRIX_MASK 12U           /* EN: Matrix mode bits; RU: биты режима матрицы. */
#define PBJF_SWIZZLE_MASK 3U           /* EN: One swizzle lane; RU: один канал swizzle. */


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


/* EN: Scalar comparison stores a boolean result in i0.r, not the compared
 * left operand. Restrict to explicit scalar forms; vector comparisons differ.
 * RU: Скалярное сравнение пишет булев результат в i0.r, не в левый операнд.
 * Допустить только явные скалярные формы; векторные сравнения отличаются.
 */
static int pbjf_comparison(unsigned int opcode)
{
    return opcode >= PBJF_OP_EQUAL && opcode <= PBJF_OP_LESS_EQUAL;
}


/* EN: Decode a signed 32-bit little-endian wire immediate without relying on
 * out-of-range unsigned-to-signed casts or host long width.
 * RU: Декодировать знаковую 32-битную LE-константу без непереносимого
 * преобразования из unsigned или зависимости от ширины long хоста.
 */
static long pbjf_integer(const unsigned char *bytes)
{
    unsigned long word;

    word = (unsigned long)bytes[0] | ((unsigned long)bytes[1] << 8) |
        ((unsigned long)bytes[2] << 16) | ((unsigned long)bytes[3] << 24);
    return word <= 0x7fffffffUL ? (long)word : -1L - (long)(0xffffffffUL - word);
}


/* EN: Decode explicit int-bank LOAD/MOV, signed conversions and scalar
 * comparisons. Float and int definite-assignment masks are independent.
 * RU: Декодировать LOAD/MOV int-банка, знаковые преобразования и скалярные
 * сравнения. Маски определённой инициализации float и int независимы.
 */
static FVM_Result pbjf_decode_typed(const FVM_PbjRecord *record,
    unsigned char *initialized, unsigned char *int_initialized, PbjfOp *op)
{
    const unsigned char *bytes;
    unsigned char *dst_init;
    const unsigned char *src_init;
    unsigned int dst_word;
    unsigned int src_word;
    unsigned int dst;
    unsigned int src;
    unsigned int mask;
    unsigned int src_mask;
    unsigned int count;
    unsigned int i;
    int dst_int;
    int src_int;

    bytes = record->bytes;
    dst_word = pbjf_register(bytes + 1);
    dst_int = (dst_word & PBJF_INTEGER_BANK) != 0;
    dst = dst_word & ~PBJF_INTEGER_BANK;
    mask = bytes[3] >> 4;
    if (dst >= FVM_PBJ_FLOAT_REGISTERS || !mask) {
        return FVM_UNSUPPORTED;
    }
    dst_init = dst_int ? int_initialized : initialized;
    op->opcode = (unsigned char)record->opcode;
    op->dst = (unsigned short)dst;
    op->count = (unsigned char)pbjf_lanes(mask, op->dst_lane);
    op->bank_mode = PBJF_TYPED_OP | (dst_int ? PBJF_DST_INT : 0);
    if (record->opcode == FVM_PBJ_OP_LOAD) {
        if (!dst_int || (bytes[3] & PBJF_MASK_ALL) != 0) {
            return FVM_UNSUPPORTED;
        }
        op->integer_immediate = pbjf_integer(bytes + 4);
        dst_init[dst] |= (unsigned char)mask;
        return FVM_OK;
    }
    src_word = pbjf_register(bytes + 4);
    src_int = (src_word & PBJF_INTEGER_BANK) != 0;
    src = src_word & ~PBJF_INTEGER_BANK;
    count = (bytes[3] & PBJF_SRC_COUNT_MASK) + 1;
    if (src >= FVM_PBJ_FLOAT_REGISTERS || count != op->count ||
        (bytes[3] & PBJF_MATRIX_MASK) != 0 || bytes[7] != 0) {
        return FVM_UNSUPPORTED;
    }
    if (pbjf_comparison(record->opcode)) {
        if (count != 1 || dst_int != src_int) {
            return FVM_UNSUPPORTED;
        }
    } else if (record->opcode == PBJF_OP_MOV) {
        if (!dst_int || !src_int) {
            return FVM_UNSUPPORTED;
        }
    } else if (record->opcode == PBJF_OP_FLOAT_INT || record->opcode == PBJF_OP_FLOAT_BOOL) {
        if (!dst_int || src_int) {
            return FVM_UNSUPPORTED;
        }
    } else if (record->opcode == PBJF_OP_INT_FLOAT) {
        if (dst_int || !src_int) {
            return FVM_UNSUPPORTED;
        }
    } else {
        return FVM_UNSUPPORTED;
    }
    src_init = src_int ? int_initialized : initialized;
    op->src = (unsigned short)src;
    op->src_count = (unsigned char)count;
    op->bank_mode |= (unsigned char)(src_int ? PBJF_SRC_INT : 0);
    src_mask = 0;
    for (i = 0; i < count; ++i) {
        op->src_lane[i] = (unsigned char)((bytes[6] >> (6 - 2 * i)) & PBJF_SWIZZLE_MASK);
        src_mask |= PBJF_MASK_R >> op->src_lane[i];
    }
    if ((src_init[src] & src_mask) != src_mask) {
        return FVM_INVALID_ARGUMENT;
    }
    if (pbjf_comparison(record->opcode)) {
        if ((dst_init[dst] & mask) != mask) {
            return FVM_INVALID_ARGUMENT;
        }
        int_initialized[0] |= PBJF_MASK_R;
    } else {
        dst_init[dst] |= (unsigned char)mask;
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
        pbjf_comparison(record->opcode) || record->opcode == PBJF_OP_FLOAT_INT ||
        record->opcode == PBJF_OP_INT_FLOAT || record->opcode == PBJF_OP_FLOAT_BOOL) {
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
        src = pbjf_register(bytes + 4);
        src_count = (bytes[3] & PBJF_SRC_COUNT_MASK) + 1;
        if ((bytes[3] & PBJF_MATRIX_MASK) != 0 || (src & PBJF_INTEGER_BANK) != 0 ||
            src >= FVM_PBJ_FLOAT_REGISTERS ||
            (record->opcode != PBJF_OP_LENGTH && src_count != op->count) ||
            (record->opcode == PBJF_OP_CROSS && src_count != 3) || bytes[7] != 0) {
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


/* EN: Match a texture sample's two source lanes and exact declared output
 * arity. Sample wire tail is the texture index; source swizzle is byte 6.
 * RU: Сопоставить две координатные ячейки выборки и точную выходную арность.
 * Последний байт — индекс текстуры, swizzle источника в байте 6.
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
    if (op->count != textures[texture]) {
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
