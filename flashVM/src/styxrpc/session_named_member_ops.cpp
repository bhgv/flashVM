/* Copyright (c) 2026 bhgv
 * [ASINC] [GC:] EN: Apply ordinary container operations to one sampled shared cell revision.
 * RU: Выполнять операции контейнера над одним снимком ревизии общей ячейки.
 */
#include "session_named_members.hpp"
#include "session_named_member_data.hpp"
#include "../avm1/handlers/support.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/styxrpc_view_hooks.h"
#include "../standard/base_state.hpp"
#include "flashvm/metamethod.h"
#include "flashvm/property.h"
#include "flashvm/worker.h"
#include <cstdlib>

extern "C"
{
#include "managed_values.h"
#include "wire_wait.h"
}

namespace
{
struct Edit
{
    FVM_NamedCell *cell; /* Borrowed through the rooted view. */
    FVM_Worker *worker; /* Optional cancellation source in the current task. */
    uint64_t revision;  /* Revision of the exact decoded root. */
    FVM_Value target;   /* [GC:] Target still reachable from that root. */
};

struct Method
{
    const char *name; /* Standard Array method implemented by FlashVM. */
    bool changes;     /* Commit the staged Array when the local call succeeds. */
};

Method methods[] = {
    {"push", true}, {"pop", true}, {"shift", true}, {"unshift", true}, {"reverse", true},
    {"splice", true}, {"sort", true}, {"sortOn", true}, {"slice", false}, {"concat", false},
    {"join", false}, {"toString", false}, {"toLocaleString", false}
}; /* Borrowed immutable descriptions used by the view callbacks. */


/* [GC:] EN: Resolve the saved typed path in one rooted sample. For mutating
 * operations capture its revision atomically with root to support one whole commit.
 * RU: Разрешить сохранённый путь в одном удерживаемом снимке. Для записи
 * получить ревизию вместе с root для единственного цельного подтверждения. */
FVM_Result sample(FVM_Context *context, const FVM_Value &view, bool writing, FVM_Value &root, Edit &edit)
{
    edit.cell = fvm_named_member_cell(view);
    if (!edit.cell)
    {
        return FVM_INVALID_ARGUMENT;
    }
    edit.worker = NULL;
    fvm_worker_current(context, &edit.worker);
    FVM_Result status;
    if (writing)
    {
        unsigned char *bytes;
        size_t size;
        StyxRpcIoOutcome outcome = styxrpc_cell_sample_until(edit.cell->route.client, edit.cell->token,
            &edit.revision, &bytes, &size, edit.worker ? fvm_styxrpc_worker_stopped : NULL, edit.worker);
        if (outcome != STYXRPC_IO_OK)
        {
            return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
                "shared container operation cancelled" : "cannot sample shared container revision");
        }
        status = fvm_named_decode(context, edit.cell->route, bytes, size, &root);
        free(bytes);
    }
    else
    {
        status = fvm_named_cell_value(context, *edit.cell, false, &root);
    }
    if (status == FVM_OK)
    {
        edit.target = root;
        status = fvm_named_member_select(context, view, &edit.target);
    }
    if (status == FVM_OK && !fvm_named_plain_container(edit.target))
    {
        return fvm_styxrpc_managed_fail(context, "shared path no longer selects an own-data container");
    }
    return status;
}


/* EN: Replace the shared root at its acquired revision. Never run the operation again.
 * RU: Заменить общий корень по полученной ревизии. Не повторять саму операцию. */
FVM_Result commit(FVM_Context *context, const Edit &edit, const FVM_Value &root)
{
    unsigned char *bytes;
    size_t size;
    FVM_Result status = fvm_named_encode(context, edit.cell->route, &root, &bytes, &size);
    if (status != FVM_OK)
    {
        return status;
    }
    int applied;
    StyxRpcIoOutcome outcome = styxrpc_cell_commit_until(edit.cell->route.client, edit.cell->token, edit.revision,
        bytes, size, &applied, edit.worker ? fvm_styxrpc_worker_stopped : NULL, edit.worker);
    free(bytes);
    if (outcome == STYXRPC_IO_OK)
    {
        return applied ? FVM_OK : fvm_styxrpc_managed_fail(context, "shared container revision changed");
    }
    return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_UNCERTAIN ?
        "shared container edit is uncertain" : outcome == STYXRPC_IO_CANCELLED ?
        "shared container edit cancelled" : "cannot commit shared container edit");
}


/* [GC:] EN: Delete the exact own key from a private sample, then commit the root.
 * RU: Удалить точный собственный ключ из частного снимка, затем подтвердить корень. */
FVM_Result erase(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    FVM_NamedMemberKey key;
    if (argc != 3 || !fvm_named_member_key(args[2], key))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionRoots roots(context, 1);
    FVM_Value &root = roots.values[0];
    Edit edit;
    FVM_Result status = sample(context, args[0], true, root, edit);
    if (status != FVM_OK)
    {
        return status;
    }
    const bool removed = fvm_named_delete_member(*edit.target.object, key);
    if (removed)
    {
        status = commit(context, edit, root);
    }
    if (status == FVM_OK)
    {
        fvm_value_boolean(out, removed);
    }
    return status;
}


/* [GC:] EN: Snapshot typed own keys of a hybrid table into a fresh Array.
 * RU: Скопировать типизированные собственные ключи гибридной таблицы в новый Array. */
FVM_Result hybrid_keys(FVM_Context *context, const FVM_Object &source, FVM_Object **out)
{
    unsigned long size = static_cast<unsigned long>(source.indexed.size() + source.properties.size());
    FVM_Object *array;
    FVM_Result status = fvm_array_create_like(context, NULL, size, &array, context->swf_loaded);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep(context, array);
    unsigned long index = 0;
    FVM_Value key;
    for (fvm_detail::map<unsigned long, FVM_Value>::const_iterator it = source.indexed.begin();
        it != source.indexed.end(); ++it)
    {
        fvm_value_number(&key, static_cast<double>(it->first));
        status = fvm_array_store_own(context, array, index++, key);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    for (fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator it = source.properties.begin();
        it != source.properties.end(); ++it)
    {
        status = fvm_value_string_bytes(&key, it->first.data(), it->first.size());
        if (status == FVM_OK)
        {
            status = fvm_array_store_own(context, array, index++, key);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    *out = array;
    return FVM_OK;
}


/* [GC:] EN: Enumerate only current own data. Reuse ordinary Array and Object enumeration.
 * RU: Перечислить текущие собственные данные. Использовать штатный обход Array и Object. */
FVM_Result keys(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    if (argc != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionRoots roots(context, 1);
    Edit edit;
    FVM_Result status = sample(context, args[0], false, roots.values[0], edit);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *object = edit.target.object;
    FVM_Object *result;
    status = object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT ?
        hybrid_keys(context, *object, &result) : fvm_object_enumerate(context, object, 0, &result);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = result;
    }
    return status;
}


/* [GC:] EN: Run one standard Array method against a detached sample and return its
 * result only after any mutation is acknowledged. A conflict never reruns user code.
 * RU: Выполнить метод Array над отделённым снимком и выдать результат после
 * подтверждения изменения. При конфликте пользовательский код не повторяется. */
FVM_Result array_method(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    const Method &method = *static_cast<const Method *>(state);
    FVM_Value view;
    fvm_value_undefined(&view);
    view.type = FVM_VALUE_OBJECT;
    view.object = self;
    FVM_ExecutionRoots roots(context, 2);
    FVM_Value &root = roots.values[0];
    FVM_Value &result = roots.values[1];
    Edit edit;
    FVM_Result status = sample(context, view, method.changes, root, edit);
    if (status != FVM_OK)
    {
        return status;
    }
    if (edit.target.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return fvm_styxrpc_managed_fail(context, "shared path no longer selects an Array");
    }
    for (unsigned i = 0; i < argc; ++i)
    {
        if (fvm_is_variable_ref(args + i))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_Object *array = edit.target.object;
    FVM_Object *prototype = array->prototype;
    FVM_Object *builtins = context->array_builtin_prototype;
    FVM_ObjectRootScope keep_prototype(context, prototype);
    if (!builtins)
    {
        status = fvm_array_create_like(context, NULL, 0, &builtins, true);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    /* EN: Limbo can send a valid Array without an AS prototype. Run only the local builtin.
     * RU: Limbo может отправить Array без прототипа AS. Выполнять только местный метод. */
    array->prototype = builtins;
    status = fvm_object_call(context, array, method.name, argc, args, &result);
    array->prototype = prototype;
    if (status == FVM_OK && method.changes)
    {
        status = commit(context, edit, root);
    }
    if (status == FVM_OK)
    {
        *out = result.type == FVM_VALUE_OBJECT && result.object == edit.target.object ? view : result;
    }
    return status;
}
}


/* [GC:] EN/RU: See session_named_members.hpp. / См. session_named_members.hpp. */
FVM_Result fvm_named_view_operations(FVM_Context *context, FVM_Object *view, bool array)
{
    FVM_Result status = fvm_meta_register_rooted(context, view->metatable, FVM_STYXRPC_VIEW_DELETE, erase, NULL, view);
    if (status == FVM_OK)
    {
        status = fvm_meta_register_rooted(context, view->metatable, FVM_STYXRPC_VIEW_ENUMERATE, keys, NULL, view);
    }
    if (array)
    {
        for (size_t i = 0; status == FVM_OK && i < sizeof(methods) / sizeof(methods[0]); ++i)
        {
            status = fvm_object_define_method_rooted(context, view, methods[i].name, array_method, methods + i, view);
        }
    }
    return status;
}
