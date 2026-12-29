/* Copyright (c) 2026 bhgv
 * EN: Forward jump in one finite scalar invocation, included after load_source.
 * RU: Переход вперёд для одного конечного скалярного вызова после load_source.
 */
static FVM_Result flow_next(const AgalInstruction *ins,
    const FVM_GraphicsShaderInputs *inputs, float temps[AGAL_TEMPS][4],
    const float (*bank)[4], unsigned int limit, unsigned int *index)
{
    double a[4], b[4];
    int take;
    if (ins->opcode == AGAL_EIF)
    {
        return FVM_OK;
    }
    if (ins->opcode == AGAL_ELS)
    {
        *index = ins->target - 1U;
        return FVM_OK;
    }
    if (!load_source(&ins->a, 0, inputs, temps, bank, limit, 1U, a) ||
        !load_source(&ins->b, 0, inputs, temps, bank, limit, 1U, b))
    {
        return FVM_INVALID_ARGUMENT;
    }
    switch (ins->opcode)
    {
    case AGAL_IFE: take = a[0] == b[0]; break;
    case AGAL_INE: take = a[0] != b[0]; break;
    case AGAL_IFG: take = a[0] >= b[0]; break;
    default: take = a[0] < b[0]; break;
    }
    if (!take)
    {
        *index = ins->target - 1U;
    }
    return FVM_OK;
}
