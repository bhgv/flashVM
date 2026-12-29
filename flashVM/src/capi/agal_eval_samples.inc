/* Copyright (c) 2026 bhgv
 * EN: Center and optional neighbor execution with transactional outputs.
 * RU: Исполнение центра и соседей с транзакционными выходами.
 */

/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_evaluate_samples(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInvocation *inputs, unsigned int bank_count,
    unsigned int valid, int bound, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4])
{
    FVM_GraphicsShaderOutputs2 results[FVM_FRAGMENT_SAMPLES];
    float depths[FVM_FRAGMENT_SAMPLES] = {0.0f, 0.0f, 0.0f};
    float extra[FVM_FRAGMENT_SAMPLES][FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U][4];
    float temps[FVM_FRAGMENT_SAMPLES][AGAL_TEMPS][4];
    unsigned int i;
    unsigned int lane;
    unsigned int limit = plan->stage ? AGAL_PLAN_FRAGMENT_CONSTANTS(plan) : AGAL_PLAN_VERTEX_CONSTANTS(plan);
    FVM_GraphicsSamplerState states[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS];
    FVM_Result status;
    if (plan->derivatives || (plan->writes_depth && !depth_out) || (plan->color_mask > 1U && !extra_out))
    {
        return FVM_UNSUPPORTED;
    }
    status = fvm_agal_sampler_preflight(device, plan, bound, states);
    if (status != FVM_OK)
    {
        return status;
    }
    if (limit > bank_count)
    {
        limit = bank_count;
    }
    /* EN: Raster flow with effective mip uses the separate aligned quad path.
     * Explicit invocations use LOD zero plus bias; non-mip flow needs no helpers.
     * RU: Растровое ветвление с эффективным mip использует квадрат проб.
     * Явный вызов использует LOD 0 плюс bias; без mip соседи не нужны. */
    if (plan->flow)
    {
        valid = FVM_FRAGMENT_CENTER;
    }
    memset(temps, 0, sizeof(temps));
    memset(results, 0, sizeof(results));
    memset(extra, 0, sizeof(extra));
    results[0].struct_size = sizeof(results[0]);
    for (i = 0; i < plan->count; ++i)
    {
        const AgalInstruction *ins = plan->code + i;
        double lod = 0.0;
        if (ins->opcode >= AGAL_IFE && ins->opcode <= AGAL_EIF)
        {
            status = flow_next(ins, inputs, temps[0], limit, &i);
            if (status != FVM_OK)
            {
                return status;
            }
            continue;
        }
        if (ins->opcode == AGAL_TEX && valid != FVM_FRAGMENT_CENTER)
        {
            status = texture_lod(device, plan, ins, inputs, limit, states, temps, &valid, &lod);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        status = execute(device, plan, ins, inputs, limit, states, temps[0], lod, results, depths, extra[0]);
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
                status = execute(device, plan, ins, inputs + lane, limit, states, temps[lane], lod, results + lane, depths + lane, extra[lane]);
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
    if (depth_out)
    {
        *depth_out = results[0].discarded ? 0.0f : depths[0];
    }
    if (extra_out)
    {
        if (results[0].discarded)
        {
            memset(extra[0], 0, sizeof(extra[0]));
        }
        memcpy(extra_out, extra[0], sizeof(extra[0]));
    }
    return FVM_OK;
}
