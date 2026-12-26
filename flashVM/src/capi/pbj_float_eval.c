/* Copyright (c) 2026 bhgv
 * EN: Execute verified straight-line finite float PBJ IR with private scratch.
 * RU: Исполнять проверенный прямолинейный float IR PBJ с частным буфером.
 */

#include <float.h>
#include <math.h>
#include "pbj_float_private.h"


/* EN: Compute one finite result for opcode with source right and optional
 * initialized destination left. Convert to binary32 at the operation boundary.
 * RU: Вычислить конечный результат opcode из источника right и при необходимости
 * прежнего назначения left. Преобразовать в binary32 на границе операции.
 */
static FVM_Result pbjf_arithmetic(unsigned int opcode, float left, float right,
                                  float *value)
{
    double number;

    switch (opcode) {
    case FVM_PBJ_OP_ADD:
        number = (double)left + right;
        break;
    case PBJF_OP_SUB:
        number = (double)left - right;
        break;
    case PBJF_OP_MUL:
        number = (double)left * right;
        break;
    case PBJF_OP_DIV:
        if (right == 0.0f) {
            return FVM_ERROR;
        }
        number = (double)left / right;
        break;
    case PBJF_OP_RCP:
        if (right == 0.0f) {
            return FVM_ERROR;
        }
        number = 1.0 / right;
        break;
    case PBJF_OP_ATAN2:
        if (left == 0.0f && right == 0.0f) {
            return FVM_ERROR;
        }
        number = atan2((double)left, (double)right);
        break;
    case PBJF_OP_POW:
        /* EN: Negative bases and zero with nonpositive exponents are
         * outside the finite portable profile. RU: Отрицательные основания
         * и ноль с неположительным показателем вне конечного профиля. */
        if (left < 0.0f || (left == 0.0f && right <= 0.0f)) {
            return FVM_ERROR;
        }
        number = pow((double)left, (double)right);
        break;
    case PBJF_OP_MOD:
        if (right == 0.0f) {
            return FVM_ERROR;
        }
        number = fmod((double)left, (double)right);
        break;
    case PBJF_OP_MIN:
        number = left < right ? left : right;
        break;
    case PBJF_OP_MAX:
        number = left > right ? left : right;
        break;
    case PBJF_OP_STEP:
        /* EN: Source is edge, previous destination is x.
         * RU: Источник — порог, прежнее назначение — x. */
        number = left < right ? 0.0 : 1.0;
        break;
    case PBJF_OP_SIN:
        number = sin((double)right);
        break;
    case PBJF_OP_COS:
        number = cos((double)right);
        break;
    case PBJF_OP_TAN:
        number = tan((double)right);
        break;
    case PBJF_OP_ASIN:
    case PBJF_OP_ACOS:
        if (right < -1.0f || right > 1.0f) {
            return FVM_ERROR;
        }
        number = opcode == PBJF_OP_ASIN ? asin((double)right) : acos((double)right);
        break;
    case PBJF_OP_ATAN:
        number = atan((double)right);
        break;
    case PBJF_OP_EXP:
        number = exp((double)right);
        break;
    case PBJF_OP_EXP2:
        number = pow(2.0, (double)right);
        break;
    case PBJF_OP_LOG:
    case PBJF_OP_LOG2:
        if (right <= 0.0f) {
            return FVM_ERROR;
        }
        number = log((double)right);
        if (opcode == PBJF_OP_LOG2) {
            number /= log(2.0);
        }
        break;
    case PBJF_OP_SQRT:
        if (right < 0.0f) {
            return FVM_ERROR;
        }
        number = sqrt((double)right);
        break;
    case PBJF_OP_RSQRT:
        if (right <= 0.0f) {
            return FVM_ERROR;
        }
        number = 1.0 / sqrt((double)right);
        break;
    case PBJF_OP_ABS:
        number = fabs((double)right);
        break;
    case PBJF_OP_SIGN:
        number = right > 0.0f ? 1.0 : right < 0.0f ? -1.0 : 0.0;
        break;
    case PBJF_OP_FLOOR:
        number = floor((double)right);
        break;
    case PBJF_OP_CEIL:
        number = ceil((double)right);
        break;
    case PBJF_OP_FRACT:
        number = (double)right - floor((double)right);
        break;
    case PBJF_OP_MOV:
        number = right;
        break;
    default:
        return FVM_UNSUPPORTED;
    }
    if (!(number >= -FLT_MAX && number <= FLT_MAX)) {
        return FVM_ERROR;
    }
    *value = (float)number;
    return FVM_OK;
}


/* EN: Compute vector reductions and products on detached lanes. Reduction
 * results are replicated over the selected destination, as in the wire
 * operation. Double intermediates avoid premature binary32 overflow.
 * RU: Вычислить векторные редукции и произведения по отдельным каналам.
 * Результат редукции размножается по выбранным каналам назначения, как
 * в команде формата. Double предотвращает преждевременное переполнение float.
 */
static FVM_Result pbjf_vector(const PbjfOp *op, float registers[][PBJF_LANES],
    float *values)
{
    double left[PBJF_LANES];
    double right[PBJF_LANES];
    double result[PBJF_LANES];
    double total;
    double delta;
    unsigned int i;

    total = 0.0;
    for (i = 0; i < op->src_count; ++i) {
        right[i] = registers[op->src][op->src_lane[i]];
        left[i] = pbjf_binary(op->opcode) ? registers[op->dst][op->dst_lane[i]] : 0.0;
    }
    if (op->opcode == PBJF_OP_CROSS) {
        result[0] = left[1] * right[2] - left[2] * right[1];
        result[1] = left[2] * right[0] - left[0] * right[2];
        result[2] = left[0] * right[1] - left[1] * right[0];
    } else {
        for (i = 0; i < op->src_count; ++i) {
            if (op->opcode == PBJF_OP_DOT) {
                total += left[i] * right[i];
            } else {
                delta = op->opcode == PBJF_OP_DISTANCE ? left[i] - right[i] : right[i];
                total += delta * delta;
            }
        }
        if (!(total >= -DBL_MAX && total <= DBL_MAX)) {
            return FVM_ERROR;
        }
        if (op->opcode != PBJF_OP_DOT) {
            total = sqrt(total);
        }
        if (op->opcode == PBJF_OP_NORMALIZE && total == 0.0) {
            return FVM_ERROR;
        }
        for (i = 0; i < op->count; ++i) {
            result[i] = op->opcode == PBJF_OP_NORMALIZE ? right[i] / total : total;
        }
    }
    for (i = 0; i < op->count; ++i) {
        if (!(result[i] >= -FLT_MAX && result[i] <= FLT_MAX)) {
            return FVM_ERROR;
        }
        values[i] = (float)result[i];
    }
    return FVM_OK;
}


/* EN: Stage complete source and old destination matrices/vectors before
 * computing a product. Check every result before writing the register bank.
 * RU: Снять целиком источник и прежнее назначение до произведения.
 * Проверить все результаты перед записью в банк регистров.
 */
static FVM_Result pbjf_execute_matrix(const PbjfOp *op,
    float registers[][PBJF_LANES])
{
    double right[PBJF_MATRIX_CELLS];
    double left[PBJF_MATRIX_CELLS];
    double result[PBJF_MATRIX_CELLS];
    unsigned int side;
    unsigned int count;
    unsigned int i;
    unsigned int k;
    unsigned int row;
    unsigned int col;
    int matrix_dst;
    PbjfCell cell;

    side = op->matrix_side;
    count = op->count;
    matrix_dst = op->opcode == PBJF_OP_MOV || op->opcode == PBJF_OP_MATMAT;
    for (i = 0; i < side * side; ++i) {
        cell = pbjf_matrix_cell(op->src, side, i);
        right[i] = registers[cell.reg][cell.lane];
    }
    if (op->opcode == PBJF_OP_MOV) {
        for (i = 0; i < count; ++i) {
            result[i] = right[i];
        }
    } else {
        for (i = 0; i < count; ++i) {
            if (matrix_dst) {
                cell = pbjf_matrix_cell(op->dst, side, i);
                left[i] = registers[cell.reg][cell.lane];
            } else {
                left[i] = registers[op->dst][op->dst_lane[i]];
            }
        }
        for (i = 0; i < count; ++i) {
            row = i % side;
            col = i / side;
            result[i] = 0.0;
            for (k = 0; k < side; ++k) {
                if (op->opcode == PBJF_OP_MATMAT) {
                    result[i] += left[k * side + row] * right[col * side + k];
                } else if (op->opcode == PBJF_OP_MATVEC) {
                    result[i] += right[k * side + i] * left[k];
                } else {
                    result[i] += left[k] * right[i * side + k];
                }
            }
        }
    }
    for (i = 0; i < count; ++i) {
        if (!(result[i] >= -FLT_MAX && result[i] <= FLT_MAX)) {
            return FVM_ERROR;
        }
    }
    for (i = 0; i < count; ++i) {
        if (matrix_dst) {
            cell = pbjf_matrix_cell(op->dst, side, i);
            registers[cell.reg][cell.lane] = (float)result[i];
        } else {
            registers[op->dst][op->dst_lane[i]] = (float)result[i];
        }
    }
    return FVM_OK;
}


/* EN: Execute a typed register operation. Comparisons consume scalar inputs
 * and write i0.r. Conversions use nearest integer with half away from zero
 * and explicit signed32 range; no implementation-defined casts.
 * RU: Исполнить типизированную команду. Сравнения читают скаляры и пишут i0.r.
 * Преобразования округляют к ближайшему целому с половинами от нуля,
 * с явным диапазоном signed32; без зависимых от реализации преобразований.
 */
static FVM_Result pbjf_typed(const PbjfOp *op, float registers[][PBJF_LANES],
    long integers[][PBJF_LANES])
{
    long values[PBJF_LANES];
    double left;
    double right;
    double rounded;
    unsigned int i;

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
        case PBJF_OP_INT_FLOAT:
            values[i] = integers[op->src][op->src_lane[i]];
            break;
        case PBJF_OP_FLOAT_BOOL:
            values[i] = registers[op->src][op->src_lane[i]] != 0.0f;
            break;
        case PBJF_OP_FLOAT_INT:
            right = registers[op->src][op->src_lane[i]];
            rounded = right < 0.0 ? ceil(right - 0.5) : floor(right + 0.5);
            if (!(rounded >= -2147483648.0 && rounded <= 2147483647.0)) {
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


/* EN: Execute a validated op on registers. Compute every lane before writing
 * any destination, preserving self-swizzles and overlapping read/write lanes.
 * RU: Выполнить проверенную op над registers. Вычислить все каналы до записи
 * назначения, сохранив самоперестановки и пересекающиеся чтения/записи.
 */
static FVM_Result pbjf_execute(const PbjfOp *op, float registers[][PBJF_LANES],
    long integers[][PBJF_LANES], FVM_PbjSampleFunction sample, void *opaque)
{
    float values[PBJF_LANES];
    float left;
    float right;
    FVM_Result result;
    unsigned int i;

    if (op->bank_mode & PBJF_TYPED_OP) {
        return pbjf_typed(op, registers, integers);
    }
    if (op->matrix_side != 0) {
        return pbjf_execute_matrix(op, registers);
    }
    if (op->opcode == FVM_PBJ_OP_SAMPLE_NEAREST || op->opcode == FVM_PBJ_OP_SAMPLE_LINEAR) {
        if (sample == NULL) {
            return FVM_UNSUPPORTED;
        }
        for (i = 0; i < op->count; ++i) {
            values[i] = 0.0f;
        }
        result = sample(opaque, op->texture,
            op->opcode == FVM_PBJ_OP_SAMPLE_NEAREST ? FVM_PBJ_TEXTURE_NEAREST : FVM_PBJ_TEXTURE_LINEAR,
            registers[op->src][op->src_lane[0]], registers[op->src][op->src_lane[1]],
            values, op->count);
        if (result != FVM_OK) {
            return result;
        }
        for (i = 0; i < op->count; ++i) {
            if (!pbjf_finite(values[i])) {
                return FVM_ERROR;
            }
        }
    } else if (op->opcode >= PBJF_OP_NORMALIZE && op->opcode <= PBJF_OP_CROSS) {
        result = pbjf_vector(op, registers, values);
        if (result != FVM_OK) {
            return result;
        }
    } else {
        for (i = 0; i < op->count; ++i) {
            if (op->opcode == FVM_PBJ_OP_LOAD) {
                values[i] = op->immediate;
            } else {
                left = 0.0f;
                right = registers[op->src][op->src_lane[i]];
                if (pbjf_binary(op->opcode)) {
                    left = registers[op->dst][op->dst_lane[i]];
                }
                result = pbjf_arithmetic(op->opcode, left, right, &values[i]);
                if (result != FVM_OK) {
                    return result;
                }
            }
        }
    }
    for (i = 0; i < op->count; ++i) {
        registers[op->dst][op->dst_lane[i]] = values[i];
    }
    return FVM_OK;
}


/* EN: Run one sample using plan and caller's counted input/output arrays.
 * No output writes until all operations succeed; input/output may overlap.
 * RU: Выполнить отсчёт по plan и массивам input/output с длинами.
 * Выход не записывается до успеха всех операций; вход/выход могут пересекаться.
 */
FVM_Result fvm_pbj_float_plan_run_sampled(const FVM_PbjFloatPlan *plan,
    const float *input, size_t input_count, FVM_PbjSampleFunction sample,
    void *sample_opaque, float *output, size_t output_count)
{
    float registers[FVM_PBJ_FLOAT_REGISTERS][PBJF_LANES];
    long integers[FVM_PBJ_FLOAT_REGISTERS][PBJF_LANES];
    FVM_Result result;
    PbjfCell cell;
    size_t i;

    if (plan == NULL || output == NULL ||
        input_count != plan->info.input_count || output_count != plan->info.output_count ||
        (input_count != 0 && input == NULL)) {
        return FVM_INVALID_ARGUMENT;
    }
    if (plan->texture_count != 0 && sample == NULL) {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; i < input_count; ++i) {
        if (!pbjf_finite(input[i])) {
            return FVM_INVALID_ARGUMENT;
        }
        cell = plan->inputs[i];
        registers[cell.reg][cell.lane] = input[i];
    }
    i = 0;
    while (i < plan->info.operation_count) {
        const PbjfOp *op = &plan->ops[i];

        if (op->opcode == FVM_PBJ_OP_IF) {
            i = integers[op->condition.reg][op->condition.lane] != 0 ?
                i + 1 : op->branch_target;
            continue;
        }
        if (op->opcode == FVM_PBJ_OP_ELSE) {
            i = op->branch_target;
            continue;
        }
        if (op->opcode == FVM_PBJ_OP_ENDIF) {
            ++i;
            continue;
        }
        if (op->opcode == FVM_PBJ_OP_SELECT) {
            pbjf_execute_select(op, registers, integers);
            ++i;
            continue;
        }
        result = pbjf_execute(op, registers, integers, sample, sample_opaque);
        if (result != FVM_OK) {
            return result;
        }
        ++i;
    }
    for (i = 0; i < output_count; ++i) {
        cell = plan->outputs[i];
        output[i] = registers[cell.reg][cell.lane];
    }
    return FVM_OK;
}


/* EN/RU: See pbj_float.h. / См. pbj_float.h. */
FVM_Result fvm_pbj_float_plan_run(const FVM_PbjFloatPlan *plan,
    const float *input, size_t input_count, float *output, size_t output_count)
{
    return fvm_pbj_float_plan_run_sampled(plan, input, input_count, NULL, NULL,
        output, output_count);
}
