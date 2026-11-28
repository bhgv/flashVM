/* Copyright (c) 2026 bhgv
 * EN: Apply the canonical Dis sparse graph fields to rooted native Array slots.
 * RU: Применение канонических разреженных полей графа Dis к слотам Array.
 */
#include "graph_refs.h"
#include "hybrid.h"
#include "managed_values.h"
#include "flashvm/execution.h"
#include <stdlib.h>

typedef struct GraphLanes
{
    unsigned mask;      /* Sparse mask in flattened schema order. */
    unsigned lane;      /* Next original field lane, including unchanged lanes. */
    FVM_SRecord children; /* Unconsumed wire values of the selected lanes. */
    FVM_StyxRefs *refs;   /* Borrowed graph identity and named layout map. */
} GraphLanes;


/* [GC:] EN: Encode the current table snapshot or all direct fields of one original.
 * RU: Закодировать текущий снимок таблицы или все прямые поля исходного объекта. */
static int encode_definition(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    FVM_StyxRef *ref, unsigned char *bytes, size_t capacity, size_t *used)
{
    char fields[STYXRPC_MANAGED_SHAPE];
    FVM_Value current[FVM_STYXRPC_REF_FIELDS];
    unsigned field;
    if (ref->type[0] == 'h')
    {
        StyxRpcHybrid *table = fvm_styxrpc_hybrid_lookup(context, ref->object);
        return styxrpc_hybrid_snapshot(table, bytes, capacity, used);
    }
    if (!fvm_styxrpc_ref_fields(ref->type, 1, fields) ||
        !(ref->names[0] ? fvm_styxrpc_named_snapshot(context, ref->object, ref->names, ref->count, current) :
            fvm_styxrpc_ref_snapshot(context, ref->object, ref->count, current)))
    {
        return 0;
    }
    for (field = 0; field < ref->count; ++field)
    {
        if (fvm_gc_roots_add(roots, current + field) != FVM_OK)
        {
            return 0;
        }
    }
    return fvm_styxrpc_values_encode_at(context, roots, refs, fields, ref->position + 1U,
        current, ref->count, bytes, capacity, used);
}


/* [GC:] EN: Encode changed fields with the same identity table as the result.
 * RU: Кодировать изменённые поля с той же таблицей идентификаторов, что и результат. */
int fvm_styxrpc_graph_updates(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const StyxRpcSchema *schema, const FVM_SRecord *arguments, unsigned originals,
    unsigned char *bytes, size_t capacity, size_t *used)
{
    unsigned char *buffer;
    unsigned i;
    size_t written = 0;
    int ok;
    *used = 0;
    if (!originals)
    {
        return 1;
    }
    buffer = malloc(2U * STYXRPC_MANAGED_LIMIT);
    ok = buffer != NULL;
    for (i = 0; ok && i < originals; ++i)
    {
        FVM_StyxRef *ref = refs->definitions + i;
        FVM_SRecord after = ref->record;
        size_t size, extent;
        buffer[0] = (unsigned char)i;
        ok = encode_definition(context, roots, refs, ref, buffer + 1,
            STYXRPC_MANAGED_LIMIT - 1, &size);
        if (ok)
        {
            after.payload = buffer;
            after.size = size + 1;
            ok = styxrpc_graph_diff(schema, arguments, i, ref->type, &ref->record, &after,
                buffer + STYXRPC_MANAGED_LIMIT, STYXRPC_MANAGED_LIMIT, bytes + written,
                capacity - written, &extent);
            if (ok)
            {
                written += extent;
            }
        }
    }
    free(buffer);
    *used = written;
    return ok;
}


/* [GC:] EN: Rebuild only the tuple path to a changed lane; preserve other value identities.
 * RU: Пересобрать только путь к изменённому полю кортежа, сохраняя остальные значения. */
static int apply_lane(FVM_Context *context, FVM_GCRootScope *roots, const char *type, unsigned position,
    const FVM_Value *before, GraphLanes *lanes, FVM_Value *after, int *changed)
{
    const char *child;
    unsigned count, i;
    FVM_Value fields[FVM_STYXRPC_REF_FIELDS];
    FVM_Value updated[FVM_STYXRPC_REF_FIELDS];
    int any = 0;
    *after = *before;
    *changed = 0;
    if (*type != '(')
    {
        if (lanes->lane >= FVM_STYXRPC_REF_FIELDS)
        {
            return 0;
        }
        if (lanes->mask & (1U << lanes->lane))
        {
            if (!fvm_styxrpc_value_decode_at(context, roots, lanes->refs, type, position,
                &lanes->children, after))
            {
                return 0;
            }
            *changed = 1;
        }
        ++lanes->lane;
        return 1;
    }
    count = 0;
    for (child = type + 1; *child != ')'; child = fvm_styxrpc_type_end(child))
    {
        if (++count > FVM_STYXRPC_REF_FIELDS)
        {
            return 0;
        }
    }
    if (before->type != FVM_VALUE_OBJECT || !fvm_styxrpc_ref_snapshot(context, before->object, count, fields))
    {
        return 0;
    }
    child = type + 1;
    for (i = 0; i < count; ++i, child = fvm_styxrpc_type_end(child))
    {
        int selected;
        if (!apply_lane(context, roots, child, position + (unsigned)(child - type),
            fields + i, lanes, updated + i, &selected))
        {
            return 0;
        }
        any |= selected;
    }
    *changed = any;
    return !any || (fvm_exec_literal_array(context, count, updated, after) == FVM_OK &&
        fvm_gc_roots_add(roots, after) == FVM_OK);
}


/* [GC:] EN: Decode sparse leaves, then stage complete local direct fields.
 * RU: Декодировать разреженные поля и подготовить непосредственные слоты AS. */
static int stage_ref(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    FVM_StyxRef *ref, const FVM_SRecord *record)
{
    StyxRpcGraphFields fields;
    GraphLanes lanes = {0};
    const char *type = ref->type + 2;
    unsigned i;
    if (!styxrpc_graph_update_fields(ref->type, record, &fields))
    {
        return 0;
    }
    lanes.mask = fields.mask;
    lanes.children = fields.children;
    lanes.refs = refs;
    for (i = 0; i < ref->count; ++i, type = fvm_styxrpc_type_end(type))
    {
        int changed;
        unsigned position = ref->position + (unsigned)(type - ref->type);
        if (!apply_lane(context, roots, type, position, ref->original + i, &lanes,
            ref->updated + i, &changed))
        {
            return 0;
        }
        if (changed)
        {
            ref->changed |= 1U << i;
        }
    }
    return !lanes.children.size;
}


/* EN: Stage a table patch over the current contents so unmentioned keys stay local.
 * RU: Подготовить патч по текущему содержимому, сохранив остальные локальные ключи. */
static int stage_table(FVM_Context *context, FVM_StyxRef *ref, const FVM_SRecord *update)
{
    StyxRpcHybrid *table = fvm_styxrpc_hybrid_lookup(context, ref->object);
    if (!table || update->size <= 1)
    {
        return 0;
    }
    ref->table_stage = styxrpc_hybrid_stage(table, update->payload + 1, update->size - 1);
    return ref->table_stage != NULL;
}


/* [GC:] EN/RU: See graph_refs.h. / См. graph_refs.h. */
int fvm_styxrpc_graph_stage(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const StyxRpcSchema *schema, const FVM_SRecord *arguments, unsigned originals,
    const FVM_SRecord *updates)
{
    size_t offset = 0;
    refs->originals = originals;
    while (offset < updates->size)
    {
        FVM_SRecord record;
        FVM_StyxRef *ref;
        size_t used, index;
        if (fvm_srecord_read(updates->payload + offset, updates->size - offset, STYXRPC_MANAGED_LIMIT,
                &record, &used) != FVM_S_OK ||
            !styxrpc_graph_update_index(schema, arguments, &record, originals, &index))
        {
            return 0;
        }
        ref = refs->definitions + index;
        if (ref->type[0] == 'h' ? !stage_table(context, ref, &record) :
            !stage_ref(context, roots, refs, ref, &record))
        {
            return 0;
        }
        offset += used;
    }
    return 1;
}
