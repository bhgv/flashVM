/* Copyright (c) 2026 bhgv
 * EN: Create dedicated destination extents and rebuild local and cross-module caller links.
 * RU: Построить сегменты получателя и восстановить локальные и межмодульные вызовы.
 */
#include "lib9.h"
#include "interp.h"
#include "isa.h"
#include "heap_counts.h"
#include "state_restore.h"
#include <stdlib.h>


/* EN: Resolve the module, PC and descriptor behind a received frame.
 * RU: Разрешить модуль, PC и дескриптор входного кадра. */
static Modlink *frame_link(MigrationRestore *state, RestoreFrame *frame)
{
    if (!state->graph)
    {
        return state->link;
    }
    RestoreObject *object = &state->objects[frame->instance];
    if (object->kind != MigrationModuleLink || !object->value || object->value == H)
    {
        return NULL;
    }
    Modlink *link = object->value;
    if (frame->pc >= (uint32_t)link->m->nprog || frame->ordinal >= (uint32_t)link->m->ntype ||
        !(frame->type = link->m->type[frame->ordinal]) || frame->type->size < NREG * (int)sizeof(WORD) ||
        frame->region.size != (uint32_t)frame->type->size ||
        (frame->type->np && (frame->type->map[0] & 0xf8)))
    {
        return NULL;
    }
    return link;
}


/* EN/RU: See state_restore.h. / См. state_restore.h. */
int dvm_migration_allocate_stack(MigrationRestore *state, RestoreResident *resident)
{
    REG *r = &resident->registers;
    for (unsigned i = 0; i < resident->frame_count; i++)
    {
        RestoreFrame *saved = &resident->frames[i];
        Modlink *link = frame_link(state, saved);
        if (!link || (i && !saved->switched && link != r->M))
        {
            return 0;
        }
        size_t header = offsetof(Stkext, reg.tos.fu);
        Stkext *extent = calloc(1, header + saved->region.size);
        if (!extent)
        {
            return 0;
        }
        extent->reg.TR = saved->type;
        extent->reg.EX = r->EX;
        extent->reg.SP = r->SP;
        extent->reg.TS = r->TS;
        Frame *frame = extent->reg.tos.fr;
        frame->fp = r->FP;
        frame->lr = r->PC;
        if (saved->switched)
        {
            frame->mr = r->M;
            Heap *heap = D2H(frame->mr);
            dvm_runtime_heap_retain(&heap->ref);
            Setmark(heap);
        }
        initmem(saved->type, frame);
        r->FP = (uchar *)frame;
        r->SP = r->FP + saved->region.size;
        r->TS = r->SP;
        r->EX = extent->stack;
        r->PC = link->m->prog + saved->pc;
        r->M = link;
        r->MP = link->MP;
        saved->region.data = r->FP;
        saved->region.type = saved->type;
        saved->region.start = sizeof(*frame);
    }
    if (resident->wait_rank && r->PC->op != IALT && r->PC->op != IRECV && r->PC->op != ISEND)
    {
        return 0;
    }
    if (state->graph)
    {
        if (resident->xpc != UINT32_MAX)
        {
            if (resident->xpc >= (uint32_t)r->M->m->nprog)
            {
                return 0;
            }
            r->xpc = r->M->m->prog + resident->xpc;
        }
    }
    return 1;
}


/* EN/RU: Remove any private saved module references before freeing the stack.
 * Удалить приватные сохранённые ссылки модулей перед освобождением стека. */
void dvm_migration_free_stack(RestoreResident *resident)
{
    uchar *extent = resident->registers.EX;
    while (extent)
    {
        Stkext *stack = (Stkext *)extent;
        extent = stack->reg.EX;
        Frame *frame = stack->reg.tos.fr;
        if (frame->mr)
        {
            destroy(frame->mr);
        }
        free(stack);
    }
}
