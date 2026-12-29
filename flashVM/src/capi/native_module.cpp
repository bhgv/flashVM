/* Copyright (c) 2026 bhgv
 * [GC:] EN: Host-owned local module and lease ledger; no guest loader.
 * RU: Локальный модуль и реестр отзывов хоста; не гостевой загрузчик.
 */
#include "flashvm/native_module.h"
#include "native_module_platform.hpp"
#include "../core/runtime.hpp"
#include "../details/vector.hpp"
#include <new>

struct FVM_NativeModule
{
    FVM_Context *context; /* Borrowed owner, must outlive module / Владелец переживает модуль. */
    void *handle;        /* OS library / Библиотека ОС. */
    const FVM_NativeModuleDescriptorV1 *descriptor; /* Borrowed until close / До выгрузки. */
    FVM_NativeApiV3 api;  /* Stable copied table / Стабильная копия таблицы. */
    FVM_NativeModuleCallV1 call; /* Stable callback record / Стабильная запись callback. */
    fvm_detail::vector<FVM_NativeLease> leases; /* All tracked registrations / Все учтённые регистрации. */
    bool busy;           /* Register/close in progress / Идёт регистрация или закрытие. */
    bool revoked;        /* Only retry close after OS error / После ошибки ОС только close. */


    /* EN: Prepare an owner-local empty handle. RU: Подготовить пустой локальный handle. */
    FVM_NativeModule(FVM_Context *owner, void *userdata) :
        context(owner), handle(0), descriptor(0), busy(false), revoked(false)
    {
        api.struct_size = sizeof(api);
        call.api = &api;
        call.userdata = userdata;
    }
};

namespace
{
/* EN: Check the owner state before mutating leases. RU: Проверить состояние владельца до изменения регистраций. */
bool available(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_releasing && !context->gc_collecting;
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
    FVM_NativeModule *module = new (std::nothrow) FVM_NativeModule(context, userdata);
    if (!module)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status = fvm_native_module_platform::open(path, module->handle);
    if (status == FVM_OK)
    {
        module->descriptor = fvm_native_module_platform::descriptor(module->handle);
        const FVM_NativeModuleDescriptorV1 *d = module->descriptor;
        if (!d || d->struct_size != sizeof(*d) || d->version != FVM_NATIVE_MODULE_VERSION_1 ||
            (d->export_count && !d->exports))
        {
            status = FVM_UNSUPPORTED;
        }
        else
        {
            status = fvm_native_api_query_v3(d->api_version, d->core_abi, &module->api);
        }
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
    *out = module->descriptor->export_count;
    return FVM_OK;
}


/* EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_export_name(const FVM_NativeModule *module, size_t index,
    const char **name, size_t *length)
{
    if (!module || module->busy || module->revoked || !available(module->context) ||
        index >= module->descriptor->export_count || !name || !length)
    {
        return FVM_INVALID_ARGUMENT;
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


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_register(FVM_NativeModule *module, size_t index,
    FVM_Object *capture)
{
    const char *name = 0;
    size_t length = 0;
    const FVM_Result checked = fvm_native_module_export_name(module, index, &name, &length);
    if (checked != FVM_OK)
    {
        return checked;
    }
    const FVM_NativeModuleExportV1 &entry = module->descriptor->exports[index];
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
    module->busy = true;
    const FVM_Result status = fvm_native_lease_register(module->context, name, length,
        entry.call, &module->call, capture, &module->leases.back());
    if (status != FVM_OK)
    {
        module->leases.pop_back();
    }
    module->busy = false;
    return status;
}


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_close(FVM_NativeModule *module)
{
    if (!module || module->busy || !available(module->context))
    {
        return FVM_INVALID_ARGUMENT;
    }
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
        status = fvm_native_module_platform::close(module->handle);
        if (status == FVM_OK)
        {
            delete module;
            return FVM_OK;
        }
    }
    module->busy = false;
    return status;
}
