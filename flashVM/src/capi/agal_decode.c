/* Copyright (c) 2026 bhgv
 * EN: Exact AGAL1 wire decoder and lane-level straight-line validation.
 * RU: Точный декодер AGAL1 и проверка компонент линейной программы.
 */
#include "agal_flow_decode.h"
#include <string.h>


/* EN: Read unaligned little-endian uint32 without host byte-order assumptions.
 * RU: Прочитать невыровненный uint32 little endian независимо от хоста. */
static unsigned long word(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
        ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}


/* EN: Test whether an unused operand consists entirely of zero bytes.
 * RU: Проверить нулевые байты неиспользуемого операнда. */
static int zero_bytes(const unsigned char *p, unsigned int count)
{
    unsigned int i;
    for (i = 0; i < count; ++i)
    {
        if (p[i])
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Return number of actual sources; zero means unknown or unsupported.
 * RU: Вернуть число источников; ноль для неизвестной или неподдержанной команды. */
unsigned int fvm_agal_arity(unsigned int op)
{
    if (op <= AGAL_DDY || (op >= AGAL_IFE && op <= AGAL_IFL) || op == AGAL_KIL || op == AGAL_TEX || (op >= AGAL_SGE && op <= AGAL_SNE))
    {
        switch (op)
        {
        case AGAL_MOV: case AGAL_RCP: case AGAL_FRC: case AGAL_SQT:
        case AGAL_RSQ: case AGAL_LOG: case AGAL_EXP: case AGAL_NRM:
        case AGAL_SIN: case AGAL_COS: case AGAL_ABS: case AGAL_NEG:
        case AGAL_SAT: case AGAL_KIL: case AGAL_SGN: case AGAL_DDX: case AGAL_DDY:
            return 1U;
        default:
            return 2U;
        }
    }
    return 0U;
}


/* EN: Identify read lanes before swizzle for direct scalar/vector operations.
 * RU: Определить читаемые компоненты до применения swizzle. */
unsigned int fvm_agal_read_mask(unsigned int op, unsigned int mask)
{
    switch (op)
    {
    case AGAL_NRM: case AGAL_CRS: case AGAL_DP3: case AGAL_M33:
        return AGAL_XYZ;
    case AGAL_DP4: case AGAL_M44: case AGAL_M34: case AGAL_KIL:
        return AGAL_ALL;
    default:
        return mask;
    }
}


/* EN: Compute the mask in the original register after swizzle.
 * RU: Вычислить маску исходного регистра через swizzle. */
static unsigned int selected(unsigned int swizzle, unsigned int mask)
{
    unsigned int i;
    unsigned int result = 0;
    for (i = 0; i < 4U; ++i)
    {
        if (mask & (1U << i))
        {
            result |= 1U << ((swizzle >> (2U * i)) & 3U);
        }
    }
    return result;
}


/* EN: Decode the vertex vc[index + signed displacement] subset. The
 * index must be one readable va/vt component, not a destination or sampler.
 * RU: Декодировать вершинный vc[индекс + знаковое смещение]. Индекс —
 * одна читаемая компонента va/vt, не выход и не сэмплер. */
static FVM_Result relative_source(const unsigned char *p, AgalSource *out,
    AgalPlan *plan, const unsigned char *temps, unsigned int reg)
{
    if (plan->stage || p[4] != AGAL_CONSTANT)
    {
        return FVM_UNSUPPORTED;
    }
    if (p[7] != AGAL_INDIRECT_FLAG || p[6] >= AGAL_INDEX_LANE_COUNT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (p[5] == AGAL_ATTRIBUTE)
    {
        if (reg >= FVM_GRAPHICS_AGAL_ATTRIBUTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        plan->attributes |= 1U << reg;
    }
    else if (p[5] == AGAL_TEMP)
    {
        if (reg >= AGAL_PLAN_TEMPS(plan) || !(temps[reg] & (1U << p[6])))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    out->reg = (unsigned char)reg;
    out->type = AGAL_CONSTANT;
    out->swizzle = p[3];
    out->indirect = 1U;
    out->index_type = p[5];
    out->index_lane = p[6];
    out->offset = (short)(p[2] < AGAL_OFFSET_SIGN ? (int)p[2] : (int)p[2] - AGAL_OFFSET_MODULUS);
    plan->relative_constants = 1U;
    return FVM_OK;
}


/* EN: Read a direct or relative source and validate referenced lanes of one row.
 * RU: Прочитать прямой/косвенный источник и проверить компоненты одной строки. */
static FVM_Result source(const unsigned char *p, AgalSource *out, AgalPlan *plan,
    const unsigned char *temps, unsigned int mask, unsigned int row)
{
    unsigned int reg = p[0] + ((unsigned int)p[1] << 8);
    unsigned int type = p[4];
    unsigned int lanes = selected(p[3], mask);
    if (p[7] & AGAL_INDIRECT_FLAG)
    {
        return relative_source(p, out, plan, temps, reg);
    }
    if (p[2] || p[5] || p[6] || p[7] || reg >= FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS ||
        row >= FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS - reg)
    {
        return FVM_INVALID_ARGUMENT;
    }
    reg += row;
    switch (type)
    {
    case AGAL_ATTRIBUTE:
        if (plan->stage || reg >= FVM_GRAPHICS_AGAL_ATTRIBUTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        plan->attributes |= 1U << reg;
        break;
    case AGAL_CONSTANT:
        if (reg >= (plan->stage ? AGAL_PLAN_FRAGMENT_CONSTANTS(plan) : AGAL_PLAN_VERTEX_CONSTANTS(plan)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        break;
    case AGAL_TEMP:
        if (reg >= AGAL_PLAN_TEMPS(plan) || (temps[reg] & lanes) != lanes)
        {
            return FVM_INVALID_ARGUMENT;
        }
        break;
    case AGAL_VARYING:
        if (!plan->stage || reg >= AGAL_PLAN_VARYINGS(plan))
        {
            return FVM_INVALID_ARGUMENT;
        }
        plan->reads[reg] |= (unsigned char)lanes;
        break;
    default:
        return FVM_INVALID_ARGUMENT;
    }
    out->reg = p[0];
    out->type = (unsigned char)type;
    out->swizzle = p[3];
    return FVM_OK;
}


/* EN: Validate destination without making its lanes readable early.
 * RU: Проверить назначение, не делая его компоненты читаемыми раньше времени. */
static int destination(const unsigned char *p, AgalInstruction *ins, const AgalPlan *plan)
{
    unsigned int type = p[3];
    unsigned int reg = p[0];
    unsigned int mask = p[2];
    if (p[1] || !mask || mask > AGAL_ALL ||
        !((type == AGAL_TEMP && reg < AGAL_PLAN_TEMPS(plan)) ||
          (type == AGAL_OUTPUT && !reg) ||
          (type == AGAL_VARYING && !plan->stage && reg < AGAL_PLAN_VARYINGS(plan))))
    {
        return 0;
    }
    if ((ins->opcode == AGAL_NRM || ins->opcode == AGAL_CRS ||
         ins->opcode == AGAL_M33 || ins->opcode == AGAL_M34) && (mask & 8U))
    {
        return 0;
    }
    ins->reg = (unsigned char)reg;
    ins->mask = (unsigned char)mask;
    ins->type = (unsigned char)type;
    return 1;
}


/* EN: Decode the distinct 64-bit fs operand. RGBA/DXT1/DXT5 baseline supports
 * 2D/cube, clamp/repeat, nearest/linear and three mip modes. Different state
 * for the same slot is rejected, but per-instruction signed bias may differ.
 * RU: Декодировать отдельный 64-битный fs. RGBA/DXT1/DXT5: 2D/cube, clamp/repeat,
 * nearest/linear и три mip. Разные состояния одного слота не допускаются,
 * знаковый bias каждой команды может отличаться. */
static FVM_Result sampler(const unsigned char *p, AgalPlan *plan, AgalInstruction *ins, unsigned int flags)
{
    AgalSampler state;
    AgalSampler *old;
    unsigned int dim = p[5] >> 4;
    if (!plan->stage)
    {
        return FVM_UNSUPPORTED;
    }
    if (p[1] || p[0] >= AGAL_PLAN_SAMPLERS(plan) || p[3] || p[4] != AGAL_SAMPLER_TYPE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    state.encoding = p[5] & AGAL_NIBBLE;
    state.faces = dim ? FVM_GRAPHICS_TEXTURE_CUBE : FVM_GRAPHICS_TEXTURE_2D;
    state.ignore = p[6] & AGAL_IGNORE_SAMPLER;
    state.address = p[6] >> 4;
    state.mip = p[7] & AGAL_NIBBLE;
    state.filter = p[7] >> 4;
    if (dim > 1U || state.encoding > FVM_GRAPHICS_TEXTURE_DXT5 || (p[6] & AGAL_NIBBLE & ~((flags & FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE) ? AGAL_IGNORE_SAMPLER : 0U)) ||
        state.address > ((flags & FVM_GRAPHICS_PROGRAM_FP13_WRAP) ? 3U : 1U) || state.mip > FVM_GRAPHICS_MIP_LINEAR ||
        state.filter > FVM_GRAPHICS_TEXTURE_LINEAR || (dim && state.address))
    {
        return FVM_UNSUPPORTED;
    }
    old = plan->samplers + p[0];
    if (old->faces && (old->faces != state.faces || old->encoding != state.encoding || old->ignore != state.ignore || old->address != state.address ||
        old->mip != state.mip || old->filter != state.filter))
    {
        return FVM_UNSUPPORTED;
    }
    *old = state;
    ins->b.reg = p[0];
    ins->b.type = AGAL_SAMPLER_TYPE;
    ins->bias = (short)(p[2] < AGAL_OFFSET_SIGN ? (int)p[2] : (int)p[2] - AGAL_OFFSET_MODULUS);
    return FVM_OK;
}


/* EN: Conditional operands select one replicated component; block markers
 * have no operands. Keep reserved bytes zero and reject legacy versions.
 * RU: Условия используют одну повторённую компоненту; маркеры без операндов.
 * Зарезервированные байты нулевые; старый формат не допускается. */
static FVM_Result flow_instruction(const unsigned char *p, AgalPlan *plan,
    AgalInstruction *ins, const unsigned char *temps, unsigned int op)
{
    FVM_Result result;
    if (plan->version != AGAL2_VERSION)
    {
        return FVM_UNSUPPORTED;
    }
    if (!zero_bytes(p + 4, 4))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ins->opcode = (unsigned char)op;
    if (op >= AGAL_ELS)
    {
        return zero_bytes(p + 8, 16) ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (p[11] != (p[11] & 3U) * 85U || p[19] != (p[19] & 3U) * 85U)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = source(p + 8, &ins->a, plan, temps, 1U, 0);
    return result == FVM_OK ? source(p + 16, &ins->b, plan, temps, 1U, 0) : result;
}


/* EN: Decode one record and validate all sources before destination publication.
 * RU: Декодировать одну команду, проверяя источники до публикации назначения. */
static FVM_Result instruction(const unsigned char *p, AgalPlan *plan,
    AgalInstruction *ins, unsigned char *temps, unsigned int *output, unsigned int flags)
{
    unsigned long opcode = word(p);
    unsigned int arity = opcode <= AGAL_SNE ? fvm_agal_arity((unsigned int)opcode) : 0U;
    unsigned int read_mask;
    unsigned int row;
    FVM_Result result;
    if (opcode >= AGAL_IFE && opcode <= AGAL_EIF)
    {
        return flow_instruction(p, plan, ins, temps, (unsigned int)opcode);
    }
    if (!arity)
    {
        return FVM_UNSUPPORTED;
    }
    ins->opcode = (unsigned char)opcode;
    if (opcode == AGAL_DDX || opcode == AGAL_DDY)
    {
        if (!plan->stage || plan->version != AGAL2_VERSION)
        {
            return FVM_UNSUPPORTED;
        }
        plan->derivatives = 1U;
    }
    if (opcode == AGAL_KIL)
    {
        if (!plan->stage || !zero_bytes(p + 4, 4))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else if (!destination(p + 4, ins, plan))
    {
        return FVM_INVALID_ARGUMENT;
    }
    read_mask = fvm_agal_read_mask((unsigned int)opcode, ins->mask);
    if (opcode == AGAL_TEX)
    {
        result = sampler(p + 16, plan, ins, flags);
        if (result != FVM_OK)
        {
            return result;
        }
        read_mask = plan->samplers[ins->b.reg].faces == FVM_GRAPHICS_TEXTURE_CUBE ? AGAL_XYZ : AGAL_XY;
    }
    result = source(p + 8, &ins->a, plan, temps, read_mask, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    if (arity == 1U)
    {
        if (!zero_bytes(p + 16, 8))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else if (opcode >= AGAL_M33 && opcode <= AGAL_M34)
    {
        /* EN: Matrix rows must be consecutive constants (direct or relative).
         * RU: Строки матрицы — последовательные константы. */
        if (p[20] != AGAL_CONSTANT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (row = 0; row < 4U; ++row)
        {
            if (ins->mask & (1U << row))
            {
                result = source(p + 16, &ins->b, plan, temps, read_mask, row);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
    }
    else if (opcode != AGAL_TEX)
    {
        result = source(p + 16, &ins->b, plan, temps, read_mask, 0);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (opcode != AGAL_KIL)
    {
        if (ins->type == AGAL_TEMP)
        {
            temps[ins->reg] |= ins->mask;
        }
        else if (ins->type == AGAL_VARYING)
        {
            plan->writes[ins->reg] |= ins->mask;
            plan->may_write[ins->reg] |= ins->mask;
        }
        else
        {
            *output |= ins->mask;
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_record_count(const void *data, size_t bytes, unsigned int stage,
    unsigned int flags, unsigned int *out)
{
    const unsigned char *p = (const unsigned char *)data;
    size_t count;
    unsigned long version;
    if (!p || !out || stage > 1U || bytes < AGAL_HEADER_BYTES ||
        p[0] != AGAL_MAGIC || p[5] != AGAL_STAGE_MARKER || p[6] != stage)
    {
        return FVM_INVALID_ARGUMENT;
    }
    version = word(p + 1);
    if (version != AGAL_VERSION &&
        (version != AGAL2_VERSION || !(flags & FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)))
    {
        return FVM_UNSUPPORTED;
    }
    count = (bytes - AGAL_HEADER_BYTES) / AGAL_RECORD_BYTES;
    if (!count || count > (version == AGAL_VERSION ? AGAL_MAX_INSTRUCTIONS : AGAL2_MAX_INSTRUCTIONS) ||
        (bytes - AGAL_HEADER_BYTES) % AGAL_RECORD_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = (unsigned int)count;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_decode(const void *data, size_t bytes, unsigned int stage, unsigned int flags,
    AgalInstruction *code, unsigned int capacity, AgalPlan *plan)
{
    const unsigned char *p = (const unsigned char *)data;
    unsigned char temps[AGAL_TEMPS];
    AgalFlowCheck flow;
    unsigned int output = 0;
    unsigned int i, count;
    FVM_Result result = fvm_agal_record_count(data, bytes, stage, flags, &count);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!plan || !code || capacity < count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(plan, 0, sizeof(*plan));
    memset(temps, 0, sizeof(temps));
    memset(&flow, 0, sizeof(flow));
    memset(code, 0, count * sizeof(*code));
    plan->code = code;
    plan->version = (unsigned int)word(p + 1);
    plan->stage = stage;
    plan->count = count;
    p += AGAL_HEADER_BYTES;
    for (i = 0; i < plan->count; ++i, p += AGAL_RECORD_BYTES)
    {
        result = instruction(p, plan, plan->code + i, temps, &output, flags);
        if (result == FVM_OK && flow.depth &&
            (plan->code[i].opcode == AGAL_DDX || plan->code[i].opcode == AGAL_DDY))
        {
            return FVM_UNSUPPORTED;
        }
        if (result == FVM_OK)
        {
            result = fvm_agal_flow_step(&flow, plan, i, temps, &output);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (plan->derivatives)
    {
        int killed = 0;
        for (i = 0; i < plan->count; ++i)
        {
            const unsigned int op = plan->code[i].opcode;
            /* EN: A killed helper must not be required by later TEX or derivative.
             * RU: Отброшенный сосед не должен требоваться последующим TEX/производной. */
            if (op == AGAL_KIL)
            {
                killed = 1;
            }
            else if (killed && (op == AGAL_TEX || op == AGAL_DDX || op == AGAL_DDY))
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    return !flow.depth && output == AGAL_ALL ? FVM_OK : FVM_INVALID_ARGUMENT;
}
