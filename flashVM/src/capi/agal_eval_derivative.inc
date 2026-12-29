/* Copyright (c) 2026 bhgv
 * EN: Aligned screen quad evaluation; included after execute.
 * RU: Исполнение экранного квадрата; подключается после execute.
 */


/* EN: Snapshot every swizzled operand before any writes, including aliases.
 * RU: Снять все операнды до записи, в том числе при совпадении регистров. */
static FVM_Result derivative(const AgalInstruction *ins, const AgalInvocation *inputs,
    float temps[FVM_DERIVATIVE_SAMPLES][AGAL_TEMPS][4], FVM_GraphicsShaderOutputs2 *results,
    unsigned int limit)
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
        status = store_value(ins, temps[lane], results + lane, value);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_evaluate_quad(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInvocation *inputs, unsigned int center, FVM_GraphicsShaderOutputs2 *out)
{
    float temps[FVM_DERIVATIVE_SAMPLES][AGAL_TEMPS][4];
    FVM_GraphicsShaderOutputs2 results[FVM_DERIVATIVE_SAMPLES];
    unsigned int i, lane;
    const unsigned int limit = AGAL_PLAN_FRAGMENT_CONSTANTS(plan);
    FVM_GraphicsSamplerState states[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS];
    FVM_Result ready = fvm_agal_sampler_preflight(device, plan, 1, states);
    if (ready != FVM_OK)
    {
        return ready;
    }
    memset(temps, 0, sizeof(temps));
    memset(results, 0, sizeof(results));
    for (i = 0; i < plan->count; ++i)
    {
        const AgalInstruction *ins = plan->code + i;
        FVM_Result status;
        if (ins->opcode == AGAL_DDX || ins->opcode == AGAL_DDY)
        {
            status = derivative(ins, inputs, temps, results, limit);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        else
        {
            for (lane = 0; lane < FVM_DERIVATIVE_SAMPLES; ++lane)
            {
                status = execute(device, plan, ins, inputs + lane, limit, states, temps[lane], 0.0, results + lane);
                if (status != FVM_OK)
                {
                    return status;
                }
            }
        }
    }
    results[center].struct_size = sizeof(results[center]);
    *out = results[center];
    return FVM_OK;
}
