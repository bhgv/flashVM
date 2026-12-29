/* Copyright (c) 2026 bhgv
 * EN: Aligned screen quad evaluation; included after execute.
 * RU: Исполнение экранного квадрата; подключается после execute.
 */


/* EN: Snapshot every swizzled operand before any writes, including aliases.
 * RU: Снять все операнды до записи, в том числе при совпадении регистров. */
static FVM_Result derivative(const AgalInstruction *ins, const AgalInvocation *inputs,
    float temps[FVM_DERIVATIVE_SAMPLES][AGAL_TEMPS][4], FVM_GraphicsShaderOutputs2 *results,
    float *depths, float extra[FVM_DERIVATIVE_SAMPLES][FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U][4], unsigned int limit)
{
    double values[FVM_DERIVATIVE_SAMPLES][4];
    unsigned int axis = ins->opcode == AGAL_DDX ? 1U : 2U;
    unsigned int lane, i;
    for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
    {
        if (!load_source(&ins->a, 0, inputs + lane, temps[lane], limit, ins->mask, values[lane]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
    {
        double value[4];
        FVM_Result status;
        for (i = 0; i < 4U; ++i)
        {
            value[i] = values[lane | axis][i] - values[lane & ~axis][i];
        }
        status = store_value(ins, temps[lane], results + lane, depths + lane, extra[lane], value);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* EN: Snapshot every TEX coordinate before the first lane samples. Use
 * each lane's adjacent x/y partners in the same aligned quad for the
 * implicit footprint, including dependent coordinates from earlier TEX.
 * RU: Снять координаты TEX до первой выборки. Неявный footprint каждой
 * пробы использует соседей x/y того же квадрата, включая зависимые координаты. */
static FVM_Result quad_lods(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInstruction *ins, const AgalInvocation *inputs, unsigned int limit,
    const FVM_GraphicsSamplerState *states, float temps[FVM_DERIVATIVE_SAMPLES][AGAL_TEMPS][4],
    double *lods)
{
    double coords[FVM_DERIVATIVE_SAMPLES][4];
    const AgalSampler *sampler = plan->samplers + ins->b.reg;
    const FVM_GraphicsSamplerState *state = states + ins->b.reg;
    const unsigned int mask = sampler->faces == FVM_GRAPHICS_TEXTURE_CUBE ? AGAL_XYZ : AGAL_XY;
    unsigned int lane;
    if (state->mip == FVM_GRAPHICS_MIP_NONE)
    {
        return FVM_OK;
    }
    for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
    {
        if (!load_source(&ins->a, 0, inputs + lane, temps[lane], limit, mask, coords[lane]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
    {
        double local[FVM_FRAGMENT_SAMPLES][4];
        FVM_Result status;
        memcpy(local[0], coords[lane], sizeof(local[0]));
        memcpy(local[1], coords[lane ^ 1U], sizeof(local[1]));
        memcpy(local[2], coords[lane ^ 2U], sizeof(local[2]));
        status = fvm_agal_lod(device, sampler, state, ins->b.reg, local, 7U, lods + lane);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_evaluate_quad(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInvocation *inputs, unsigned int center, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4])
{
    float temps[FVM_DERIVATIVE_SAMPLES][AGAL_TEMPS][4];
    FVM_GraphicsShaderOutputs2 results[FVM_DERIVATIVE_SAMPLES];
    float depths[FVM_DERIVATIVE_SAMPLES] = {0.0f, 0.0f, 0.0f, 0.0f};
    float extra[FVM_DERIVATIVE_SAMPLES][FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U][4];
    unsigned int i, lane;
    unsigned int next[FVM_DERIVATIVE_SAMPLES] = {0U, 0U, 0U, 0U};
    const unsigned int limit = AGAL_PLAN_FRAGMENT_CONSTANTS(plan);
    FVM_GraphicsSamplerState states[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS];
    FVM_Result ready;
    if ((plan->writes_depth && !depth_out) || (plan->color_mask > 1U && !extra_out))
    {
        return FVM_UNSUPPORTED;
    }
    ready = fvm_agal_sampler_preflight(device, plan, 1, states);
    if (ready != FVM_OK)
    {
        return ready;
    }
    memset(temps, 0, sizeof(temps));
    memset(results, 0, sizeof(results));
    memset(extra, 0, sizeof(extra));
    for (i = 0; i < plan->count; ++i)
    {
        const AgalInstruction *ins = plan->code + i;
        FVM_Result status;
        double lods[FVM_DERIVATIVE_SAMPLES] = {0.0, 0.0, 0.0, 0.0};
        if (ins->opcode == AGAL_TEX && states[ins->b.reg].mip != FVM_GRAPHICS_MIP_NONE)
        {
            /* EN: Mip is admissible only at a completely converged instruction.
             * RU: Mip допустим только на полностью сошедшейся команде. */
            for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
            {
                if (next[lane] != i)
                {
                    return FVM_ERROR;
                }
            }
            status = quad_lods(device, plan, ins, inputs, limit, states, temps, lods);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (ins->opcode == AGAL_DDX || ins->opcode == AGAL_DDY)
        {
            /* EN: Decoder admits derivatives only after reconvergence.
             * RU: Декодер допускает производные только после слияния ветвей. */
            for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
            {
                if (next[lane] != i)
                {
                    return FVM_ERROR;
                }
                ++next[lane];
            }
            status = derivative(ins, inputs, temps, results, depths, extra, limit);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        else
        {
            for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
            {
                if (next[lane] != i)
                {
                    continue;
                }
                if (ins->opcode >= AGAL_IFE && ins->opcode <= AGAL_EIF)
                {
                    status = flow_next(ins, inputs + lane, temps[lane], limit, next + lane);
                }
                else
                {
                    status = execute(device, plan, ins, inputs + lane, limit, states, temps[lane], lods[lane], results + lane, depths + lane, extra[lane]);
                }
                ++next[lane];
                if (status != FVM_OK)
                {
                    return status;
                }
                if (results[lane].discarded)
                {
                    /* EN: No subsequent cross-lane operation is admissible.
                     * Only the real center can publish a discard.
                     * RU: Последующих межпробных операций нет.
                     * Только реальный центр публикует discard. */
                    next[lane] = plan->count;
                    if (lane == center)
                    {
                        memset(results + center, 0, sizeof(results[center]));
                        results[center].discarded = 1;
                        results[center].struct_size = sizeof(results[center]);
                        *out = results[center];
                        if (depth_out)
                        {
                            *depth_out = 0.0f;
                        }
                        if (extra_out)
                        {
                            memset(extra_out, 0, sizeof(extra[center]));
                        }
                        return FVM_OK;
                    }
                }
            }
        }
    }
    results[center].struct_size = sizeof(results[center]);
    *out = results[center];
    if (depth_out)
    {
        *depth_out = depths[center];
    }
    if (extra_out)
    {
        memcpy(extra_out, extra[center], sizeof(extra[center]));
    }
    return FVM_OK;
}
