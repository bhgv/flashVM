/* Copyright (c) 2026 bhgv
 * EN: Finite scalar CPU reference for validated direct AGAL1 instructions.
 * RU: Скалярный конечный эталон CPU для проверенных прямых команд AGAL1.
 */
#include "agal_private.h"
#include "flashvm/graphics_sampler.h"
#include <float.h>
#include <math.h>
#include <string.h>


/* EN: Check a double can be represented as a finite binary32 value.
 * RU: Проверить представимость double конечным значением binary32. */
static int finite_float(double value)
{
    return value == value && value >= -(double)FLT_MAX && value <= (double)FLT_MAX;
}


/* EN: Load the selected lanes of a validated source, adding a matrix row.
 * Output is local scratch, unread lanes are zero. Nonfinite reads fail.
 * RU: Загрузить выбранные компоненты проверенного источника со строкой матрицы.
 * Выход — локальная память, остальные компоненты нулевые. Неконечный вход — отказ. */
static int load_source(const AgalSource *source, unsigned int row,
    const FVM_GraphicsShaderInputs *inputs, float temps[AGAL_TEMPS][4],
    unsigned int mask, double *out)
{
    const float *reg;
    unsigned int index = source->reg + row;
    unsigned int i;
    switch (source->type)
    {
    case AGAL_ATTRIBUTE:
        reg = inputs->attributes[index];
        break;
    case AGAL_CONSTANT:
        reg = inputs->constants[index];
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
 * its selected lanes, preserving source aliasing. Return 2 for kill.
 * RU: Вычислить команду независимо, затем записать только выбранные компоненты,
 * сохраняя алиасинг. Вернуть 2 для kill. */
static int execute(const AgalInstruction *ins, const FVM_GraphicsShaderInputs *inputs,
    float temps[AGAL_TEMPS][4], FVM_GraphicsShaderOutputs *result)
{
    unsigned int op = ins->opcode;
    unsigned int mask = fvm_agal_read_mask(op, ins->mask);
    unsigned int i;
    double a[4];
    double b[4] = {0.0, 0.0, 0.0, 0.0};
    double value[4] = {0.0, 0.0, 0.0, 0.0};
    double length;
    float *dest;
    if (!load_source(&ins->a, 0, inputs, temps, mask, a))
    {
        return 0;
    }
    if (op == AGAL_KIL)
    {
        return a[0] < 0.0 || a[1] < 0.0 || a[2] < 0.0 || a[3] < 0.0 ? 2 : 1;
    }
    if (op >= AGAL_M33 && op <= AGAL_M34)
    {
        for (i = 0; i < 4U; ++i)
        {
            if (ins->mask & (1U << i))
            {
                if (!load_source(&ins->b, i, inputs, temps, mask, b))
                {
                    return 0;
                }
                value[i] = dot(a, b, op == AGAL_M33 ? 3U : 4U);
            }
        }
    }
    else
    {
        if (fvm_agal_arity(op) == 2U && !load_source(&ins->b, 0, inputs, temps, mask, b))
        {
            return 0;
        }
        switch (op)
        {
        case AGAL_NRM:
            length = sqrt(dot(a, a, 3U));
            if (length == 0.0)
            {
                return 0;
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
                    return 0;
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
            return 0;
        }
    }
    for (i = 0; i < 4U; ++i)
    {
        if (ins->mask & (1U << i))
        {
            dest[i] = (float)value[i];
        }
    }
    return 1;
}


/* EN: Execute one validated tex. Load XY (2D) or XYZ (cube) selected by
 * swizzle, resolve the current weak fs token and read the base mip. A late
 * provider failure propagates unchanged; destination lanes are untouched.
 * RU: Выполнить проверенную tex. Читать XY (2D) или XYZ (cube) с учётом swizzle,
 * разрешить текущий слабый fs-токен и читать базовый mip. Поздний отказ
 * провайдера передаётся без изменения; компоненты назначения нетронуты. */
static FVM_Result execute_sample(FVM_GraphicsDevice *device, const AgalInstruction *ins,
    const FVM_GraphicsShaderInputs *inputs, float temps[AGAL_TEMPS][4],
    FVM_GraphicsShaderOutputs *result)
{
    FVM_GraphicsHandle texture;
    FVM_GraphicsTextureInfo info;
    double uv[4];
    float rgba[FVM_GRAPHICS_SAMPLE_COMPONENTS];
    float *dest;
    unsigned int i;
    FVM_GraphicsSamplerState sampler;
    FVM_Result status;
    if (!load_source(&ins->a, 0, inputs, temps, ins->sampler_dimension ? AGAL_XYZ : 3U, uv))
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_graphics_texture_get_binding(device, ins->b.reg, &texture);
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_graphics_sampler_init(&sampler);
    if (status != FVM_OK)
    {
        return status;
    }
    sampler.address_u = (FVM_GraphicsTextureAddress)ins->sampler_wrap;
    sampler.address_v = sampler.address_u;
    sampler.filter = (FVM_GraphicsTextureFilter)ins->sampler_filter;
    if (ins->sampler_dimension)
    {
        status = fvm_graphics_texture_sample_cube(device, texture, uv[0], uv[1], uv[2],
            0.0, &sampler, rgba);
    }
    else
    {
        info.struct_size = sizeof(info);
        status = fvm_graphics_texture_info(device, texture, &info);
        if (status != FVM_OK)
        {
            return status;
        }
        if (info.faces != FVM_GRAPHICS_TEXTURE_2D)
        {
            return FVM_INVALID_ARGUMENT;
        }
        status = fvm_graphics_texture_sample_face(device, texture, 0, uv[0], uv[1],
            0.0, &sampler, rgba);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    dest = ins->type == AGAL_TEMP ? temps[ins->reg] : result->output;
    for (i = 0; i < 4U; ++i)
    {
        if (ins->mask & (1U << i))
        {
            dest[i] = rgba[i];
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_evaluate(FVM_GraphicsDevice *device, const AgalPlan *plan, const FVM_GraphicsShaderInputs *inputs,
    FVM_GraphicsShaderOutputs *out)
{
    FVM_GraphicsShaderOutputs result;
    float temps[AGAL_TEMPS][4];
    unsigned int i;
    int status;
    memset(temps, 0, sizeof(temps));
    memset(&result, 0, sizeof(result));
    result.struct_size = sizeof(result);
    for (i = 0; i < plan->count; ++i)
    {
        if (plan->code[i].opcode == AGAL_TEX)
        {
            FVM_Result sample_status = execute_sample(device, plan->code + i, inputs, temps, &result);
            if (sample_status != FVM_OK)
            {
                return sample_status;
            }
            continue;
        }
        status = execute(plan->code + i, inputs, temps, &result);
        if (!status)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (status == 2)
        {
            memset(&result, 0, sizeof(result));
            result.struct_size = sizeof(result);
            result.discarded = 1;
            break;
        }
    }
    *out = result;
    return FVM_OK;
}
