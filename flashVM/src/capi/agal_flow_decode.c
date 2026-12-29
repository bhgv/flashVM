/* Copyright (c) 2026 bhgv
 * EN: Structured forward-only control flow validation, with path intersection.
 * RU: Проверка структурных переходов вперёд с пересечением путей.
 */
#include "agal_flow_decode.h"
#include <string.h>

/* EN: Exchange saved and current lane masks without allocating a new frame.
 * RU: Обмен сохранённых и текущих масок без нового кадра. */
static void exchange(unsigned char *saved, unsigned char *current, unsigned int count)
{
    unsigned int i;
    for (i = 0; i < count; ++i)
    {
        unsigned char old = saved[i];
        saved[i] = current[i];
        current[i] = old;
    }
}

/* EN: Keep only lanes initialized on both possible incoming paths.
 * RU: Оставить только компоненты, записанные на обоих входящих путях. */
static void intersect(const unsigned char *saved, unsigned char *current, unsigned int count)
{
    unsigned int i;
    for (i = 0; i < count; ++i)
    {
        current[i] &= saved[i];
    }
}

/* EN/RU: Contract/Договор — agal_flow_decode.h. */
FVM_Result fvm_agal_flow_step(AgalFlowCheck *check, AgalPlan *plan,
    unsigned int index, unsigned char *temps, unsigned long *output)
{
    AgalFlowFrame *frame;
    unsigned int op = plan->code[index].opcode;
    if (op == AGAL_KIL)
    {
        check->killed = 1;
    }
    if (op == AGAL_TEX && (check->depth || check->killed))
    {
        /* EN: A mip lookup needs all four lanes at the instruction; record
         * every slot that cannot guarantee this. Effective state may change.
         * RU: Mip требует четыре пробы на команде; отметить все слоты без
         * такой гарантии. Эффективное состояние может измениться. */
        plan->unsafe_flow_mips |= 1U << plan->code[index].b.reg;
    }
    if (op < AGAL_IFE || op > AGAL_EIF)
    {
        return FVM_OK;
    }
    plan->flow = 1U;
    if (op <= AGAL_IFL)
    {
        if (check->depth == AGAL_FLOW_MAX_DEPTH)
        {
            return FVM_UNSUPPORTED;
        }
        frame = check->frames + check->depth++;
        memcpy(frame->temps, temps, sizeof(frame->temps));
        memcpy(frame->writes, plan->writes, sizeof(frame->writes));
        frame->output = *output;
        frame->branch = index;
        frame->has_else = 0;
        return FVM_OK;
    }
    if (!check->depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
    frame = check->frames + check->depth - 1U;
    if (op == AGAL_ELS)
    {
        unsigned long saved = frame->output;
        if (frame->has_else)
        {
            return FVM_INVALID_ARGUMENT;
        }
        exchange(frame->temps, temps, sizeof(frame->temps));
        exchange(frame->writes, plan->writes, sizeof(frame->writes));
        frame->output = *output;
        *output = saved;
        plan->code[frame->branch].target = (unsigned short)(index + 1U);
        frame->branch = index;
        frame->has_else = 1;
    }
    else
    {
        intersect(frame->temps, temps, sizeof(frame->temps));
        intersect(frame->writes, plan->writes, sizeof(frame->writes));
        *output &= frame->output;
        plan->code[frame->branch].target = (unsigned short)(index + 1U);
        --check->depth;
    }
    return FVM_OK;
}
