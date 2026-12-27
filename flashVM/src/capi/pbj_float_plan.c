/* Copyright (c) 2026 bhgv
 * EN: Construct a finite float IR plan with definite channel assignment.
 * RU: Построение float IR-плана с проверкой определённой инициализации каналов.
 */

#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <limits.h>
#include "pbj_float_private.h"
#include "flashvm/pbj_info.h"


/* EN: Flatten one input matrix in column-major order, without claiming
 * unused lanes. Validate the entire declaration before adding its cells.
 * RU: Развернуть входную матрицу по столбцам, не занимая лишние каналы.
 * Проверить всё объявление до добавления его ячеек.
 */
static FVM_Result pbjf_declare_matrix(const FVM_PbjParameterInfo *param,
    FVM_PbjFloatPlan *plan, unsigned char *declared, unsigned char *initialized,
    unsigned int reg, unsigned int side)
{
    PbjfCell cell;
    unsigned int i;

    if (param->kind != FVM_PBJ_PARAMETER_INPUT || param->mask != side ||
        !pbjf_matrix_range(reg, side) ||
        side * side > FVM_PBJ_FLOAT_INPUTS - plan->info.input_count) {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; i < side * side; ++i) {
        cell = pbjf_matrix_cell(reg, side, i);
        if (declared[cell.reg] & (PBJF_MASK_R >> cell.lane)) {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (i = 0; i < side * side; ++i) {
        cell = pbjf_matrix_cell(reg, side, i);
        plan->inputs[plan->info.input_count++] = cell;
        declared[cell.reg] |= (unsigned char)(PBJF_MASK_R >> cell.lane);
        initialized[cell.reg] |= (unsigned char)(PBJF_MASK_R >> cell.lane);
    }
    return FVM_OK;
}


/* EN: Admit one int/bool input vector. Independent bank masks allow the
 * same register number in both banks, but forbid overlap within either bank.
 * RU: Допустить входной int/bool-вектор. Независимые маски банков разрешают
 * один номер регистра в обоих банках, но запрещают пересечение внутри банка.
 */
static FVM_Result pbjf_declare_integer(const FVM_PbjParameterInfo *param,
    FVM_PbjFloatPlan *plan, unsigned char *declared, unsigned char *initialized)
{
    unsigned char lanes[PBJF_LANES];
    unsigned int reg;
    unsigned int mask;
    unsigned int count;
    unsigned int width;
    unsigned int i;
    size_t index;

    reg = param->register_index;
    if (param->type >= FVM_PBJ_TYPE_INT && param->type <= FVM_PBJ_TYPE_INT4) {
        width = param->type - FVM_PBJ_TYPE_INT + 1U;
    } else if (param->type >= FVM_PBJ_TYPE_BOOL && param->type <= FVM_PBJ_TYPE_BOOL4) {
        width = param->type - FVM_PBJ_TYPE_BOOL + 1U;
    } else {
        return FVM_UNSUPPORTED;
    }
    if (param->kind != FVM_PBJ_PARAMETER_INPUT || !param->integer_bank) {
        return FVM_UNSUPPORTED;
    }
    mask = param->mask;
    count = pbjf_lanes(mask, lanes);
    if (reg >= FVM_PBJ_FLOAT_REGISTERS || count != width ||
        count > FVM_PBJ_FLOAT_INPUTS - plan->info.input_count) {
        return FVM_UNSUPPORTED;
    }
    if (declared[reg] & mask) {
        return FVM_INVALID_ARGUMENT;
    }
    index = plan->info.input_count;
    for (i = 0; i < count; ++i) {
        plan->inputs[index + i].reg = (unsigned short)reg;
        plan->inputs[index + i].lane = lanes[i];
        plan->input_bank[index + i] = 1;
    }
    plan->info.input_count += count;
    plan->has_integer_inputs = 1;
    declared[reg] |= (unsigned char)mask;
    initialized[reg] |= (unsigned char)mask;
    return FVM_OK;
}


/* EN: Add a typed declaration to plan and mark input cells initialized.
 * declared prevents overlapping input/output cell claims. No mutation of source.
 * RU: Добавить типизированное объявление в plan, отметить входы инициализированными.
 * declared запрещает пересечение ячеек входа/выхода. Источник не меняется.
 */
static FVM_Result pbjf_declare(const FVM_PbjParameterInfo *param, FVM_PbjFloatPlan *plan,
                              unsigned char *declared, unsigned char *initialized)
{
    unsigned char lanes[PBJF_LANES];
    unsigned int mask;
    unsigned int count;
    unsigned int reg;
    unsigned int i;
    size_t index;

    reg = param->register_index;
    if (param->integer_bank) {
        return FVM_UNSUPPORTED;
    }
    if (param->type >= FVM_PBJ_TYPE_MATRIX2X2 && param->type <= FVM_PBJ_TYPE_MATRIX4X4) {
        return pbjf_declare_matrix(param, plan, declared, initialized, reg,
            (unsigned int)param->type - FVM_PBJ_TYPE_MATRIX2X2 + 2U);
    }
    if (param->type < FVM_PBJ_TYPE_FLOAT || param->type > FVM_PBJ_TYPE_FLOAT4) {
        return FVM_UNSUPPORTED;
    }
    if (reg >= FVM_PBJ_FLOAT_REGISTERS) {
        return FVM_UNSUPPORTED;
    }
    mask = param->mask;
    count = pbjf_lanes(mask, lanes);
    if (count != (unsigned int)param->type) {
        /* EN: Historical float inputs may claim an entire RGBA word. The
         * type still supplies only its declared cells; the tail is zero.
         * RU: Исторические float-входы могут занимать всё слово RGBA. Тип
         * всё равно задаёт только свои ячейки; хвост заполняется нулями. */
        if (param->kind != FVM_PBJ_PARAMETER_INPUT || mask != PBJF_MASK_ALL) {
            return FVM_UNSUPPORTED;
        }
        count = (unsigned int)param->type;
    }
    if ((declared[reg] & mask) != 0) {
        return FVM_INVALID_ARGUMENT;
    }
    if (param->kind == FVM_PBJ_PARAMETER_INPUT) {
        if (count > FVM_PBJ_FLOAT_INPUTS - plan->info.input_count) {
            return FVM_UNSUPPORTED;
        }
        index = plan->info.input_count;
        for (i = 0; i < count; ++i) {
            plan->inputs[index + i].reg = (unsigned short)reg;
            plan->inputs[index + i].lane = lanes[i];
        }
        plan->info.input_count += count;
        if (mask == PBJF_MASK_ALL && count < PBJF_LANES) {
            /* EN: At most three padding cells per admitted input cell.
             * RU: Не более трёх ячеек дополнения на допущенную ячейку входа. */
            if (PBJF_LANES - count > sizeof(plan->zero_inputs) / sizeof(*plan->zero_inputs) -
                plan->zero_input_count) {
                return FVM_UNSUPPORTED;
            }
            for (i = count; i < PBJF_LANES; ++i) {
                index = plan->zero_input_count++;
                plan->zero_inputs[index].reg = (unsigned short)reg;
                plan->zero_inputs[index].lane = lanes[i];
            }
        }
        initialized[reg] |= (unsigned char)mask;
    } else {
        if (param->kind != FVM_PBJ_PARAMETER_OUTPUT) {
            return FVM_UNSUPPORTED;
        }
        /* EN: Only the last output is published. Earlier output cells
         * remain claimed and uninitialized until a shader writes them.
         * RU: Публикуется лишь последний выход. Предыдущие ячейки выхода
         * остаются занятыми и неинициализированными до записи шейдером. */
        for (i = 0; i < count; ++i) {
            plan->outputs[i].reg = (unsigned short)reg;
            plan->outputs[i].lane = lanes[i];
        }
        plan->info.output_count = count;
    }
    declared[reg] |= (unsigned char)mask;
    return FVM_OK;
}


/* EN: Accept exactly one explicit version-one record (LE32).
 * RU: Принимать ровно одну явную запись версии 1 (LE32).
 */
static int pbjf_version(const FVM_PbjRecord *record)
{
    const unsigned char *bytes;

    bytes = record->bytes;
    return bytes[1] == 1 && bytes[2] == 0 && bytes[3] == 0 && bytes[4] == 0;
}


/* EN: Walk the immutable directory and compile a bounded program.
 * Reject declaration after instruction, unsupported opcodes, duplicate
 * version, absent output and unwritten output channels in the strict profile.
 * plan owns the result.
 * RU: Обойти неизменяемый каталог и скомпилировать ограниченную программу.
 * Отвергнуть объявления после команды, неподдержанные коды, повтор версии,
 * отсутствие выхода и незаписанные выходные каналы строгого профиля.
 * Результат принадлежит plan.
 */
static FVM_Result pbjf_compile_records(const FVM_Pbj *source, FVM_PbjFloatPlan *plan,
    int sampled, int allow_integer, PbjfFlow *flow, FVM_PbjPreparePoll poll, void *opaque)
{
    FVM_PbjRecord record;
    FVM_PbjParameterInfo param;
    unsigned char declared[FVM_PBJ_FLOAT_REGISTERS];
    unsigned char initialized[FVM_PBJ_FLOAT_REGISTERS];
    unsigned char int_initialized[FVM_PBJ_FLOAT_REGISTERS];
    unsigned char int_declared[FVM_PBJ_FLOAT_REGISTERS];
    FVM_Result result;
    size_t i;
    size_t count;
    unsigned int op;
    int seen_version;
    PbjfCell cell;

    memset(declared, 0, sizeof(declared));
    memset(initialized, 0, sizeof(initialized));
    memset(int_initialized, 0, sizeof(int_initialized));
    memset(int_declared, 0, sizeof(int_declared));
    seen_version = 0;
    count = fvm_pbj_record_count(source);

    for (i = 0; i < count; ++i) {
        if (poll != NULL) {
            result = poll(opaque, FVM_PBJ_PREPARE_COMPILE, i, count);
            if (result != FVM_OK) {
                return result;
            }
        }
        result = fvm_pbj_record(source, i, &record);
        if (result != FVM_OK) {
            return result;
        }
        op = record.opcode;
        if (op >= FVM_PBJ_OP_META1) {
            if (plan->info.operation_count != 0 || (op == FVM_PBJ_OP_TEXTURE && !sampled)) {
                return FVM_UNSUPPORTED;
            }
            if (op == FVM_PBJ_OP_PARAMETER) {
                result = fvm_pbj_parameter_info(source, i, &param);
                if (result != FVM_OK) {
                    return result;
                }
                if (allow_integer && param.type >= FVM_PBJ_TYPE_INT) {
                    result = pbjf_declare_integer(&param, plan, int_declared, int_initialized);
                } else {
                    result = pbjf_declare(&param, plan, declared, initialized);
                }
                if (result != FVM_OK) {
                    return result;
                }
            } else if (op == FVM_PBJ_OP_TEXTURE) {
                /* EN: Structural scanner has validated index and channels.
                 * RU: Сканер структуры проверил индекс и число каналов. */
                plan->textures[record.bytes[1]] = record.bytes[2];
                ++plan->texture_count;
            } else if (op == FVM_PBJ_OP_VERSION) {
                if (seen_version || !pbjf_version(&record)) {
                    return FVM_UNSUPPORTED;
                }
                seen_version = 1;
            }
        } else {
            if (plan->zero_output && plan->info.operation_count == 0) {
                size_t lane;

                /* EN: The selected declaration is final when instructions start.
                 * Earlier declared outputs and unrelated temporaries remain strict.
                 * RU: Начало команд фиксирует последнее объявление выхода.
                 * Предыдущие выходы и прочие временные ячейки остаются строгими. */
                for (lane = 0; lane < plan->info.output_count; ++lane) {
                    cell = plan->outputs[lane];
                    initialized[cell.reg] |= (unsigned char)(PBJF_MASK_R >> cell.lane);
                }
            }
            if (plan->info.operation_count >= FVM_PBJ_FLOAT_OPERATIONS) {
                return FVM_UNSUPPORTED;
            }
            plan->ops[plan->info.operation_count].dead_padding = 0;
            if (op >= FVM_PBJ_OP_IF && op <= FVM_PBJ_OP_ENDIF) {
                result = pbjf_flow_control(&record, flow, initialized, int_initialized,
                    plan->ops, plan->info.operation_count);
            } else if (op == FVM_PBJ_OP_SELECT) {
                result = pbjf_decode_select(&record, initialized, int_initialized,
                    &plan->ops[plan->info.operation_count]);
            } else if (sampled && (op == FVM_PBJ_OP_SAMPLE_NEAREST || op == FVM_PBJ_OP_SAMPLE_LINEAR)) {
                result = pbjf_decode_sample(&record, initialized, plan->textures,
                    &plan->ops[plan->info.operation_count]);
            } else {
                result = pbjf_decode(&record, initialized, int_initialized,
                    &plan->ops[plan->info.operation_count]);
            }
            if (result != FVM_OK) {
                return result;
            }
            ++plan->info.operation_count;
        }
    }

    if (!seen_version || flow->depth != 0 || plan->info.output_count == 0 ||
        plan->info.operation_count == 0) {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < plan->info.output_count; ++i) {
        cell = plan->outputs[i];
        if ((initialized[cell.reg] & (PBJF_MASK_R >> cell.lane)) == 0) {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN: Compile source and always discard temporary branch snapshots.
 * RU: Скомпилировать source и всегда освободить временные снимки ветвей. */
static FVM_Result pbjf_compile(const FVM_Pbj *source, FVM_PbjFloatPlan *plan, int sampled,
    int allow_integer, FVM_PbjPreparePoll poll, void *opaque)
{
    PbjfFlow flow;
    FVM_Result result;

    flow.frames = NULL;
    flow.depth = 0;
    result = pbjf_compile_records(source, plan, sampled, allow_integer, &flow, poll, opaque);
    pbjf_flow_destroy(&flow);
    return result;
}


/* EN: Build independent plan from source; out and info are required, separate
 * writable destinations and remain unchanged on failure.
 * RU: Построить независимый план из source; out и info — обязательные отдельные
 * записываемые выходы, не меняются при ошибке.
 */
static FVM_Result pbjf_plan_create(const FVM_Pbj *source,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info, int sampled, int allow_integer, int zero_output,
    FVM_PbjPreparePoll poll, void *opaque)
{
    FVM_PbjFloatPlan *plan;
    FVM_Result result;
    size_t capacity;

    if (source == NULL || out == NULL || info == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
    if (CHAR_BIT != 8 || sizeof(float) != 4 || FLT_RADIX != 2 ||
        FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128 || FLT_MIN_EXP != -125 ||
        DBL_MANT_DIG < 53 || DBL_MAX_EXP < 1024 ||
        LONG_MIN > PBJF_SIGNED32_MIN || LONG_MAX < PBJF_SIGNED32_MAX) {
        return FVM_UNSUPPORTED;
    }

    capacity = fvm_pbj_record_count(source);
    if (capacity > FVM_PBJ_FLOAT_OPERATIONS) {
        capacity = FVM_PBJ_FLOAT_OPERATIONS;
    }
    if (capacity == 0 || capacity > ((size_t)-1) / sizeof(PbjfOp)) {
        return FVM_INVALID_ARGUMENT;
    }
    plan = (FVM_PbjFloatPlan *)malloc(sizeof(*plan));
    if (plan == NULL) {
        return FVM_OUT_OF_MEMORY;
    }
    plan->info.input_count = 0;
    plan->zero_input_count = 0;
    plan->zero_output = zero_output;
    plan->info.output_count = 0;
    plan->info.operation_count = 0;
    plan->texture_count = 0;
    plan->has_integer_inputs = 0;
    memset(plan->input_bank, 0, sizeof(plan->input_bank));
    memset(plan->textures, 0, sizeof(plan->textures));
    plan->ops = (PbjfOp *)malloc(capacity * sizeof(*plan->ops));
    if (plan->ops == NULL) {
        fvm_pbj_float_plan_destroy(plan);
        return FVM_OUT_OF_MEMORY;
    }

    result = pbjf_compile(source, plan, sampled, allow_integer, poll, opaque);
    if (result == FVM_OK) {
        result = pbjf_prepare_padding(plan, poll, opaque);
    }
    if (result != FVM_OK) {
        fvm_pbj_float_plan_destroy(plan);
        return result;
    }
    *info = plan->info;
    *out = plan;
    return FVM_OK;
}


/* EN/RU: See pbj_float.h. / См. pbj_float.h. */
FVM_Result fvm_pbj_float_plan_create(const FVM_Pbj *source,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info)
{
    return pbjf_plan_create(source, out, info, 0, 0, 0, NULL, NULL);
}


/* EN/RU: See pbj_sample_plan.h. / См. pbj_sample_plan.h. */
FVM_Result fvm_pbj_float_plan_create_sampled(const FVM_Pbj *source,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info)
{
    return pbjf_plan_create(source, out, info, 1, 0, 0, NULL, NULL);
}


/* EN/RU: See pbj_number_plan.h. / См. pbj_number_plan.h. */
FVM_Result fvm_pbj_number_plan_create(const FVM_Pbj *source, int sampled,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info)
{
    return pbjf_plan_create(source, out, info, sampled != 0, 1, 0, NULL, NULL);
}


/* EN/RU: See pbj_number_plan.h. / См. pbj_number_plan.h. */
FVM_Result fvm_pbj_number_plan_create_profile(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info)
{
    return fvm_pbj_number_plan_create_profile_poll(source, flags, out, info, NULL, NULL);
}


/* EN/RU: See pbj_number_plan.h. / См. pbj_number_plan.h. */
FVM_Result fvm_pbj_number_plan_create_profile_poll(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info,
    FVM_PbjPreparePoll poll, void *opaque)
{
    if (flags & ~(FVM_PBJ_NUMBER_SAMPLED | FVM_PBJ_NUMBER_ZERO_OUTPUT)) {
        return FVM_INVALID_ARGUMENT;
    }
    return pbjf_plan_create(source, out, info,
        (flags & FVM_PBJ_NUMBER_SAMPLED) != 0, 1,
        (flags & FVM_PBJ_NUMBER_ZERO_OUTPUT) != 0, poll, opaque);
}


/* EN/RU: See pbj_sample_plan.h. / См. pbj_sample_plan.h. */
unsigned int fvm_pbj_float_texture_channels(const FVM_PbjFloatPlan *plan,
    unsigned int image_index)
{
    return plan != NULL && image_index < PBJF_TEXTURES ? plan->textures[image_index] : 0U;
}


/* EN: Destroy owned plan and decoded operation array; NULL is accepted.
 * RU: Уничтожить собственный plan и массив декодированных команд; NULL допустим.
 */
void fvm_pbj_float_plan_destroy(FVM_PbjFloatPlan *plan)
{
    if (plan != NULL) {
        free(plan->ops);
        free(plan);
    }
}
