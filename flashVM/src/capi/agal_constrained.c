/* Copyright (c) 2026 bhgv
 * EN: Conservative AGAL1 constrained profile validation on decoded plans.
 * RU: Консервативная проверка ограниченного профиля AGAL1 по декодированному плану.
 */
#include "agal_private.h"

#define AGAL_CONSTRAINED_ALU 64U /* Per-stage logical ALU budget / Логический предел ALU стадии. */
#define AGAL_CONSTRAINED_READS 4U /* Conservative sample cap / Консервативный предел выборок. */


/* EN: Charge matrix expansion and compare lowering, not a physical GPU
 * instruction count. Input opcode is already validated by the decoder.
 * RU: Учесть развёртку матриц и сравнений, не физические инструкции GPU.
 * Код операции уже проверен декодером. */
static unsigned int alu_cost(unsigned int opcode)
{
    switch (opcode)
    {
    case AGAL_M33:
    case AGAL_M34:
        return 3U;
    case AGAL_M44:
        return 4U;
    case AGAL_SGE:
    case AGAL_SLT:
    case AGAL_SEQ:
    case AGAL_SNE:
        return 3U;
    default:
        return 1U;
    }
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_constrained_plan(const AgalPlan *plan)
{
    unsigned int alu = 0;
    unsigned int reads = 0;
    unsigned int i;
    if (plan->version != AGAL_VERSION)
    {
        return FVM_UNSUPPORTED;
    }
    for (i = 0; i < plan->count; ++i)
    {
        const AgalInstruction *ins = &plan->code[i];
        if (ins->opcode == AGAL_TEX)
        {
            ++reads;
        }
        else
        {
            alu += alu_cost(ins->opcode);
        }
        if (alu > AGAL_CONSTRAINED_ALU || reads > AGAL_CONSTRAINED_READS)
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}
