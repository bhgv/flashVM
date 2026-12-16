/* Copyright (c) 2026 bhgv
 * EN: Resolve live paths in shared cells using one root sample per operation.
 * RU: Разрешать живые пути в общих ячейках, читая корень один раз на операцию.
 */
#include "session_named_members.hpp"
#include "session_named_class.hpp"
#include "session_named_member_data.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/metamethod.h"
#include "flashvm/worker.h"
#include <cstdlib>
#include <cstring>
#include <new>

extern "C"
{
#include "managed_values.h"
#include "wire_wait.h"
}

#define FVM_NAMED_EDIT_ATTEMPTS 8U /* Maximum compare-and-commit attempts for one assignment. */

namespace
{


/* EN: Each view owns one counted path component and traces its parent in the VM.
 * RU: Представление владеет одним компонентом пути и удерживает родителя в VM. */
struct MemberView
{
    FVM_NamedCell &cell;         /* Borrowed through the traced root view. */
    FVM_Object *object;         /* [GC:] Exact view rooted by callbacks. */
    unsigned depth;             /* Number of keys from the cell root. */
    const MemberView *parent;   /* Borrowed parent state, NULL at the cell root. */
    FVM_NamedMemberKey key;     /* Owned last key, unused at the root. */
    bool bound;                 /* Owner of a reference to this exact path. */


    /* EN: Retain the supplied path edge in this view. VM roots are installed separately.
     * RU: Сохранить ребро пути. Корни VM устанавливаются отдельно. */
    MemberView(FVM_NamedCell &owner, FVM_Object *view, const MemberView *prefix,
        const FVM_NamedMemberKey &edge, bool is_bound)
        : cell(owner), object(view), depth(prefix ? prefix->depth + 1 : 0), parent(prefix), key(edge), bound(is_bound)
    {
    }
};


/* EN: Release only the owned path state. Its VM parent has independent lifetime.
 * RU: Освободить только собственное состояние пути. Родитель VM независим. */
void release_view(void *state)
{
    delete static_cast<MemberView *>(state);
}


/* EN: Borrow the path state from a rooted view value, or return NULL.
 * RU: Заимствовать состояние пути из удержанного представления либо вернуть NULL. */
const MemberView *member_view(const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object->resource_kind == FVM_RESOURCE_STYXRPC_CELL_VIEW ?
        static_cast<const MemberView *>(value.object->resource) : NULL;
}


/* EN: Resolve view's bounded own-data path from the borrowed root in out.
 * Each step replaces out only within this operation's sample.
 * RU: Выбрать ограниченный путь view из заимствованного корня в out.
 * На каждом шаге out заменяется только в текущем снимке. */
FVM_Result project(FVM_Context *context, const MemberView &view, FVM_Value *out)
{
    const MemberView *path[STYXRPC_CELL_PATH_KEYS];
    unsigned count = 0;
    for (const MemberView *node = &view; node->parent; node = node->parent)
    {
        path[count++] = node;
    }
    while (count)
    {
        if (!fvm_named_plain_container(*out))
        {
            return fvm_styxrpc_managed_fail(context, "shared member path no longer selects a container");
        }
        FVM_Result result = fvm_named_read_member(context, out->object, path[--count]->key, out);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}

/* [ASINC] [GC:] EN: Sample view's cell once, then resolve its path into out.
 * RU: Один раз прочитать ячейку view и разрешить её путь в out. */
FVM_Result sample_path(FVM_Context *context, const MemberView &view, FVM_Value *out)
{
    FVM_Result status = fvm_named_cell_value(context, view.cell, false, out);
    return status == FVM_OK ? project(context, view, out) : status;
}


/* [GC:] EN: Make a view under parent and key. A null parent selects the cell root.
 * RU: Создать представление члена parent с ключом key. NULL выбирает корень. */
FVM_Result create_view(FVM_Context *context, FVM_NamedCell &cell, FVM_Object *parent,
    const FVM_NamedMemberKey &key, bool bound, bool array, FVM_Value *out);


/* [ASINC] [GC:] EN: Read the current own member named by args[2] into out.
 * state borrows the cell through the metatable's retained holder.
 * RU: Прочитать текущий собственный член args[2] в out. state заимствует
 * ячейку через владельца, удерживаемого метатаблицей. */
FVM_Result get_member(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    if (argc != 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const MemberView &view = *static_cast<MemberView *>(state);
    FVM_NamedMemberKey supplied;
    if (!view.bound && !fvm_named_member_key(args[2], supplied))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_NamedMemberKey &key = view.bound ? view.key : supplied;
    FVM_Result status = sample_path(context, view, out);
    if (status == FVM_OK && !view.bound)
    {
        if (!fvm_named_plain_container(*out))
        {
            return fvm_styxrpc_managed_fail(context, "shared member path no longer selects a container");
        }
        status = fvm_named_read_member(context, out->object, key, out);
    }
    if (status == FVM_OK && fvm_named_plain_container(*out))
    {
        FVM_Object *parent = view.bound ? view.parent->object : view.object;
        return create_view(context, view.cell, parent, key, false, out->object->resource_kind == FVM_RESOURCE_ARRAY, out);
    }
    return status;
}


/* EN: Compare exact issuer and token. Distinct local leases can address one cell.
 * RU: Сравнить точный выдавший конец и жетон. Аренды могут обращаться к одной ячейке. */
bool same_cell(const FVM_NamedCell &left, const FVM_NamedCell &right)
{
    return left.route.client == right.route.client && !std::memcmp(left.token, right.token, STYXRPC_CELL_TOKEN);
}


/* [ASINC] [GC:] EN: Apply one own member assignment from args[2..3] to cell in
 * state. Retry after a confirmed conflict only. Publish undefined on success.
 * RU: Применить присваивание члена из args[2..3] к ячейке state. Повторять
 * только подтверждённый конфликт. При успехе выдать undefined. */
FVM_Result set_member(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *state)
{
    if (argc != 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const MemberView &owner = *static_cast<MemberView *>(state);
    FVM_NamedMemberKey supplied;
    if (!owner.bound && !fvm_named_member_key(args[2], supplied))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_NamedMemberKey &key = owner.bound ? owner.key : supplied;
    const MemberView &view = owner.bound ? *owner.parent : owner;
    FVM_NamedCell &cell = view.cell;
    const MemberView *source = member_view(args[3]);
    fvm_detail::vector<FVM_Value> retained(1);
    retained[0] = args[3];
    FVM_ValueVectorRootScope keep_source(context, retained);
    if (source && !same_cell(source->cell, cell))
    {
        const FVM_Result status = sample_path(context, *source, &retained[0]);
        if (status != FVM_OK)
        {
            return status;
        }
        source = NULL;
    }
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    for (unsigned i = 0; i < FVM_NAMED_EDIT_ATTEMPTS; ++i)
    {
        uint64_t revision;
        unsigned char *frame;
        size_t size;
        StyxRpcIoOutcome outcome = styxrpc_cell_sample_until(cell.route.client, cell.token,
            &revision, &frame, &size, stop, worker);
        if (outcome != STYXRPC_IO_OK)
        {
            return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
                "shared cell read cancelled" : "cannot read shared cell revision");
        }
        FVM_Value candidate;
        FVM_Result status = fvm_named_decode(context, cell.route, frame, size, &candidate);
        free(frame);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_ObjectRootScope keep(context, candidate.type == FVM_VALUE_OBJECT ? candidate.object : NULL);
        FVM_Value target = candidate;
        status = project(context, view, &target);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!fvm_named_plain_container(target))
        {
            return fvm_styxrpc_managed_fail(context, "shared member path no longer selects a container");
        }
        FVM_Value value = retained[0];
        if (source)
        {
            value = candidate;
            status = project(context, *source, &value);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        status = fvm_named_write_member(context, target.object, key, value);
        if (status != FVM_OK)
        {
            return status;
        }
        status = fvm_named_encode(context, cell.route, &candidate, &frame, &size);
        if (status != FVM_OK)
        {
            return status;
        }
        int applied = 0;
        outcome = styxrpc_cell_commit_until(cell.route.client, cell.token, revision, frame, size, &applied, stop, worker);
        free(frame);
        if (outcome != STYXRPC_IO_OK)
        {
            return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_UNCERTAIN ?
                "shared member assignment is uncertain" : outcome == STYXRPC_IO_CANCELLED ?
                "shared member assignment cancelled" : "cannot assign shared member");
        }
        if (applied)
        {
            fvm_value_undefined(out);
            return FVM_OK;
        }
    }
    return fvm_styxrpc_managed_fail(context, "shared member assignment conflicted repeatedly");
}


/* [GC:] EN: Create a view and retain the exact preceding view or cell holder.
 * RU: Создать представление и удержать точное предыдущее представление либо держателя ячейки. */
FVM_Result create_view(FVM_Context *context, FVM_NamedCell &cell, FVM_Object *parent,
    const FVM_NamedMemberKey &key, bool bound, bool array, FVM_Value *out)
{
    const MemberView *prior = parent ? static_cast<const MemberView *>(parent->resource) : NULL;
    if (prior && prior->depth == STYXRPC_CELL_PATH_KEYS)
    {
        return fvm_styxrpc_managed_fail(context, "shared member path is too deep");
    }
    FVM_Object *object = NULL;
    FVM_Result result = fvm_object_create(context, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope keep(context, object);
    MemberView *state = new (std::nothrow) MemberView(cell, object, prior, key, bound);
    if (!state)
    {
        return FVM_OUT_OF_MEMORY;
    }
    object->resource_kind = FVM_RESOURCE_STYXRPC_CELL_VIEW;
    object->resource = state;
    object->release_resource = release_view;
    object->resource_result.type = FVM_VALUE_OBJECT;
    object->resource_result.object = parent ? parent : cell.holder;
    object->resource_result_valid = true;
    FVM_Object *meta = NULL;
    result = fvm_object_create(context, &meta);
    if (result != FVM_OK)
    {
        return result;
    }
    object->metatable = meta;
    result = fvm_meta_register_rooted(context, meta, "__index", get_member, state, object);
    if (result == FVM_OK)
    {
        result = fvm_meta_register_rooted(context, meta, "__newindex", set_member, state, object);
    }
    if (result == FVM_OK && !bound)
    {
        result = fvm_named_view_operations(context, object, array);
    }
    if (result == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return result;
}


/* [GC:] EN: Reuse the cell's traced root view or create it on the first read.
 * RU: Переиспользовать корневое представление ячейки или создать при первом чтении. */
FVM_Result root_view(FVM_Context *context, FVM_NamedCell &cell, bool array, FVM_Value *out)
{
    if (cell.holder->resource_result_valid && array == !cell.holder->resource_result.object->methods.empty())
    {
        *out = cell.holder->resource_result;
        return FVM_OK;
    }
    FVM_Result result = create_view(context, cell, NULL, FVM_NamedMemberKey(), false, array, out);
    if (result == FVM_OK)
    {
        cell.holder->resource_result = *out;
        cell.holder->resource_result_valid = true;
    }
    return result;
}
}


/* [ASINC] [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_cell_frame(FVM_Context *context, const FVM_NamedCell &cell,
    unsigned char **frame, size_t *size)
{
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcIoOutcome outcome = worker ?
        styxrpc_cell_read_until(cell.route.client, cell.token, frame, size, fvm_styxrpc_worker_stopped, worker) :
        styxrpc_cell_get(cell.lease, frame, size);
    if (outcome != STYXRPC_IO_OK)
    {
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "shared cell read cancelled" : "cannot read the shared cell");
    }
    return FVM_OK;
}


/* [ASINC] [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_cell_value(FVM_Context *context, FVM_NamedCell &cell, bool live, FVM_Value *out)
{
    unsigned char *frame;
    size_t size;
    FVM_Result status = fvm_named_cell_frame(context, cell, &frame, &size);
    if (status != FVM_OK)
    {
        return status;
    }
#ifdef STYXRPC_HAS_AUTHORED_GRAPH_CELLS
    if (size && frame[0] == STYXRPC_NAMED_AUTHORED_GRAPH)
    {
        status = fvm_named_class_view(context, frame, size, out);
        free(frame);
        return status;
    }
#endif
    FVM_Value value;
    status = fvm_named_decode(context, cell.route, frame, size, &value);
    free(frame);
    if (status == FVM_OK)
    {
        if (live && fvm_named_plain_container(value))
        {
            return root_view(context, cell, value.object->resource_kind == FVM_RESOURCE_ARRAY, out);
        }
        *out = value;
    }
    return status;
}


/* [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_member_frame(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value &value, unsigned char **bytes, size_t *size)
{
    const MemberView *view = member_view(value);
    if (!view)
    {
        return FVM_NOT_FOUND;
    }
    if (!view->parent)
    {
        return fvm_named_cell_frame(context, view->cell, bytes, size);
    }
    fvm_detail::vector<FVM_Value> sample(1);
    fvm_value_undefined(&sample[0]);
    FVM_ValueVectorRootScope keep(context, sample);
    const FVM_Result status = sample_path(context, *view, &sample[0]);
    return status == FVM_OK ? fvm_named_encode(context, route, &sample[0], bytes, size) : status;
}


/* EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_NamedCell *fvm_named_member_cell(const FVM_Value &value)
{
    const MemberView *view = member_view(value);
    return view ? &view->cell : NULL;
}


/* EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_member_select(FVM_Context *context, const FVM_Value &value, FVM_Value *out)
{
    const MemberView *view = member_view(value);
    return view ? project(context, *view, out) : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_member_ref_select(FVM_Context *context, const FVM_Object &ref, FVM_Value *value)
{
    const MemberView *view = member_view(ref.resource_result);
    if (view->bound)
    {
        return FVM_OK; /* The sampler already selected this exact path. */
    }
    if (!fvm_named_plain_container(*value))
    {
        return FVM_UNSUPPORTED;
    }
    return fvm_named_read_member(context, value->object, fvm_named_member_ref_key(ref), value);
}


/* [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_member_ref_bind(FVM_Context *context, FVM_NamedCell &cell,
    const StyxRpcCellPathKey *keys, size_t count, FVM_Value *out)
{
    if (!keys || !count || count > STYXRPC_CELL_PATH_KEYS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value parent;
    FVM_Result status = root_view(context, cell, false, &parent);
    for (size_t i = 0; status == FVM_OK && i < count; ++i)
    {
        FVM_ObjectRootScope keep(context, parent.object);
        FVM_NamedMemberKey key;
        key.kind = keys[i].kind;
        key.index = keys[i].index;
        if (key.kind != STYXRPC_CELL_PATH_INDEX)
        {
            status = fvm_property_key(reinterpret_cast<const char *>(keys[i].name.bytes), keys[i].name.size, key.name);
        }
        if (status == FVM_OK)
        {
            status = create_view(context, cell, parent.object, key, i + 1 == count, false, &parent);
        }
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep(context, parent.object);
    FVM_Value args[2];
    args[0] = parent;
    status = fvm_value_string(args + 1, "value"); /* Internal binding site; the view keeps the actual key. */
    return status == FVM_OK ? fvm_capture_variable_ref(context, NULL, 2, args, out, NULL) : status;
}


/* [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_member_ref_frame(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Object &ref, unsigned char **frame, size_t *size)
{
    const MemberView *view = member_view(ref.resource_result);
    if (!view)
    {
        return FVM_NOT_FOUND;
    }
    size_t count = view->depth + !view->bound;
    if (count > STYXRPC_CELL_PATH_KEYS || view->cell.route.client != route.client)
    {
        return fvm_styxrpc_managed_fail(context, "shared reference path too deep or on another session");
    }
    StyxRpcCellPathKey keys[STYXRPC_CELL_PATH_KEYS];
    FVM_NamedMemberKey terminal;
    if (!view->bound)
    {
        terminal = fvm_named_member_ref_key(ref);
        keys[count - 1] = fvm_named_member_wire_key(terminal);
    }
    for (const MemberView *node = view; node->parent; node = node->parent)
    {
        keys[node->depth - 1] = fvm_named_member_wire_key(node->key);
    }
    return fvm_named_path_frame(view->cell.token, keys, count, frame, size);
}
