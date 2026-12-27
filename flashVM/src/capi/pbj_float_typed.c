/* Copyright (c) 2026 bhgv
 * EN: Validate and execute typed PBJ register operations using C90 arithmetic.
 * RU: Проверка и исполнение типизированных регистров PBJ средствами C90.
 */
#include <math.h>
#include "pbj_float_private.h"


/* EN: Scalar comparison stores a boolean result in i0.r, not the compared
 * left operand. Restrict to explicit scalar forms; vector comparisons differ.
 * RU: Скалярное сравнение пишет булев результат в i0.r, не в левый операнд.
 * Допустить только явные скалярные формы; векторные сравнения отличаются.
 */
static int pbjf_comparison(unsigned int opcode)
{
    return opcode >= PBJF_OP_EQUAL && opcode <= PBJF_OP_LESS_EQUAL;
}


/* EN: One scalar result from two to four canonical int-bank bool cells.
 * RU: Один скалярный результат из двух–четырёх канонических bool int-банка. */
static int boolean_reduction(unsigned int opcode)
{
    return opcode == PBJF_OP_BOOL_ANY || opcode == FVM_PBJ_OP_BOOL_ALL;
}


/* EN: Typed-only opcodes must reject accidental float-bank use.
 * RU: Типизированные коды должны отвергать случайное использование float-банка. */
int pbjf_typed_opcode(unsigned int opcode)
{
    return pbjf_comparison(opcode) || opcode == PBJF_OP_FLOAT_INT ||
        opcode == PBJF_OP_INT_FLOAT || opcode == PBJF_OP_FLOAT_BOOL ||
        opcode == PBJF_OP_BOOL_FLOAT || opcode == PBJF_OP_INT_BOOL ||
        opcode == PBJF_OP_LOGICAL_NOT || opcode == PBJF_OP_LOGICAL_AND ||
        opcode == PBJF_OP_LOGICAL_OR || opcode == PBJF_OP_LOGICAL_XOR ||
        opcode == PBJF_OP_BOOL_INT || boolean_reduction(opcode);
}


/* EN: Integer binary operators consume the previous destination as left value.
 * RU: Целые бинарные операторы читают прежнее назначение как левое значение. */
static int integer_binary(unsigned int opcode)
{
    return opcode == FVM_PBJ_OP_ADD || opcode == PBJF_OP_SUB ||
        opcode == PBJF_OP_MUL || opcode == PBJF_OP_DIV || opcode == PBJF_OP_MOD ||
        opcode == PBJF_OP_MIN || opcode == PBJF_OP_MAX ||
        opcode == PBJF_OP_LOGICAL_AND || opcode == PBJF_OP_LOGICAL_OR ||
        opcode == PBJF_OP_LOGICAL_XOR;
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
FVM_Result pbjf_decode_typed(const FVM_PbjRecord *record,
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
    /* EN: Integer MOV has the same unused tail as ordinary float MOV.
     * RU: У целой MOV тот же неиспользуемый хвост, что у обычной float MOV. */
    src_word = pbjf_register(bytes + 4);
    src_int = (src_word & PBJF_INTEGER_BANK) != 0;
    src = src_word & ~PBJF_INTEGER_BANK;
    count = (bytes[3] & PBJF_SRC_COUNT_MASK) + 1;
    if (src >= FVM_PBJ_FLOAT_REGISTERS ||
        (!boolean_reduction(record->opcode) && count != op->count) ||
        (bytes[3] & PBJF_MATRIX_MASK) != 0 ||
        (record->opcode != PBJF_OP_MOV && bytes[7] != 0)) {
        return FVM_UNSUPPORTED;
    }
    if (boolean_reduction(record->opcode)) {
        if (!dst_int || !src_int || op->count != 1 || count < 2) {
            return FVM_UNSUPPORTED;
        }
    } else if (pbjf_comparison(record->opcode)) {
        if (count != 1 || dst_int != src_int) {
            return FVM_UNSUPPORTED;
        }
    } else if (record->opcode == PBJF_OP_MOV || record->opcode == PBJF_OP_INT_BOOL ||
        record->opcode == PBJF_OP_LOGICAL_NOT || record->opcode == PBJF_OP_BOOL_INT ||
        integer_binary(record->opcode)) {
        if (!dst_int || !src_int) {
            return FVM_UNSUPPORTED;
        }
    } else if (record->opcode == PBJF_OP_FLOAT_INT || record->opcode == PBJF_OP_FLOAT_BOOL) {
        if (!dst_int || src_int) {
            return FVM_UNSUPPORTED;
        }
    } else if (record->opcode == PBJF_OP_INT_FLOAT || record->opcode == PBJF_OP_BOOL_FLOAT) {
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
    if ((pbjf_comparison(record->opcode) || integer_binary(record->opcode)) &&
        (dst_init[dst] & mask) != mask) {
        return FVM_INVALID_ARGUMENT;
    }
    if (pbjf_comparison(record->opcode)) {
        int_initialized[0] |= PBJF_MASK_R;
    } else {
        dst_init[dst] |= (unsigned char)mask;
    }
    return FVM_OK;
}


/* EN: Return the unsigned magnitude without negating the signed32 minimum.
 * RU: Вернуть unsigned-модуль без отрицания минимума signed32. */
static unsigned long magnitude(long n)
{
    return n < 0 ? (unsigned long)(-(n + 1L)) + 1UL : (unsigned long)n;
}


/* EN: Only canonical bool cells have confirmed language semantics for XOR/B2I/ANY/ALL.
 * RU: Только для канонических bool подтверждена семантика языка XOR/B2I/ANY/ALL. */
static int canonical_boolean(long value)
{
    return value == 0 || value == 1;
}


/* EN: Evaluate checked signed32 arithmetic. C90 negative division/remainder
 * are made deterministic with unsigned magnitudes. Range errors are explicit.
 * RU: Вычислить проверенную арифметику signed32. Отрицательные деление и остаток
 * C90 детерминированы через unsigned-модули. Диапазон проверяется явно. */
static FVM_Result integer_calculate(unsigned int opcode, long left, long right, long *value)
{
    double result;
    unsigned long quotient;
    int negative;

    switch (opcode) {
    case FVM_PBJ_OP_ADD:
        result = (double)left + (double)right;
        break;
    case PBJF_OP_SUB:
        result = (double)left - (double)right;
        break;
    case PBJF_OP_MUL:
        result = (double)left * (double)right;
        break;
    case PBJF_OP_DIV:
    case PBJF_OP_MOD:
        if (right == 0) {
            return FVM_ERROR;
        }
        if (opcode == PBJF_OP_DIV) {
            quotient = magnitude(left) / magnitude(right);
            negative = (left < 0) != (right < 0);
        } else {
            quotient = magnitude(left) % magnitude(right);
            negative = left < 0;
        }
        result = negative ? -(double)quotient : (double)quotient;
        break;
    case PBJF_OP_MIN:
        *value = left < right ? left : right;
        return FVM_OK;
    case PBJF_OP_MAX:
        *value = left > right ? left : right;
        return FVM_OK;
    case PBJF_OP_LOGICAL_AND:
        *value = left != 0 && right != 0;
        return FVM_OK;
    case PBJF_OP_LOGICAL_OR:
        *value = left != 0 || right != 0;
        return FVM_OK;
    case PBJF_OP_LOGICAL_XOR:
        if (!canonical_boolean(left) || !canonical_boolean(right)) {
            return FVM_ERROR;
        }
        *value = left != right;
        return FVM_OK;
    default:
        return FVM_UNSUPPORTED;
    }
    if (!(result >= PBJF_SIGNED32_MIN && result <= PBJF_SIGNED32_MAX)) {
        return FVM_ERROR;
    }
    *value = (long)result;
    return FVM_OK;
}


/* EN: Reduce every selected lane, even after its truth value is decided.
 * Check all canonical cells before writing the possibly aliased destination.
 * RU: Свернуть все выбранные каналы, даже когда результат уже известен.
 * Проверить все канонические ячейки перед записью совмещённого назначения. */
static FVM_Result reduce_boolean(const PbjfOp *op, long integers[][PBJF_LANES])
{
    unsigned int i;
    long cell;
    long value = op->opcode == FVM_PBJ_OP_BOOL_ALL;

    for (i = 0; i < op->src_count; ++i) {
        cell = integers[op->src][op->src_lane[i]];
        if (!canonical_boolean(cell)) {
            return FVM_ERROR;
        }
        if (op->opcode == FVM_PBJ_OP_BOOL_ALL) {
            value = value && cell;
        } else {
            value = value || cell;
        }
    }
    integers[op->dst][op->dst_lane[0]] = value;
    return FVM_OK;
}


/* EN: Execute a typed register operation. Comparisons consume scalar inputs
 * and write i0.r. Conversions use nearest integer with half away from zero
 * and explicit signed32 range; no implementation-defined casts.
 * RU: Исполнить типизированную команду. Сравнения читают скаляры и пишут i0.r.
 * Преобразования округляют к ближайшему целому с половинами от нуля,
 * с явным диапазоном signed32; без зависимых от реализации преобразований.
 */
FVM_Result pbjf_execute_typed(const PbjfOp *op, float registers[][PBJF_LANES],
    long integers[][PBJF_LANES])
{
    long values[PBJF_LANES];
    double left;
    double right;
    double rounded;
    unsigned int i;
    FVM_Result status;

    if (boolean_reduction(op->opcode)) {
        return reduce_boolean(op, integers);
    }
    if (op->opcode >= PBJF_OP_EQUAL && op->opcode <= PBJF_OP_LESS_EQUAL) {
        if (op->bank_mode & PBJF_DST_INT) {
            left = (double)integers[op->dst][op->dst_lane[0]];
            right = (double)integers[op->src][op->src_lane[0]];
        } else {
            left = registers[op->dst][op->dst_lane[0]];
            right = registers[op->src][op->src_lane[0]];
        }
        switch (op->opcode) {
        case PBJF_OP_EQUAL:
            integers[0][0] = left == right;
            break;
        case PBJF_OP_NOT_EQUAL:
            integers[0][0] = left != right;
            break;
        case PBJF_OP_LESS:
            integers[0][0] = left < right;
            break;
        default:
            integers[0][0] = left <= right;
            break;
        }
        return FVM_OK;
    }
    for (i = 0; i < op->count; ++i) {
        switch (op->opcode) {
        case FVM_PBJ_OP_LOAD:
            values[i] = op->integer_immediate;
            break;
        case PBJF_OP_MOV:
        case PBJF_OP_INT_BOOL:
        case PBJF_OP_INT_FLOAT:
            values[i] = integers[op->src][op->src_lane[i]];
            break;
        case PBJF_OP_BOOL_INT:
            /* EN: Do not guess historical conversion of raw noncanonical cells.
             * RU: Не угадывать историческое преобразование сырых неканонических ячеек. */
            values[i] = integers[op->src][op->src_lane[i]];
            if (!canonical_boolean(values[i])) {
                return FVM_ERROR;
            }
            break;
        case PBJF_OP_BOOL_FLOAT:
            /* EN: Reference historical bool-to-float produces zero, unlike i2f.
             * RU: Историческое bool-to-float в эталоне выдаёт ноль, в отличие от i2f. */
            values[i] = 0;
            break;
        case PBJF_OP_LOGICAL_NOT:
            /* EN: Historical bitwise NOT, portable even with 32-bit long.
             * RU: Историческое побитовое НЕ, переносимо при 32-битном long. */
            values[i] = -1L - integers[op->src][op->src_lane[i]];
            break;
        case FVM_PBJ_OP_ADD:
        case PBJF_OP_SUB:
        case PBJF_OP_MUL:
        case PBJF_OP_DIV:
        case PBJF_OP_MOD:
        case PBJF_OP_MIN:
        case PBJF_OP_MAX:
        case PBJF_OP_LOGICAL_AND:
        case PBJF_OP_LOGICAL_OR:
        case PBJF_OP_LOGICAL_XOR:
            status = integer_calculate(op->opcode, integers[op->dst][op->dst_lane[i]],
                integers[op->src][op->src_lane[i]], &values[i]);
            if (status != FVM_OK) {
                return status;
            }
            break;
        case PBJF_OP_FLOAT_BOOL:
            values[i] = registers[op->src][op->src_lane[i]] != 0.0f;
            break;
        case PBJF_OP_FLOAT_INT:
            right = registers[op->src][op->src_lane[i]];
            rounded = right < 0.0 ? ceil(right - 0.5) : floor(right + 0.5);
            if (!(rounded >= PBJF_SIGNED32_MIN && rounded <= PBJF_SIGNED32_MAX)) {
                return FVM_ERROR;
            }
            values[i] = (long)rounded;
            break;
        default:
            return FVM_UNSUPPORTED;
        }
    }
    for (i = 0; i < op->count; ++i) {
        if (op->bank_mode & PBJF_DST_INT) {
            integers[op->dst][op->dst_lane[i]] = values[i];
        } else {
            registers[op->dst][op->dst_lane[i]] = (float)values[i];
        }
    }
    return FVM_OK;
}
