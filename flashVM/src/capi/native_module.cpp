/* Copyright (c) 2026 bhgv
 * [GC:] EN: Host-owned local module and lease ledger; no guest loader.
 * RU: Локальный модуль и реестр отзывов хоста; не гостевой загрузчик.
 */
#include "flashvm/native_module.h"
#include "native_module_platform.hpp"
#include "../core/runtime.hpp"
#include "../core/native_module_context.hpp"
#include "../core/native_extension_namespace.h"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "../core/property_lookup.hpp"
#include "../core/prototype_data.hpp"
#include "../standard/base_state.hpp"
#include "../details/vector.hpp"
#include <new>

/* EN: Stable entry for the lease trampoline. RU: Стабильная запись lease. */
struct StackBinding
{
    FVM_NativeModuleStackCall callback; /* Module code / Код модуля. */
    const FVM_NativeModuleCallV2 *call; /* Owner-local record / Запись владельца. */
};


struct FVM_NativeModule
{
    FVM_Context *context; /* Borrowed until teardown, then null / До закрытия владельца. */
    FVM_NativeModule *previous; /* Previous live-owner handle / Предыдущий handle владельца. */
    FVM_NativeModule *next;     /* Next live-owner handle / Следующий handle владельца. */
    void *handle;        /* OS library / Библиотека ОС. */
    const FVM_NativeModuleDescriptorV1 *descriptor; /* Borrowed until close / До выгрузки. */
    const FVM_NativeModuleDescriptorV2 *stack_descriptor; /* Optional version 2 / Версия 2. */
    FVM_NativeModuleCallV2 stack_call; /* Stable state / Запись состояния. */
    fvm_detail::vector<StackBinding> bindings; /* Fixed after open / Не меняется после open. */
    bool state_open; /* Paired destructor pending / Ожидается очистка. */
    FVM_NativeApiV3 api;  /* Stable copied table / Стабильная копия таблицы. */
    FVM_NativeModuleCallV1 call; /* Stable callback record / Стабильная запись callback. */
    fvm_detail::vector<FVM_NativeLease> leases; /* All tracked registrations / Все учтённые регистрации. */
    bool busy;           /* Register/close in progress / Идёт регистрация или закрытие. */
    bool revoked;        /* Only retry close after OS error / После ошибки ОС только close. */


    /* EN: Prepare an owner-local empty handle. RU: Подготовить пустой локальный handle. */
    FVM_NativeModule(FVM_Context *owner, void *userdata) :
        context(owner), previous(0), next(0), handle(0), descriptor(0), stack_descriptor(0), state_open(false), busy(false), revoked(false)
    {
        api.struct_size = sizeof(api);
        call.api = &api;
        call.userdata = userdata;
        stack_call.api = &api;
        stack_call.userdata = userdata;
        stack_call.state = 0;
    }
};

namespace
{
#include "native_module_stack.inc"


/* EN: Check the owner state before mutating leases. RU: Проверить состояние владельца до изменения регистраций. */
bool available(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_releasing &&
        !context->gc_collecting && !context->native_module_busy;
}


/* EN: Hold the live owner across a native module operation, including OS code
 * run by library initialization or unloading. A detached handle has no owner.
 * RU: Удержать владельца на время операции, включая код ОС при загрузке/
 * выгрузке библиотеки. У отсоединённого handle владельца нет. */
class OwnerOperation
{
    FVM_Context *context_; /* Borrowed during operation, or null / Заимствован на время операции. */
    OwnerOperation(const OwnerOperation &);
    OwnerOperation &operator=(const OwnerOperation &);

  public:


    /* EN: Enter a previously admitted owner operation.
     * RU: Войти в ранее разрешённую операцию владельца. */
    explicit OwnerOperation(FVM_Context *context) : context_(context)
    {
        if (context_)
        {
            context_->native_module_busy = true;
        }
    }


    /* EN: Release the owner; context destruction is possible again.
     * RU: Освободить владельца; уничтожение контекста снова допустимо. */
    ~OwnerOperation()
    {
        if (context_)
        {
            context_->native_module_busy = false;
        }
    }
};


/* EN: Link one successfully opened handle without allocating.
 * RU: Связать успешно открытый handle без выделения памяти. */
void link(FVM_NativeModule &module)
{
    FVM_NativeModule *&head = module.context->native_modules;
    module.next = head;
    if (head)
    {
        head->previous = &module;
    }
    head = &module;
}


/* EN: Remove a live-owner handle from the owner list before deleting it.
 * A detached handle has already been removed.
 * RU: Убрать handle живого владельца из списка перед удалением.
 * Отсоединённый handle уже удалён из списка. */
void unlink(FVM_NativeModule &module)
{
    if (!module.context)
    {
        return;
    }
    if (module.previous)
    {
        module.previous->next = module.next;
    }
    else
    {
        module.context->native_modules = module.next;
    }
    if (module.next)
    {
        module.next->previous = module.previous;
    }
    module.previous = 0;
    module.next = 0;
}
}


/* [GC:] EN/RU: See native_module_context.hpp. / См. native_module_context.hpp. */
void fvm_native_module_context_detach(FVM_Context *context)
{
    while (context->native_modules)
    {
        FVM_NativeModule *module = context->native_modules;
        unlink(*module);
        close_state(*module);
        module->context = 0;
        module->revoked = true;
        module->leases.clear();
    }
}


/* EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_open(FVM_Context *context, const char *path,
    void *userdata, FVM_NativeModule **out)
{
    if (!available(context) || !path || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnerOperation operation(context);
    FVM_NativeModule *module = new (std::nothrow) FVM_NativeModule(context, userdata);
    if (!module)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status = fvm_native_module_platform::open(path, module->handle);
    if (status == FVM_OK)
    {
        status = prepare_descriptor(*module);
        if (status != FVM_OK)
        {
            fvm_native_module_platform::close(module->handle);
        }
    }
    if (status != FVM_OK)
    {
        delete module;
        return status;
    }
    link(*module);
    *out = module;
    return FVM_OK;
}


/* EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_export_count(const FVM_NativeModule *module, size_t *out)
{
    if (!module || module->busy || module->revoked || !available(module->context) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = exports(*module);
    return FVM_OK;
}


/* EN: Inspect one entry of an admitted handle; name and length are borrowed.
 * RU: Прочитать запись проверенного handle; имя и длина заимствованы. */
static FVM_Result export_name(const FVM_NativeModule *module, size_t index,
    const char **name, size_t *length)
{
    if (index >= exports(*module) || !name || !length)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (module->stack_descriptor)
    {
        const FVM_NativeModuleExportV2 &entry = module->stack_descriptor->exports[index];
        if (!entry.name || !entry.name_length || !entry.call)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *name = entry.name;
        *length = entry.name_length;
        return FVM_OK;
    }
    const FVM_NativeModuleExportV1 &entry = module->descriptor->exports[index];
    if (!entry.name || !entry.name_length || !entry.call)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *name = entry.name;
    *length = entry.name_length;
    return FVM_OK;
}


/* EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_export_name(const FVM_NativeModule *module, size_t index,
    const char **name, size_t *length)
{
    if (!module || module->busy || module->revoked || !available(module->context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return export_name(module, index, name, length);
}


/* [GC:] EN: Bind an admitted export under an active owner operation. Name,
 * length and index describe the immutable entry; capture/function follow lease API.
 * RU: Связать проверенный экспорт в активной операции владельца. Имя,
 * длина и индекс описывают запись; capture/function по правилам lease. */
static FVM_Result bind_checked(FVM_NativeModule *module, size_t index,
    const char *name, size_t length, FVM_Object *capture, FVM_Object **function)
{
    const FVM_NativeFunction callback = module->stack_descriptor ? invoke_stack :
        module->descriptor->exports[index].call;
    void *data = module->stack_descriptor ? static_cast<void *>(&module->bindings[index]) :
        static_cast<void *>(&module->call);
    /* EN: Reserve a ledger slot before any registration can succeed.
     * RU: Выделить запись реестра до возможного успеха регистрации. */
    try
    {
        module->leases.push_back(0);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result status = function ? fvm_native_lease_create(module->context,
        callback, data, capture, function, &module->leases.back()) :
        fvm_native_lease_register(module->context, name, length,
            callback, data, capture, &module->leases.back());
    if (status != FVM_OK)
    {
        module->leases.pop_back();
    }
    return status;
}


/* [GC:] EN: Check and bind a single entry while preventing owner destruction.
 * RU: Проверить и связать запись, не допуская уничтожения владельца. */
static FVM_Result bind_export(FVM_NativeModule *module, size_t index,
    FVM_Object *capture, FVM_Object **function)
{
    const char *name = 0;
    size_t length = 0;
    const FVM_Result checked = fvm_native_module_export_name(module, index, &name, &length);
    if (checked != FVM_OK)
    {
        return checked;
    }
    OwnerOperation operation(module->context);
    return bind_checked(module, index, name, length, capture, function);
}

#include "native_module_object.inc"


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_register(FVM_NativeModule *module, size_t index,
    FVM_Object *capture)
{
    return bind_export(module, index, capture, 0);
}


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_function(FVM_NativeModule *module, size_t index,
    FVM_Object *capture, FVM_Object **function)
{
    return function ? bind_export(module, index, capture, function) : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_close(FVM_NativeModule *module)
{
    if (!module || module->busy || (module->context && !available(module->context)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnerOperation operation(module->context);
    module->busy = true;
    FVM_Result status = FVM_OK;
    if (!module->revoked)
    {
        status = fvm_native_lease_revoke_many(module->context, module->leases.begin(), module->leases.size());
        if (status == FVM_OK)
        {
            module->revoked = true;
            module->leases.clear();
        }
    }
    if (status == FVM_OK)
    {
        close_state(*module);
        status = fvm_native_module_platform::close(module->handle);
        if (status == FVM_OK)
        {
            unlink(*module);
            delete module;
            return FVM_OK;
        }
    }
    module->busy = false;
    return status;
}
