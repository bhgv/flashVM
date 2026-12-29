/* Copyright (c) 2026 bhgv
 * EN: Final structural and output checks for a decoded stage.
 * RU: Заключительные проверки структуры и выходов декодированной стадии.
 */


/* EN: Check complete output coverage on every path and conservative
 * neighbor dependencies after KIL. The decoder owns the plan.
 * RU: Проверить полные выходы каждого пути и зависимости соседей после
 * KIL. План принадлежит декодеру. */
static FVM_Result finish_plan(const AgalPlan *plan, unsigned int depth, unsigned long output)
{
    unsigned long required = AGAL_ALL;
    unsigned int color;
    for (color = 1U; color < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++color)
    {
        if (plan->color_mask & (1U << color))
        {
            required |= (unsigned long)AGAL_ALL << (4U * color);
        }
    }
    if (plan->flow)
    {
        unsigned int slot;
        for (slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
        {
            if ((plan->unsafe_flow_mips & (1U << slot)) &&
                plan->samplers[slot].mip != FVM_GRAPHICS_MIP_NONE)
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    if (plan->derivatives)
    {
        unsigned int i;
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
    return !depth && output == (required | (plan->writes_depth ? AGAL_DEPTH_WRITTEN : 0UL)) ? FVM_OK : FVM_INVALID_ARGUMENT;
}
