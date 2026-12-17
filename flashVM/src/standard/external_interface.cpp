/* Copyright (c) 2026 bhgv
 * EN: Dispatch explicit native container calls and retain authorized script handlers.
 * RU: Доставлять вызовы контейнера и хранить разрешённые обработчики ActionScript.
 */
#include "host_services.hpp"
#include "external_interface_policy.hpp"
#include "../avm2/bound_method.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/exception.h"
#include "connection/connections.hpp"
#include "flashvm/avm1_external.h"
#include "flashvm/gc.h"
#include <cstring>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Copy the name argument into counted text before passing it to the host.
 * Empty or NUL-containing names cannot identify native operations.
 * RU: Скопировать имя из arg перед передачей хосту. Пустое имя и имя с NUL
 * не обозначают нативные операции. */
FVM_Result method_name(FVM_Context *context, const FVM_Value *arg, fvm_detail::string &name)
{
    FVM_Value converted;
    const FVM_Result result = fvm_exec_to_string(context, arg, &converted);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t size = fvm_value_string_size(&converted);
    if (!size || std::memchr(converted.string, 0, size))
    {
        return FVM_NOT_FOUND;
    }
    name = fvm_detail::string(converted.string, size);
    return FVM_OK;
}


/* EN: Return whether the current movie version has an explicitly bound host.
 * RU: Сообщить, назначен ли хост для текущей версии фильма. */
FVM_Result available(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    fvm_value_boolean(out, context->avm1_external.callback &&
        fvm_connections::origin(context).version >= FVM_SWF_VERSION_8);
    return FVM_OK;
}


/* [GC:] EN: Call an authorized container method with args after its name.
 * A missing host, missing name or host refusal returns ActionScript null.
 * RU: Вызвать разрешённый метод контейнера с аргументами после его имени.
 * Отсутствие хоста, имени или отказ хоста дают ActionScript null. */
FVM_Result call_host(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    *out = object(0);
    if (!count || !context->avm1_external.callback)
    {
        return FVM_OK;
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context);
    if (origin.version < FVM_SWF_VERSION_8)
    {
        return FVM_OK;
    }
    fvm_detail::string name;
    const FVM_Result named = method_name(context, args, name);
    if (named != FVM_OK || !context->avm1_external.callback)
    {
        return named == FVM_NOT_FOUND ? FVM_OK : named;
    }
    const FVM_Result result = context->avm1_external.callback(context, FVM_AVM1_EXTERNAL_CALL,
        origin.source.c_str(), name.c_str(), count - 1, args + 1, out, context->avm1_external.userdata);
    if (result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED)
    {
        *out = object(0);
        return FVM_OK;
    }
    return result;
}


/* [GC:] EN: Ask the host to authorize args[0]. On success store args[2] with
 * its receiver args[1] under a context-pinned registry. Returns Boolean.
 * RU: Запросить у хоста разрешение для args[0]. При успехе сохранить args[2]
 * с получателем args[1] в закреплённом реестре контекста. Возвращает Boolean. */
FVM_Result add_callback(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
    if (!context->avm1_external.callback || count < 3 ||
        (args[1].type != FVM_VALUE_OBJECT && args[1].type != FVM_VALUE_NULL) ||
        ((args[2].type != FVM_VALUE_OBJECT || (!args[2].object->invocable.callback &&
            args[2].object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION)) &&
            !(context->avm2_running && args[2].type == FVM_VALUE_NULL)))
    {
        return FVM_OK;
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context);
    if (origin.version < FVM_SWF_VERSION_8)
    {
        return FVM_OK;
    }
    fvm_detail::string name;
    const FVM_Result named = method_name(context, args, name);
    if (named != FVM_OK || !context->avm1_external.callback)
    {
        return named == FVM_NOT_FOUND ? FVM_OK : named;
    }
    FVM_AVM1ExternalBinding &host = context->avm1_external;
    const unsigned long generation = host.generation;
    FVM_Value ignored;
    fvm_value_undefined(&ignored);
    const FVM_Result authorized = host.callback(context, FVM_AVM1_EXTERNAL_REGISTER,
        origin.source.c_str(), name.c_str(), 0, 0, &ignored, host.userdata);
    if (authorized != FVM_OK || generation != host.generation)
    {
        return authorized == FVM_NOT_FOUND || authorized == FVM_UNSUPPORTED ? FVM_OK : authorized;
    }
    if (args[2].type == FVM_VALUE_NULL)
    {
        if (host.registry)
        {
            host.registry->properties.erase(name);
        }
        fvm_value_boolean(out, 1);
        return FVM_OK;
    }
    if (!host.registry)
    {
        FVM_Object *registry = 0;
        FVM_Result result = fvm_object_create(context, &registry);
        if (result == FVM_OK)
        {
            result = fvm_gc_pin(context, registry);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        host.registry = registry;
    }

    FVM_Object *entry = 0;
    const FVM_Result result = fvm_object_create(context, &entry);
    if (result == FVM_OK)
    {
        entry->properties["receiver"] = args[1];
        entry->properties["function"] = args[2];
        host.registry->properties[name] = object(entry);
        fvm_value_boolean(out, 1);
    }
    return result;
}
}


/* [GC:] EN/RU: See the public contract in avm1_external.h. / См. контракт в avm1_external.h. */
extern "C" FVM_Result fvm_avm1_set_external_host(FVM_Context *context, FVM_AVM1ExternalHost callback, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || (!callback && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AVM1ExternalBinding &binding = context->avm1_external;
    if (binding.registry)
    {
        const FVM_Result released = fvm_gc_unpin(context, binding.registry);
        if (released != FVM_OK)
        {
            return released;
        }
        binding.registry = 0;
    }
    binding.callback = callback;
    binding.userdata = userdata;
    ++binding.generation;
    return FVM_OK;
}


/* [GC:] EN/RU: See the public contract in avm1_external.h. / См. контракт в avm1_external.h. */
extern "C" FVM_Result fvm_avm1_external_invoke(FVM_Context *context, const char *name,
    unsigned int argc, const FVM_Value *args, FVM_Value *out)
{
    if (!context || !name || !*name || !out || (argc && !args) || context->destroying ||
        context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *registry = context->avm1_external.registry;
    if (!registry)
    {
        fvm_value_undefined(out);
        return FVM_NOT_FOUND;
    }
    try
    {
        fvm_movieclip_storage::Properties::const_iterator found = registry->properties.find(name);
        if (found == registry->properties.end())
        {
            fvm_value_undefined(out);
            return FVM_NOT_FOUND;
        }
        FVM_Object *entry = found->second.object;
        const FVM_Value function = entry->properties.find("function")->second;
        const FVM_Value receiver = entry->properties.find("receiver")->second;
        if (function.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION)
        {
            FVM_ObjectRootScope retained(context, function.object);
            FVM_ExecutionWorkScope work(context);
            fvm_value_undefined(out);
            const FVM_Result result = fvm_avm2::deliver_function(function.object, argc, args, work, &receiver, out);
            if (result == FVM_EXCEPTION && !fvm_external_marshall_exceptions(context))
            {
                *out = object(0);
                return fvm_exception_clear(context);
            }
            return result;
        }
        return fvm_function_invoke(context, function.object, receiver.object, argc, args, out);
    }
    catch (const std::bad_alloc &)
    {
        fvm_value_undefined(out);
        return FVM_OUT_OF_MEMORY;
    }
}


const fvm_connections::Binding fvm_external_bindings[] = { /* VM-local native methods and getter IDs. */
    {5400, "available", available},
    {5401, "call", call_host},
    {5402, "addCallback", add_callback},
    {0, 0, 0}
};


/* [GC:] EN/RU: See host_services.hpp. / См. host_services.hpp. */
FVM_Result fvm_external_stage(FVM_Context *context, FVM_Object *flash, FVM_Object *object_proto)
{
    FVM_Object *space = 0, *api = 0;
    FVM_Result result = fvm_object_create(context, &space);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &api);
    }
    if (result == FVM_OK)
    {
        const unsigned int flags = FVM_PROPERTY_BUILTIN_FLAGS | FVM_HOST_SERVICES_VERSION;
        space->prototype = api->prototype = object_proto;
        FVM_NativeEntry entry;
        entry.callback = call_host;
        api->methods["call"] = entry;
        api->attributes["call"] = flags;
        entry.callback = add_callback;
        api->methods["addCallback"] = entry;
        api->attributes["addCallback"] = flags;
        api->accessors["available"].getter = available;
        api->attributes["available"] = flags | FVM_PROPERTY_READ_ONLY;
        space->properties["ExternalInterface"] = object(api);
        space->attributes["ExternalInterface"] = flags;
        flash->properties["external"] = object(space);
        flash->attributes["external"] = flags;
    }
    return result;
}
