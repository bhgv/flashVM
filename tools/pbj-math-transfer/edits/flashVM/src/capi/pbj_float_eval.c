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


/* EN: Execute a validated op on registers. Compute every lane before writing
 * any destination, preserving self-swizzles and overlapping read/write lanes.
 * RU: Выполнить проверенную op над registers. Вычислить все каналы до записи
 * назначения, сохранив самоперестановки и пересекающиеся чтения/записи.
 */
static FVM_Result pbjf_execute(const PbjfOp *op, float registers[][PBJF_LANES],
    FVM_PbjSampleFunction sample, void *opaque)
{
    float values[PBJF_LANES];
    float left;
    float right;
    FVM_Result result;
    unsigned int i;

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
    for (i = 0; i < plan->info.operation_count; ++i) {
        result = pbjf_execute(&plan->ops[i], registers, sample, sample_opaque);
        if (result != FVM_OK) {
            return result;
        }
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
