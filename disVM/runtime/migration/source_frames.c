/* Copyright (c) 2026 bhgv
 * EN: Validate complete original Dis frame chains and their module identities.
 * RU: Проверить полные цепочки кадров Dis и их экземпляры модулей.
 */
#include "lib9.h"
#include "interp.h"
#include "isa.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "state_source.h"
#include <string.h>


/* EN: Return one logical original instruction index, rejecting native PCs.
 * RU: Вернуть логический индекс исходной инструкции, отклонив нативный PC. */
int dvm_migration_pc_index(const Module *module, const void *pc, uint32_t *index)
{
    uintptr_t begin = (uintptr_t)module->prog;
    uintptr_t address = (uintptr_t)pc;
    if (!module->prog || module->compiled || module->nprog <= 0 ||
        address < begin || (address - begin) % sizeof(Inst) ||
        (address - begin) / sizeof(Inst) >= (size_t)module->nprog)
    {
        return 0;
    }
    *index = (address - begin) / sizeof(Inst);
    return 1;
}


/* EN: Find the exact descriptor in the already verified module table.
 * RU: Найти точный дескриптор в уже проверенной таблице модуля. */
int dvm_migration_type_index(const Module *module, const Type *type, uint32_t *index)
{
    for (int i = 0; i < module->ntype; i++)
    {
        if (module->type[i] == type)
        {
            *index = (uint32_t)i;
            return 1;
        }
    }
    return 0;
}


/* EN: Validate suspended callers and their extent bounds before following data.
 * RU: Проверить приостановленные вызовы и границы сегментов до чтения данных. */
int dvm_migration_capture_frames(Capture *capture)
{
    const REG *r = &capture->target->registers;
    Modlink *link = r->M;
    const uchar *end = r->SP;
    const uchar *allocation = r->TS;
    const uchar *extent = r->EX;
    if (!link || link == H || !link->prog || link->compiled || !link->m ||
        link->m->prog != link->prog || !link->m->migration_image || r->MP != link->MP)
    {
        return 0;
    }
    for (unsigned i = 0; i < DVM_MIGRATION_FRAMES; i++)
    {
        DebugFrame *frame = &capture->frames[i];
        uint32_t pc, ordinal;
        if (!dvm_debug_frame(capture->target, i, frame) || frame->module != link ||
            !frame->module->m->migration_image ||
            !dvm_migration_pc_index(frame->module->m, frame->pc, &pc) ||
            !dvm_migration_type_index(frame->module->m, frame->type, &ordinal) ||
            frame->type->size < NREG * (int)sizeof(WORD) ||
            (uintptr_t)frame->data % sizeof(void *) || (uintptr_t)frame->data > (uintptr_t)end ||
            (uintptr_t)end - (uintptr_t)frame->data != (unsigned)frame->type->size ||
            (uintptr_t)end > (uintptr_t)allocation)
        {
            return 0;
        }
        const Frame *header = (const Frame *)frame->data;
        capture->frame_count++;
        end = frame->data;
        if (!header->t)
        {
            const Stkext *stack = (const Stkext *)extent;
            if (!extent || stack->reg.tos.fu != frame->data || stack->reg.TR != frame->type)
            {
                return 0;
            }
            extent = stack->reg.EX;
            allocation = stack->reg.TS;
            end = stack->reg.SP;
        }
        if (!header->fp)
        {
            return !extent && !end && !header->lr && !header->mr;
        }
        if (header->mr)
        {
            link = header->mr;
        }
    }
    return 0;
}


/* EN/RU: Borrow value fields after the native header. / Заимствовать значения после нативного заголовка. */
SourceRegion dvm_migration_frame_region(const DebugFrame *frame)
{
    return (SourceRegion){frame->data, frame->type, (size_t)frame->type->size, sizeof(Frame)};
}


/* EN/RU: See state_source.h. Limbo emits the ALT guard table in the current frame.
 * См. state_source.h. Limbo размещает таблицу веток ALT в текущем кадре. */
int dvm_migration_source_alt(Capture *capture)
{
    const DebugFrame *frame = &capture->frames[0];
    const Inst *instruction = frame->pc;
    capture->alt_guards = NULL;
    capture->alt_guard_count = 0;
    if (instruction->op != IALT && instruction->op != INBALT)
    {
        return 1;
    }
    WORD offset = instruction->s.ind;
    size_t size = (size_t)frame->type->size;
    size_t header = offsetof(Alt, ac);
    if (USRC(instruction->add) != AFP || offset < (WORD)sizeof(Frame) || offset % sizeof(void *) ||
        (uint64_t)offset > size || size - (size_t)offset < header)
    {
        return 0;
    }
    const unsigned char *table = frame->data + offset;
    size_t limit = (size - (size_t)offset - header) / sizeof(Altc);
    WORD sends, receives;
    memcpy(&sends, table + offsetof(Alt, nsend), sizeof(sends));
    memcpy(&receives, table + offsetof(Alt, nrecv), sizeof(receives));
    if (sends < 0 || receives < 0 || (uint64_t)sends > limit || (uint64_t)receives > limit - (size_t)sends)
    {
        return 0;
    }
    capture->alt_guards = table + header;
    capture->alt_guard_count = (size_t)sends + (size_t)receives;
    return 1;
}
