/* Copyright (c) 2026 bhgv
 * EN: Project typed Limbo list nodes through their actual payload descriptor and tail.
 * RU: Показывать узлы списков Limbo по фактическому дескриптору данных и хвосту.
 */

static Type unmapped_list_head; /* Nil list payload descriptors carry no pointers. */


/* [GC:] EN: Check the borrowed list header and return its guarded payload layout and extent.
 * RU: Проверить заголовок заимствованного списка и вернуть раскладку и границы данных. */
static int list_payload(DebugCensus *census, List *list, size_t extent, Type **native, size_t *room)
{
    const size_t head = offsetof(List, data);
    Type *type;
    if (extent < head || !copy_scalar(census, &type, &list->t, sizeof(type)))
    {
        return 0;
    }
    *room = extent - head;
    if (type)
    {
        if (type == H || type->size < 0 || (size_t)type->size > *room || type->np < 0 ||
            (size_t)type->np > (*room + 8 * sizeof(void *) - 1) / (8 * sizeof(void *)))
        {
            census->flags |= 8;
            return 0;
        }
        *room = (size_t)type->size;
    }
    *native = type ? type : &unmapped_list_head;
    return 1;
}


/* [GC:] EN: Capture the declared head and link its typed tail without recursively following it.
 * RU: Снять объявленную голову и связать типизированный хвост без рекурсивного обхода. */
static int typed_list(DebugCensus *census, List *list, size_t extent, const SblType *layout,
                      const SblType *element)
{
    Type *native;
    size_t room;
    if (!list_payload(census, list, extent, &native, &room) ||
        !project(census, native, (uchar *)list->data, 0, room, "head", element, 0))
    {
        return 0;
    }
    Watch *watch = census->client;
    watch->label = "tail";
    watch->reference = layout;
    int ok = dvm_debug_census_field(census, &list->tail, 0);
    watch->label = NULL;
    watch->reference = NULL;
    return ok;
}
