/* Copyright (c) 2026 bhgv
 * [GC:] EN: Revocable native globals. All saved functions call a core-owned gate.
 * RU: Отзываемые глобальные функции. Сохранённые ссылки проходят через ядро.
 */
#include "flashvm/native_lease.h"
#include "flashvm/userdata.h"
#include "../core/runtime.hpp"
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


/* [GC:] EN/RU: See flashvm/native_lease.h / См. flashvm/native_lease.h. */
extern "C" FVM_Result fvm_native_lease_register(FVM_Context *context, const char *name, size_t length,
    FVM_NativeFunction callback, void *userdata, FVM_Object *capture, FVM_NativeLease *out)
{
    if (!available(context) || !name || !length || !callback || !out || (capture && capture->owner != context))
    {
        return FVM_INVALID_ARGUMENT;
    }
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
        status = fvm_register_function_rooted_bytes(context, name, length, forward, anchor, anchor);
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_OUT_OF_MEMORY;
    }
    if (status != FVM_OK)
    {
        context->native_leases.erase(id);
        anchor->resource_result_valid = false;
        fvm_value_undefined(&anchor->resource_result);
        fvm_release_object_resource(context, anchor);
        return status;
    }
    *out = id;
    return FVM_OK;
}


/* [GC:] EN/RU: See flashvm/native_lease.h / См. flashvm/native_lease.h. */
extern "C" FVM_Result fvm_native_lease_revoke(FVM_Context *context, FVM_NativeLease lease)
{
    if (!available(context) || !lease)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Leases::iterator found = context->native_leases.find(lease);
    if (found == context->native_leases.end())
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *anchor = found->second;
    Binding *binding = static_cast<Binding *>(anchor->resource);
    if (binding->busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    binding->call = 0;
    binding->userdata = 0;
    anchor->resource_result_valid = false;
    fvm_value_undefined(&anchor->resource_result);
    forget(context, anchor);
    context->native_leases.erase(lease);
    return FVM_OK;
}
