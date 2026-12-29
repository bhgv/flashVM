/* Copyright (c) 2026 bhgv
 * EN: Finite scalar CPU reference for validated AGAL instructions.
 * RU: Скалярный конечный эталон CPU для проверенных команд AGAL.
 */
#include "agal_private.h"
#include <float.h>
#include <math.h>
#include <string.h>


/* EN: Check a double can be represented as a finite binary32 value.
 * RU: Проверить представимость double конечным значением binary32. */
static int finite_float(double value)
{
    return value == value && value >= -(double)FLT_MAX && value <= (double)FLT_MAX;
}


/* EN: Resolve one relative vertex constant row, checking the numeric
 * address before conversion to an array index. Index truncates toward zero.
 * RU: Разрешить строку косвенной vc, до преобразования проверить адрес.
 * Индекс округляется к нулю. */
static int relative_index(const AgalSource *source, unsigned int row,
    const FVM_GraphicsShaderInputs *inputs, float temps[AGAL_TEMPS][4], unsigned int limit, unsigned int *out)
{
    double index = source->index_type == AGAL_ATTRIBUTE ?
        inputs->attributes[source->reg][source->index_lane] :
        temps[source->reg][source->index_lane];
    double address;
    if (!finite_float(index))
    {
        return 0;
    }
    address = (index < 0.0 ? ceil(index) : floor(index)) + source->offset + row;
    if (!(address >= 0.0 && address < limit))
    {
        return 0;
    }
    *out = (unsigned int)address;
    return 1;
}


/* EN: Load the selected lanes of a validated source, adding a matrix row.
 * Output is local scratch, unread lanes are zero. Nonfinite reads fail.
 * RU: Загрузить выбранные компоненты проверенного источника со строкой матрицы.
 * Выход — локальная память, остальные компоненты нулевые. Неконечный вход — отказ. */
static int load_source(const AgalSource *source, unsigned int row,
    const FVM_GraphicsShaderInputs *inputs, float temps[AGAL_TEMPS][4],
    const float (*bank)[4], unsigned int limit, unsigned int mask, double *out)
{
    const float *reg;
    unsigned int index = source->reg + row;
    unsigned int i;
    if (source->indirect && !relative_index(source, row, inputs, temps, limit, &index))
    {
        return 0;
    }
    switch (source->type)
    {
    case AGAL_ATTRIBUTE:
        reg = inputs->attributes[index];
        break;
    case AGAL_CONSTANT:
        if (index >= limit)
        {
            return 0;
        }
        reg = bank ? bank[index] : inputs->constants[index];
        break;
    case AGAL_VARYING:
        reg = inputs->varyings[index];
        break;
    default:
        reg = temps[index];
        break;
    }
    for (i = 0; i < 4U; ++i)
    {
        out[i] = (mask & (1U << i)) ? reg[(source->swizzle >> (2U * i)) & 3U] : 0.0;
        if (!finite_float(out[i]))
        {
            return 0;
        }
    }
    return 1;
}


#include "agal_eval_flow.inc"


/* EN: Dot product over the requested three or four components.
 * RU: Скалярное произведение по трём или четырём компонентам. */
static double dot(const double *a, const double *b, unsigned int count)
{
    double result = 0.0;
    unsigned int i;
    for (i = 0; i < count; ++i)
    {
        result += a[i] * b[i];
    }
    return result;
}


/* EN: Evaluate one lane of a scalar opcode, rejecting undefined arithmetic.
 * No side effects except scratch out on success.
 * RU: Вычислить одну компоненту скалярной команды, отклоняя неопределённые
 * операции. Нет эффектов, кроме локального результата при успехе. */
static int scalar(unsigned int op, double a, double b, double *out)
{
    double value;
    switch (op)
    {
    case AGAL_MOV:
        value = a;
        break;
    case AGAL_ADD:
        value = a + b;
        break;
    case AGAL_SUB:
        value = a - b;
        break;
    case AGAL_MUL:
        value = a * b;
        break;
    case AGAL_DIV:
        if (b == 0.0)
        {
            return 0;
        }
        value = a / b;
        break;
    case AGAL_RCP:
        if (a == 0.0)
        {
            return 0;
        }
        value = 1.0 / a;
        break;
    case AGAL_MIN:
        value = a < b ? a : b;
        break;
    case AGAL_MAX:
        value = a > b ? a : b;
        break;
    case AGAL_FRC:
        value = a - floor(a);
        break;
    case AGAL_SQT:
        if (a < 0.0)
        {
            return 0;
        }
        value = sqrt(a);
        break;
    case AGAL_RSQ:
        if (a <= 0.0)
        {
            return 0;
        }
        value = 1.0 / sqrt(a);
        break;
    case AGAL_POW:
        if (a < 0.0 || (a == 0.0 && b <= 0.0))
        {
            return 0;
        }
        value = pow(a, b);
        break;
    case AGAL_LOG:
        if (a <= 0.0)
        {
            return 0;
        }
        value = log(a) / log(2.0);
        break;
    case AGAL_EXP:
        value = pow(2.0, a);
        break;
    case AGAL_SIN:
        value = sin(a);
        break;
    case AGAL_COS:
        value = cos(a);
        break;
    case AGAL_ABS:
        value = fabs(a);
        break;
    case AGAL_NEG:
        value = -a;
        break;
    case AGAL_SAT:
        value = a < 0.0 ? 0.0 : (a > 1.0 ? 1.0 : a);
        break;
    case AGAL_SGE:
        value = a >= b ? 1.0 : 0.0;
        break;
    case AGAL_SLT:
        value = a < b ? 1.0 : 0.0;
        break;
    case AGAL_SGN:
        value = a < 0.0 ? -1.0 : (a > 0.0 ? 1.0 : 0.0);
        break;
    case AGAL_SEQ:
        value = a == b ? 1.0 : 0.0;
        break;
    case AGAL_SNE:
        value = a != b ? 1.0 : 0.0;
        break;
    default:
        return 0;
    }
    *out = value;
    return finite_float(value);
}


/* EN: Evaluate an instruction into an independent result, then publish only
 * its selected lanes, preserving source aliasing. Set discard on kill.
 * RU: Вычислить команду независимо, затем записать только выбранные компоненты,
 * сохраняя алиасинг. При kill выставить discard. */
static FVM_Result execute(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInstruction *ins, const FVM_GraphicsShaderInputs *inputs,
    const float (*bank)[4], unsigned int limit,
    const FVM_GraphicsSamplerState *states, float temps[AGAL_TEMPS][4], double lod, FVM_GraphicsShaderOutputs *result)
{
    unsigned int op = ins->opcode;
    unsigned int mask = fvm_agal_read_mask(op, ins->mask);
    unsigned int i;
    double a[4];
    double b[4] = {0.0, 0.0, 0.0, 0.0};
    double value[4] = {0.0, 0.0, 0.0, 0.0};
    double length;
    float *dest;
    if (op == AGAL_TEX)
    {
        mask = plan->samplers[ins->b.reg].faces == FVM_GRAPHICS_TEXTURE_CUBE ? AGAL_XYZ : AGAL_XY;
    }
    if (!load_source(&ins->a, 0, inputs, temps, bank, limit, mask, a))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (op == AGAL_KIL)
    {
        result->discarded = a[0] < 0.0 || a[1] < 0.0 || a[2] < 0.0 || a[3] < 0.0;
        return FVM_OK;
    }
    if (op == AGAL_TEX)
    {
        float rgba[FVM_GRAPHICS_SAMPLE_COMPONENTS];
        FVM_Result status = fvm_agal_sample(device, plan->samplers + ins->b.reg,
            states + ins->b.reg, ins->b.reg, ins->bias, lod, a, rgba);
        if (status != FVM_OK)
        {
            return status;
        }
        for (i = 0; i < FVM_GRAPHICS_SAMPLE_COMPONENTS; ++i)
        {
            value[i] = rgba[i];
        }
    }
    else if (op >= AGAL_M33 && op <= AGAL_M34)
    {
        for (i = 0; i < 4U; ++i)
        {
            if (ins->mask & (1U << i))
            {
                if (!load_source(&ins->b, i, inputs, temps, bank, limit, mask, b))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                value[i] = dot(a, b, op == AGAL_M33 ? 3U : 4U);
            }
        }
    }
    else
    {
        if (fvm_agal_arity(op) == 2U && !load_source(&ins->b, 0, inputs, temps, bank, limit, mask, b))
        {
            return FVM_INVALID_ARGUMENT;
        }
        switch (op)
        {
        case AGAL_NRM:
            length = sqrt(dot(a, a, 3U));
            if (length == 0.0)
            {
                return FVM_INVALID_ARGUMENT;
            }
            for (i = 0; i < 3U; ++i)
            {
                value[i] = a[i] / length;
            }
            break;
        case AGAL_CRS:
            value[0] = a[1] * b[2] - a[2] * b[1];
            value[1] = a[2] * b[0] - a[0] * b[2];
            value[2] = a[0] * b[1] - a[1] * b[0];
            break;
        case AGAL_DP3:
        case AGAL_DP4:
            length = dot(a, b, op == AGAL_DP3 ? 3U : 4U);
            for (i = 0; i < 4U; ++i)
            {
                value[i] = length;
            }
            break;
        default:
            for (i = 0; i < 4U; ++i)
            {
                if ((ins->mask & (1U << i)) && !scalar(op, a[i], b[i], &value[i]))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            break;
        }
    }
    dest = ins->type == AGAL_TEMP ? temps[ins->reg] :
        (ins->type == AGAL_VARYING ? result->varyings[ins->reg] : result->output);
    for (i = 0; i < 4U; ++i)
    {
        if ((ins->mask & (1U << i)) && !finite_float(value[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (i = 0; i < 4U; ++i)
    {
        if (ins->mask & (1U << i))
        {
            dest[i] = (float)value[i];
        }
    }
    return FVM_OK;
}


/* EN: Evaluate source coordinates before executing tex in any lane. Invalid
 * helper coordinates remove only that helper from subsequent instructions.
 * RU: Получить координаты до исполнения tex; недопустимые координаты
 * соседа отключают только данного соседа для последующих команд. */
static FVM_Result texture_lod(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInstruction *ins, const FVM_GraphicsShaderInputs *inputs,
    const float (*bank)[4], unsigned int limit,
    const FVM_GraphicsSamplerState *states, float temps[FVM_FRAGMENT_SAMPLES][AGAL_TEMPS][4], unsigned int *valid, double *lod)
{
    const AgalSampler *sampler = plan->samplers + ins->b.reg;
    const unsigned int mask = sampler->faces == FVM_GRAPHICS_TEXTURE_CUBE ? AGAL_XYZ : AGAL_XY;
    double coords[FVM_FRAGMENT_SAMPLES][4];
    unsigned int i;

    for (i = 0; i < FVM_FRAGMENT_SAMPLES; ++i)
    {
        if (!(*valid & (1U << i)))
        {
            continue;
        }
        if (!load_source(&ins->a, 0, inputs + i, temps[i], bank, limit, mask, coords[i]) ||
            (mask == AGAL_XYZ && coords[i][0] == 0.0 && coords[i][1] == 0.0 && coords[i][2] == 0.0))
        {
            if (!i)
            {
                return FVM_INVALID_ARGUMENT;
            }
            *valid &= ~(1U << i);
        }
    }
    return fvm_agal_lod(device, sampler, states + ins->b.reg, ins->b.reg, coords, *valid, lod);
}


/* EN: Evaluate admitted samples with a shared explicit constant bank, or
 * each input's legacy bank if bank is null. Clamp reads to both wire and storage limits.
 * RU: Вычислить допущенные пробы с общим явным банком либо банком каждого
 * входа при bank=null. Учитывать предел формата и вместимость массива. */
static FVM_Result evaluate_samples(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const FVM_GraphicsShaderInputs *inputs, const float (*bank)[4], unsigned int bank_count,
    unsigned int valid, int bound, FVM_GraphicsShaderOutputs *out)
{
    FVM_GraphicsShaderOutputs results[FVM_FRAGMENT_SAMPLES];
    float temps[FVM_FRAGMENT_SAMPLES][AGAL_TEMPS][4];
    unsigned int i;
    unsigned int lane;
    unsigned int limit = plan->stage ? AGAL_PLAN_FRAGMENT_CONSTANTS(plan) : AGAL_PLAN_VERTEX_CONSTANTS(plan);
    FVM_GraphicsSamplerState states[FVM_GRAPHICS_TEXTURE_SLOTS];
    FVM_Result status = fvm_agal_sampler_preflight(device, plan, bound, states);
    if (status != FVM_OK)
    {
        return status;
    }
    if (limit > bank_count)
    {
        limit = bank_count;
    }
    /* Flow plans contain no texture reads; helper lanes are unobservable.
     * В планах с ветвлением нет выборок; результаты соседей не наблюдаемы. */
    if (plan->flow)
    {
        valid = FVM_FRAGMENT_CENTER;
    }
    memset(temps, 0, sizeof(temps));
    memset(results, 0, sizeof(results));
    results[0].struct_size = sizeof(results[0]);
    for (i = 0; i < plan->count; ++i)
    {
        const AgalInstruction *ins = plan->code + i;
        double lod = 0.0;
        if (ins->opcode >= AGAL_IFE && ins->opcode <= AGAL_EIF)
        {
            status = flow_next(ins, inputs, temps[0], bank, limit, &i);
            if (status != FVM_OK)
            {
                return status;
            }
            continue;
        }
        if (ins->opcode == AGAL_TEX && valid != FVM_FRAGMENT_CENTER)
        {
            status = texture_lod(device, plan, ins, inputs, bank, limit, states, temps, &valid, &lod);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        status = execute(device, plan, ins, inputs, bank, limit, states, temps[0], lod, results);
        if (status != FVM_OK)
        {
            return status;
        }
        if (results[0].discarded)
        {
            memset(results, 0, sizeof(results[0]));
            results[0].struct_size = sizeof(results[0]);
            results[0].discarded = 1;
            break;
        }
        /* KIL affects actual coverage, not helper register evaluation.
         * KIL влияет на покрытие, а не вычисление регистров соседей. */
        if (ins->opcode == AGAL_KIL)
        {
            continue;
        }
        for (lane = 1; lane < FVM_FRAGMENT_SAMPLES; ++lane)
        {
            if (valid & (1U << lane))
            {
                status = execute(device, plan, ins, inputs + lane, bank, limit, states, temps[lane], lod, results + lane);
                if (status != FVM_OK)
                {
                    /* All sample coordinates were validated; TEX errors can
                     * be provider failures and must roll back the draw.
                     * Координаты tex проверены; ошибки провайдера не скрываем. */
                    if (ins->opcode == AGAL_TEX)
                    {
                        return status;
                    }
                    valid &= ~(1U << lane);
                }
            }
        }
    }
    *out = results[0];
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_evaluate_raster(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const FVM_GraphicsShaderInputs *inputs, unsigned int valid, int bound, FVM_GraphicsShaderOutputs *out)
{
    return evaluate_samples(device, plan, inputs, NULL, FVM_GRAPHICS_AGAL_CONSTANTS, valid, bound, out);
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_evaluate(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const FVM_GraphicsShaderInputs *inputs, const float (*bank)[4], unsigned int bank_count,
    int bound, FVM_GraphicsShaderOutputs *out)
{
    return evaluate_samples(device, plan, inputs, bank, bank_count, FVM_FRAGMENT_CENTER, bound, out);
}
