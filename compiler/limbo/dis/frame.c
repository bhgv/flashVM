/* Copyright (c) 2026 bhgv
 * EN: Reuse typed frame slots with fixed collector maps across lexical lifetimes.
 * RU: Переиспользование ячеек кадра с неизменной картой GC в пределах областей жизни. */
#include "internal.h"


/* EN: Allocate a slot for type in the current frame and update its GC map.
 * RU: Выделить ячейку указанного типа в кадре и обновить карту GC. */
Value temporary(Compiler *c, const Type *type, Site site)
{
    unsigned offset;
    unsigned index;
    FrameSlot *slot;
    Function *fn = c->current;
    if (type && !type->size)
    {
        compiler_error(c, site, "type has no complete value layout");
    }
    if (!type || !fn || c->error[0])
    {
        return (Value){0};
    }
    for (index = 0; index < c->frame_count; index++)
    {
        slot = &c->frame_slots[index];
        if (!slot->generation && slot->value.type == type)
        {
            slot->generation = ++c->frame_generation;
            return slot->value;
        }
    }
    offset = align_to(fn->extent, CELL);
    if (offset > FRAME_LIMIT || type->size > FRAME_LIMIT - offset)
    {
        compiler_error(c, site, "native frame exceeds %u bytes", FRAME_LIMIT);
        return (Value){0};
    }
    fn->extent = offset + type->size;
    map_type(fn->roots, type, offset);
    slot = &c->frame_slots[c->frame_count++];
    *slot = (FrameSlot){.value = {type, FP, (int)offset, 0}, .generation = ++c->frame_generation};
    return slot->value;
}


/* EN: Keep an allocated slot out of the expression temporary pool until scope exit.
 * RU: Удержать выделенную ячейку вне пула временных до выхода из области видимости. */
void name_frame_slot(Compiler *c, Value value)
{
    /* A declaration binds the slot immediately after allocation, including reused slots. */
    unsigned index;
    for (index = 0; index < c->frame_count; index++)
    {
        FrameSlot *slot = &c->frame_slots[index];
        if (slot->value.offset == value.offset)
        {
            slot->named = 1;
            return;
        }
    }
}


/* EN: Return a retired lexical slot to the pool after its last reachable use.
 * RU: Вернуть лексическую ячейку в пул после последнего достижимого использования. */
void retire_frame_slot(Compiler *c, Value value)
{
    unsigned index;
    for (index = 0; index < c->frame_count; index++)
    {
        FrameSlot *slot = &c->frame_slots[index];
        if (slot->value.offset == value.offset)
        {
            slot->named = 0;
            slot->generation = 0;
            return;
        }
    }
}


/* EN: Clear an expression's managed cells on the current runtime path.
 * RU: Очистить ссылочные ячейки выражения на текущей ветви исполнения. */
void clear_temporaries(Compiler *c, Site site, unsigned from, unsigned through)
{
    unsigned index;
    for (index = 0; index < c->frame_count && !c->error[0]; index++)
    {
        const FrameSlot *slot = &c->frame_slots[index];
        if (slot->generation > from && slot->generation <= through && !slot->named)
        {
            release_value(c, site, slot->value);
        }
    }
}


/* EN: Make temporaries reusable once all outgoing paths have released their references.
 * RU: Сделать временные ячейки доступными после освобождения ссылок на всех выходах. */
static void retire_range(Compiler *c, unsigned from, unsigned through)
{
    unsigned index;
    for (index = 0; index < c->frame_count; index++)
    {
        FrameSlot *slot = &c->frame_slots[index];
        if (slot->generation > from && slot->generation <= through && !slot->named)
        {
            slot->generation = 0;
        }
    }
}


/* EN: Retire every temporary of a completed expression.
 * RU: Освободить все временные ячейки завершённого выражения. */
void retire_temporaries(Compiler *c, unsigned from)
{
    retire_range(c, from, c->frame_generation);
}


/* EN: Release a window of allocations while keeping newer captured values.
 * RU: Освободить диапазон выделений, сохранив более новые захваченные значения. */
void release_temporary_range(Compiler *c, Site site, unsigned from, unsigned through)
{
    clear_temporaries(c, site, from, through);
    retire_range(c, from, through);
}


/* EN: End one straight-line temporary lifetime in both the generated code and the pool.
 * RU: Завершить жизнь временных ячеек на прямой ветви и в пуле компилятора. */
void release_temporaries(Compiler *c, Site site, unsigned from)
{
    release_temporary_range(c, site, from, c->frame_generation);
}
