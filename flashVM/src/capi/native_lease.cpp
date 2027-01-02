/* Copyright (c) 2026 bhgv
 * [GC:] EN: Revocable native functions. All saved functions call a core-owned gate.
 * RU: Отзываемые нативные функции. Сохранённые ссылки проходят через ядро.
 */
#include "flashvm/native_lease.h"
#include "flashvm/userdata.h"
#include "flashvm/function.h"
#include "native_lease_bound.h"
#include "../core/runtime.hpp"
#include "../core/native_lease_internal.hpp"
#include "../core/object_root_scope.hpp"
#include <new>

namespace
{
typedef fvm_detail::map<fvm_detail::string, FVM_NativeEntry> Functions; /* Global names / Имена функций. */
typedef fvm_detail::map<unsigned long, FVM_Object *> Leases; /* [GC:] Active roots / Живые корни. */


/* EN: Only the core retains this record after revocation. No extension destructor.
 * RU: После отзыва запись хранит только ядро. Без деструктора из расширения. */
struct Binding
{
    FVM_NativeFunction call; /* Borrowed until revoke / До отзыва. */
    void *userdata;          /* Borrowed until revoke / До отзыва. */
    bool air_call;           /* AVM2 exception policy / Исключения AIR в AVM2. */
    bool named;              /* May own a global / Может владеть именем. */
    bool selected;           /* In current batch / В текущей группе. */
    bool busy;               /* Any nested activation / Активен хотя бы один вызов. */
};


/* EN: Restore the enclosing activation even when a host call throws.
 * RU: Восстановить внешний вызов даже при исключении хоста. */
struct Active
{
    Binding &binding; /* Borrowed registration / Заимствованная регистрация. */
    bool previous;    /* Nested state / Предыдущее состояние. */


    /* EN: Enter the host. RU: Войти в хост. */
    explicit Active(Binding &target) : binding(target), previous(target.busy)
    {
        binding.busy = true;
    }


    /* EN: Leave the host. RU: Покинуть хост. */
    ~Active()
    {
        binding.busy = previous;
    }
};


/* [GC:] EN: Never enter extension code during collection or teardown.
 * RU: Не входить в расширение при сборке мусора или закрытии. */
void release(void *data)
{
    delete static_cast<Binding *>(data);
}


/* [GC:] EN: Entry retained by the name and by every saved Function. The arguments
 * and result follow the existing native callback contract.
 * RU: Эту точку входа хранят имя и каждый сохранённый Function. Аргументы
 * и результат следуют штатному договору нативного обработчика. */
FVM_Result forward(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *data)
{
    FVM_Object *anchor = static_cast<FVM_Object *>(data);
    if (!anchor || anchor->owner != context || context->destroying || anchor->release_resource != release)
    {
        return FVM_NOT_FOUND;
    }
    Binding *binding = static_cast<Binding *>(anchor->resource);
    if (!binding || !binding->call)
    {
        return FVM_NOT_FOUND;
    }
    Active active(*binding);
    return binding->call(context, receiver, argc, argv, out, binding->userdata);
}


/* [GC:] EN: Match actual registration identity even after a legacy case alias
 * or name replacement. Do not remove a newer global or its cached wrapper.
 * RU: Сверять саму регистрацию даже при старых правилах регистра или замене
 * имени. Сохранить более новую функцию и её обёртку. */
void forget(FVM_Context *context, FVM_Object *anchor)
{
    for (Functions::iterator it = context->functions.begin(); it != context->functions.end(); ++it)
    {
        if (it->second.callback == forward && it->second.userdata == anchor)
        {
            const fvm_detail::map<fvm_detail::string, FVM_Object *>::iterator wrapper =
                context->function_objects.find(it->first);
            if (wrapper != context->function_objects.end())
            {
                fvm_gc_registry_root(context->native_wrapper_refs, &wrapper->second, 0);
                fvm_gc_add_loss(context->gc_background.loss_debt, 1);
            }
            fvm_gc_registry_root(context->native_function_refs, &it->second, 0);
            if (it->second.root)
            {
                fvm_gc_add_loss(context->gc_background.loss_debt, 1);
            }
            context->function_objects.erase(it->first);
            context->functions.erase(it->first);
            return;
        }
    }
}


/* EN: Mutate on the owning thread outside finalization. RU: Менять у владельца вне финализации. */
bool available(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_releasing && !context->gc_collecting;
}
}


/* EN/RU: See native_lease_internal.hpp. / См. native_lease_internal.hpp. */
bool fvm_native_lease_leaf_release(const FVM_Object &object)
{
    return object.release_resource == release;
}


/* EN/RU: See native_lease_internal.hpp. / См. native_lease_internal.hpp. */
bool fvm_native_lease_function(const FVM_Object *function)
{
    if (!function || !function->owner || function->resource_kind != FVM_RESOURCE_NATIVE_FUNCTION)
    {
        return false;
    }
    const FVM_NativeEntry &entry = function->invocable;
    const FVM_Object *anchor = entry.root;
    return entry.callback == forward && anchor && entry.userdata == anchor &&
        anchor->owner == function->owner && anchor->release_resource == release && anchor->resource;
}


/* EN/RU: See native_lease_internal.hpp. / См. native_lease_internal.hpp. */
bool fvm_native_lease_active(const FVM_Object *function)
{
    return fvm_native_lease_function(function) &&
        static_cast<const Binding *>(function->invocable.root->resource)->call != 0;
}


/* [GC:] EN/RU: See native_lease_internal.hpp. / См. native_lease_internal.hpp. */
void fvm_native_lease_mark_air_call(FVM_Object *function)
{
    if (fvm_native_lease_active(function))
    {
        static_cast<Binding *>(function->invocable.root->resource)->air_call = true;
    }
}


/* EN/RU: See native_lease_internal.hpp. / См. native_lease_internal.hpp. */
bool fvm_native_lease_air_call(const FVM_Object *function)
{
    return fvm_native_lease_function(function) &&
        static_cast<const Binding *>(function->invocable.root->resource)->air_call;
}


/* [GC:] EN/RU: See native_lease_bound.h. / См. native_lease_bound.h. */
void *fvm_native_lease_data(const FVM_Object *function, FVM_NativeFunction callback)
{
    if (!callback || !fvm_native_lease_function(function))
    {
        return 0;
    }
    const Binding *binding = static_cast<const Binding *>(function->invocable.root->resource);
    return binding->call == callback ? binding->userdata : 0;
}


/* [GC:] EN: Publish either a named entry or an unnamed Function and return its
 * token only after both the capture and the forwarding record are installed.
 * RU: Опубликовать имя или безымянный Function и вернуть номер лишь после
 * установки корня и записи для перенаправления вызова. */
static FVM_Result bind_lease(FVM_Context *context, const char *name, size_t length,
    FVM_NativeFunction callback, void *userdata, FVM_Object *capture,
    FVM_Object **function, FVM_NativeLease *out)
{
    if (!available(context) || !callback || !out || (capture && capture->owner != context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *created = 0;
    FVM_ObjectRootScope keep_capture(context, capture);
    FVM_Object *anchor = 0;
    FVM_Result status = fvm_object_create(context, &anchor);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_anchor(context, anchor);
    const FVM_NativeLease id = fvm_sync_next_identity();
    if (!id)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Binding *binding = new (std::nothrow) Binding;
    if (!binding)
    {
        return FVM_OUT_OF_MEMORY;
    }
    binding->call = callback;
    binding->userdata = userdata;
    binding->air_call = false;
    binding->named = name != 0;
    binding->selected = false;
    binding->busy = false;
    status = fvm_userdata_attach(context, anchor, binding, release);
    if (status != FVM_OK)
    {
        delete binding;
        return status;
    }
    if (capture)
    {
        fvm_value_undefined(&anchor->resource_result);
        anchor->resource_result.type = FVM_VALUE_OBJECT;
        anchor->resource_result.object = capture;
        anchor->resource_result_valid = true;
    }
    try
    {
        context->native_leases[id] = anchor;
        const FVM_GCReferences roots = {anchor, 0, 0};
        context->native_lease_refs.store(id, roots);
        status = function ? fvm_function_create_native(context, forward, anchor, anchor, &created) :
            fvm_register_function_rooted_bytes(context, name, length, forward, anchor, anchor);
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_OUT_OF_MEMORY;
    }
    if (status != FVM_OK)
    {
        context->native_leases.erase(id);
        const FVM_GCReferences roots = {0, 0, 0};
        context->native_lease_refs.store(id, roots);
        anchor->resource_result_valid = false;
        fvm_value_undefined(&anchor->resource_result);
        fvm_release_object_resource(context, anchor);
        return status;
    }
    if (function)
    {
        *function = created;
    }
    *out = id;
    return FVM_OK;
}


/* [GC:] EN/RU: See flashvm/native_lease.h / См. flashvm/native_lease.h. */
extern "C" FVM_Result fvm_native_lease_register(FVM_Context *context, const char *name, size_t length,
    FVM_NativeFunction callback, void *userdata, FVM_Object *capture, FVM_NativeLease *out)
{
    return name && length ? bind_lease(context, name, length, callback, userdata, capture, 0, out) :
        FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: See flashvm/native_lease.h / См. flashvm/native_lease.h. */
extern "C" FVM_Result fvm_native_lease_create(FVM_Context *context, FVM_NativeFunction callback,
    void *userdata, FVM_Object *capture, FVM_Object **function, FVM_NativeLease *out)
{
    return function ? bind_lease(context, 0, 0, callback, userdata, capture, function, out) :
        FVM_INVALID_ARGUMENT;
}


/* [GC:] EN: Detach a preflighted anchor without calling the host. A failed
 * reference-page allocation leaves the lease removed and invalidates only its version.
 * RU: Отсоединить проверенную запись без вызова хоста. Отказ выделения страницы
 * не мешает отмене привязки и отключает только её версию. */
static void detach(FVM_Context *context, FVM_NativeLease id, FVM_Object *anchor, Binding *binding)
{
    binding->call = 0;
    binding->userdata = 0;
    if (anchor->resource_result_valid)
    {
        fvm_gc_note_loss(context->gc_background.loss_debt, anchor->resource_result, 0, context);
    }
    anchor->resource_result_valid = false;
    fvm_value_undefined(&anchor->resource_result);
    if (binding->named)
    {
        forget(context, anchor);
    }
    fvm_gc_add_loss(context->gc_background.loss_debt, 1);
    context->native_leases.erase(id);
    const FVM_GCReferences roots = {0, 0, 0};
    context->native_lease_refs.store(id, roots);
}


/* [GC:] EN/RU: See native_lease_bound.h / См. native_lease_bound.h. */
extern "C" FVM_Result fvm_native_lease_revoke_bound(FVM_Context *context,
    FVM_NativeFunction callback, FVM_Object *capture)
{
    if (!available(context) || !callback || !capture || capture->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Preflight the entire group before erasing. Map nodes are stable.
     * RU: Проверить всю группу до удаления. Узлы таблицы не перемещаются. */
    bool changed = false;
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        Leases::iterator it = context->native_leases.begin();
        while (it != context->native_leases.end())
        {
            FVM_Object *anchor = it->second;
            const FVM_NativeLease id = it->first;
            ++it;
            Binding *binding = static_cast<Binding *>(anchor->resource);
            if (!binding->named && binding->call == callback && anchor->resource_result_valid &&
                anchor->resource_result.object == capture)
            {
                if (binding->busy)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                if (pass)
                {
                    detach(context, id, anchor, binding);
                    changed = true;
                }
            }
        }
    }
    if (changed && context->broker)
    {
        fvm_native_lease_retire_exports(context);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See flashvm/native_lease.h / См. flashvm/native_lease.h. */
extern "C" FVM_Result fvm_native_lease_revoke(FVM_Context *context, FVM_NativeLease lease)
{
    return fvm_native_lease_revoke_many(context, &lease, 1);
}


/* [GC:] EN/RU: See flashvm/native_lease.h / См. flashvm/native_lease.h. */
extern "C" FVM_Result fvm_native_lease_revoke_many(FVM_Context *context,
    const FVM_NativeLease *leases, size_t count)
{
    if (!available(context) || (!leases && count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Mark only after validation. The owner cannot reenter between the
     * preflight and the commit. Undo the whole prefix on any failure.
     * RU: Отмечать только после проверки. Между проверкой и фиксацией нет
     * повторного входа. При ошибке снять все уже поставленные отметки. */
    FVM_Result status = FVM_OK;
    size_t selected = 0;
    for (; selected < count; ++selected)
    {
        const FVM_NativeLease token = leases[selected];
        const Leases::iterator found = context->native_leases.find(token);
        if (found == context->native_leases.end())
        {
            status = token ? FVM_NOT_FOUND : FVM_INVALID_ARGUMENT;
            break;
        }
        Binding *binding = static_cast<Binding *>(found->second->resource);
        if (binding->busy || binding->selected)
        {
            status = FVM_INVALID_ARGUMENT;
            break;
        }
        binding->selected = true;
    }
    for (size_t i = 0; i < selected; ++i)
    {
        FVM_Object *anchor = context->native_leases.find(leases[i])->second;
        Binding *binding = static_cast<Binding *>(anchor->resource);
        binding->selected = false;
        if (status == FVM_OK)
        {
            detach(context, leases[i], anchor, binding);
        }
    }
    if (status == FVM_OK && selected && context->broker)
    {
        fvm_native_lease_retire_exports(context);
    }
    return status;
}
