/* Copyright (c) 2026 bhgv
 * EN: Dispatch approved AS3 names to the existing Channel, Mutex, Table and trace implementations.
 * RU: Направлять поддерживаемые имена AS3 в существующие реализации Channel, Mutex, Table и trace.
 */
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "timeline_scenes.hpp"
#include "stage.hpp"
#include "../avm1/member_key.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/property_key.hpp"
#include "../standard/base_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/async_tasks.hpp"
#include "../standard/limbo_values.hpp"
#include "../standard/table_methods.hpp"
#include "flashvm/async.h"
#include "flashvm/extensions.h"
#include "flashvm/standard.h"
#include "flashvm/table.h"
#include <cstring>

#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
#include "../styxrpc/channel_identity.hpp"
#endif

namespace fvm_avm2
{
namespace
{


/* EN: Read a stored own property without using native or script accessors.
 * RU: Прочитать сохранённое собственное свойство без вызова обработчиков. */
FVM_Result own_value(const FVM_Object *object, const char *name, FVM_Value &out)
{
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator found = object->properties.find(name);
    if (found == object->properties.end())
    {
        return FVM_NOT_FOUND;
    }
    out = found->second;
    return FVM_OK;
}


/* EN: Compare the public counted spelling against one host-approved member.
 * RU: Сравнить имя с длиной с одним разрешённым нативным членом. */
bool matches(const FVM_Value &name, const char *expected)
{
    const size_t size = std::strlen(expected);
    return name.type == FVM_VALUE_STRING && fvm_value_string_size(&name) == size &&
        std::memcmp(name.string, expected, size) == 0;
}


/* EN: Return whether name is present in the exact whitelist.
 * RU: Проверить точное вхождение имени в список доступных членов. */
template <size_t Count>
bool member(const FVM_Value &name, const char *const (&allowed)[Count])
{
    for (size_t i = 0; i < Count; ++i)
    {
        if (matches(name, allowed[i]))
        {
            return true;
        }
    }
    return false;
}


/* EN: Identify one of the classes registered by FlashVM and already present in context.
 * RU: Определить один из уже установленных в context классов FlashVM. */
GlobalNative installed_class(FVM_Context *context, const FVM_Object *object)
{
    const GlobalNative ids[] = {NativeChannel, NativeMutex, NativeTable};
    const char *const names[] = {"Channel", "Mutex", "Table"};
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
    {
        FVM_Value entry;
        if (own_value(context->global, names[i], entry) == FVM_OK &&
            entry.type == FVM_VALUE_OBJECT && entry.object == object)
        {
            return ids[i];
        }
    }
    return NoNative;
}


/* EN: Recognize native and StyxRPC channel wrappers through their own identity checks.
 * RU: Распознать нативные и StyxRPC каналы через их штатные проверки идентичности. */
bool is_channel(FVM_Context *context, FVM_Object *object)
{
    if (object->resource_kind == FVM_RESOURCE_CHANNEL && object->resource)
    {
        return true;
    }
#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
    return fvm_styxrpc_channel_instance(context, object);
#else
    (void)context;
    return false;
#endif
}


/* EN: Match the installed Table prototype or a copy restored from a value graph.
 * RU: Распознать установленный прототип Table либо его копию из графа значений. */
bool is_table(FVM_Context *context, const FVM_Object *object)
{
    FVM_Value table, prototype;
    return object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT && object->prototype && context->standard_library &&
        own_value(context->global, "Table", table) == FVM_OK && table.type == FVM_VALUE_OBJECT &&
        table.object->constructable.callback == fvm_limbo_new_table &&
        own_value(table.object, "prototype", prototype) == FVM_OK && prototype.type == FVM_VALUE_OBJECT &&
        (object->prototype == prototype.object || fvm_table_prototype(object->prototype));
}


/* EN: Test whether the receiver has native data members or a shared cell path.
 * RU: Проверить, есть ли у получателя нативные поля или путь к общей ячейке. */
bool data_object(FVM_Context *context, const FVM_Object *object)
{
    const unsigned int kind = object->resource_kind;
    return kind == FVM_RESOURCE_STYXRPC_CELL_VIEW || kind == FVM_RESOURCE_ARRAY ||
        kind == FVM_RESOURCE_OBJECT || is_table(context, object);
}


/* EN: Authenticate the installed Async namespace by its native run entry.
 * RU: Удостоверить установленный Async по нативной функции run. */
bool is_async(FVM_Context *context, const FVM_Object *object)
{
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator run = object->methods.find("run");
    FVM_Value space;
    return own_value(context->global, "Async", space) == FVM_OK && space.type == FVM_VALUE_OBJECT &&
        space.object == object && run != object->methods.end() && run->second.callback == fvm_builtin_async_run;
}
}


/* EN: Restrict the Array bridge to supported native methods.
 * RU: Ограничить мост Array поддерживаемыми штатными методами. */
static bool array_method(const FVM_Value &name)
{
    const char *const methods[] = {"push", "pop", "shift", "unshift", "slice", "splice", "concat",
                                   "join", "reverse", "toString"};
    return member(name, methods);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result call_array_builtin(FVM_Context *context, FVM_Object *owner, const FVM_Value &name,
    unsigned int count, const FVM_Value *args, FVM_Value &out)
{
    if (!context->array_builtin_prototype || !array_method(name))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value method;
    const FVM_Result result = fvm_object_get_bytes(context, context->array_builtin_prototype,
        name.string, fvm_value_string_size(&name), &method);
    if (result != FVM_OK)
    {
        return result;
    }
    return method.type == FVM_VALUE_OBJECT ?
        fvm_function_invoke(context, method.object, owner, count, args, &out) : FVM_UNSUPPORTED;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool native_data_object(FVM_Context *context, const FVM_Object *object)
{
    return object && object->owner == context && data_object(context, object);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result native_class(FVM_Context *context, GlobalNative id, FVM_Value &out)
{
    if (id == NativeAsync)
    {
        FVM_Result result = own_value(context->global, "Async", out);
        if (result == FVM_NOT_FOUND)
        {
            result = fvm_async_install(context);
            if (result == FVM_OK)
            {
                result = own_value(context->global, "Async", out);
            }
        }
        if (result == FVM_OK && (out.type != FVM_VALUE_OBJECT || !is_async(context, out.object)))
        {
            return FVM_UNSUPPORTED;
        }
        return result;
    }
    const char *name;
    if (id == NativeTable)
    {
        if (!context->standard_library)
        {
            return FVM_UNSUPPORTED;
        }
        name = "Table";
    }
    else if (id == NativeChannel || id == NativeMutex)
    {
        const FVM_Result ready = fvm_extensions_install(context);
        if (ready != FVM_OK)
        {
            return ready;
        }
        name = id == NativeChannel ? "Channel" : "Mutex";
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Result result = own_value(context->global, name, out);
    if (result != FVM_OK)
    {
        return result;
    }
    if (out.type != FVM_VALUE_OBJECT || !out.object->constructable.callback ||
        (id == NativeTable && out.object->constructable.callback != fvm_limbo_new_table))
    {
        return FVM_UNSUPPORTED;
    }
    return FVM_OK;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool native_instance(FVM_Context *context, Type type, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
    {
        return false;
    }
    if (type == ChannelType)
    {
        return is_channel(context, value.object);
    }
    if (type == MutexType)
    {
        return value.object->resource_kind == FVM_RESOURCE_MUTEX && value.object->resource;
    }
    if (type == TaskType || type == TaskResultType)
    {
        const unsigned int kind = type == TaskType ? FVM_RESOURCE_AVM2_ASYNC_TASK : FVM_RESOURCE_AVM2_ASYNC_RESULT;
        return value.object->resource_kind == kind;
    }
    if (is_error_type(type))
    {
        return matches_error(value.object, type);
    }
    if (type == RefType)
    {
        return fvm_is_variable_ref(&value);
    }
    if (type == ArrayType)
    {
        return value.object->resource_kind == FVM_RESOURCE_ARRAY;
    }
    return type == TableType && is_table(context, value.object);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result construct_native(FVM_Context *context, const FVM_Value &klass,
                            unsigned int count, const FVM_Value *args, FVM_Value &out)
{
    if (klass.type != FVM_VALUE_OBJECT)
    {
        return FVM_ERROR;
    }
    const GlobalNative id = installed_class(context, klass.object);
    FVM_Value bound;
    const FVM_Result binding = native_class(context, id, bound);
    if (binding != FVM_OK || bound.object != klass.object)
    {
        return binding == FVM_OK ? FVM_ERROR : binding;
    }
    fvm_detail::vector<FVM_Value> terms;
    FVM_ValueVectorRootScope roots(context, terms);
    terms.reserve(count);
    for (unsigned int i = 0; i < count; ++i)
    {
        FVM_Value value = args[i];
        if (id == NativeChannel && value.type == FVM_VALUE_STRING)
        {
            /* The existing file/network constructors accept terminated mode and address strings. */
            if (std::memchr(value.string, 0, fvm_value_string_size(&value)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            const FVM_Result copied = fvm_value_to_string(context, &value, &value);
            if (copied != FVM_OK)
            {
                return copied;
            }
        }
        terms.push_back(value);
    }
    FVM_Object *object = 0;
    const FVM_Result result = fvm_function_construct(context, klass.object, count, count ? terms.begin() : 0, &object);
    if (result == FVM_OK)
    {
        fvm_value_undefined(&out);
        out.type = FVM_VALUE_OBJECT;
        out.object = object;
    }
    return result;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result construct_reference(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count == 1 || (count == 2 && args[0].type == FVM_VALUE_OBJECT &&
                      args[0].object && data_object(context, args[0].object)))
    {
        return fvm_capture_variable_ref(context, 0, static_cast<unsigned int>(count), args, &out, 0);
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result get_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || name.type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    FVM_Object *object = receiver.object;
    if (is_stage(context, receiver))
    {
        return read_stage(*object, name, out);
    }
    if (read_scene_object(context, receiver, name, out) == FVM_OK)
    {
        return FVM_OK;
    }
    if (fvm_is_variable_ref(&receiver) && matches(name, "value"))
    {
        return fvm_variable_ref_get(context, object, &out);
    }
    if (object->resource_kind == FVM_RESOURCE_ERROR)
    {
        if (matches(name, "errorID"))
        {
            if (own_value(object, "errorID", out) != FVM_OK && own_value(object, "code", out) != FVM_OK)
            {
                fvm_value_number(&out, 0);
            }
            return FVM_OK;
        }
        const char *const fields[] = {"message", "name", "code", "context"};
        if (member(name, fields))
        {
            return fvm_object_get_bytes(context, object, name.string, fvm_value_string_size(&name), &out);
        }
    }
    const char *const channel_properties[] = {"NOWAIT", "COPY", "SRECORD", "SRECORD_DATA"};
    const char *const mutex_properties[] = {"state", "origin"};
    const char *const task_result_properties[] = {"done", "status", "value"};
    if ((object->resource_kind == FVM_RESOURCE_MUTEX && member(name, mutex_properties)) ||
        (is_channel(context, object) && matches(name, "token")) ||
        (object->resource_kind == FVM_RESOURCE_AVM2_ASYNC_RESULT && member(name, task_result_properties)))
    {
        return fvm_object_get_bytes(context, object, name.string, fvm_value_string_size(&name), &out);
    }
    if (installed_class(context, object) == NativeChannel && member(name, channel_properties))
    {
        const fvm_detail::string key(name.string, fvm_value_string_size(&name));
        return own_value(object, key.c_str(), out);
    }
    if (data_object(context, object))
    {
        return fvm_object_get_bytes(context, object, name.string, fvm_value_string_size(&name), &out);
    }
    return FVM_UNSUPPORTED;
}


/* [GC:] EN: Store an explicit AS3 Ref in an ordinary Object or Array data slot.
 * The byte key still follows native indexed writes, watchers and readonly rules.
 * RU: Сохранить явный AS3 Ref в слоте данных обычного Object или Array.
 * Для ключа действуют правила индексов, наблюдателей и readonly. */
static FVM_Result store_reference(FVM_Context *context, FVM_Object *object, const FVM_Value &name,
                                  const FVM_Value &value)
{
    if (fvm_validate_value(context, &value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::string key;
    const FVM_Result status = fvm_property_key(name.string, fvm_value_string_size(&name), key);
    if (status != FVM_OK)
    {
        return status;
    }
    unsigned long index;
    return fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index) ?
        fvm_table_set_index(context, object, index, &value) : fvm_object_set_no_index(context, object, key, &value);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result set_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, const FVM_Value &value)
{
    if (receiver.type != FVM_VALUE_OBJECT || name.type != FVM_VALUE_STRING)
    {
        return FVM_UNSUPPORTED;
    }
    if (is_stage(context, receiver))
    {
        return write_stage(*receiver.object, name, value);
    }
    const FVM_Result constant = protect_core_constant(context, receiver, name);
    if (constant != FVM_NOT_FOUND)
    {
        return constant;
    }
    FVM_Value ignored;
    if (read_scene_object(context, receiver, name, ignored) == FVM_OK)
    {
        return raise_error(context, NativeReferenceError, "Scene and label properties are read-only",
            FVM_AVM2_READ_ONLY_ERROR);
    }
    if (fvm_is_variable_ref(&receiver) && matches(name, "value"))
    {
        return fvm_variable_ref_set(context, receiver.object, &value);
    }
    if (receiver.object->resource_kind == FVM_RESOURCE_ERROR && (matches(name, "message") || matches(name, "name")))
    {
        FVM_Value text = value;
        const FVM_Result result = coerce(context, text, StringType);
        return result == FVM_OK ? fvm_object_set_bytes(context, receiver.object, name.string,
            fvm_value_string_size(&name), &text) : result;
    }
    if ((receiver.object->resource_kind == FVM_RESOURCE_ARRAY || receiver.object->resource_kind == FVM_RESOURCE_OBJECT) &&
        fvm_is_variable_ref(&value))
    {
        return store_reference(context, receiver.object, name, value);
    }
    return data_object(context, receiver.object) ?
        fvm_object_set_bytes(context, receiver.object, name.string, fvm_value_string_size(&name), &value) :
        FVM_UNSUPPORTED;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result late_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key,
                      const FVM_Value *assigned, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return FVM_UNSUPPORTED;
    }
    if ((is_table(context, receiver.object) && fvm_avm1_raw_table_key(context, receiver, key)) ||
        fvm_avm1_cell_index(receiver, key))
    {
        const unsigned long index = static_cast<unsigned long>(key.number);
        return assigned ? fvm_table_set_index(context, receiver.object, index, assigned) :
            fvm_table_get_index(context, receiver.object, index, &out);
    }
    FVM_Value name = key;
    const FVM_Result status = coerce(context, name, StringType, true);
    if (status != FVM_OK)
    {
        return status;
    }
    return assigned ? set_native(context, receiver, name, *assigned) : get_native(context, receiver, name, out);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result call_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name,
                        unsigned int count, const FVM_Value *args, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || name.type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    const char *const channel[] = {"send", "recv", "close", "delete", "ready", "pending", "capacity",
                                   "waitingSenders", "waitingRecvs", "waitDirections"};
    const char *const mutex[] = {"set", "reset", "touch", "close"};
    const char *const table[] = {"isKey", "keys", "slice"};
    const char *const async[] = {"post", "cancel", "run"};
    const char *const task[] = {"poll", "cancel", "onDone"};
    FVM_Object *object = receiver.object;
    if (object->resource_kind == FVM_RESOURCE_ERROR && matches(name, "toString"))
    {
        return error_to_string(context, object, out);
    }
#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
    if (matches(name, "open") && installed_class(context, object) == NativeChannel)
    {
        return fvm_styxrpc_channel_open(context, count, args, &out);
    }
#endif
    if ((is_channel(context, object) && member(name, channel)) ||
        (object->resource_kind == FVM_RESOURCE_MUTEX && member(name, mutex)) ||
        (is_table(context, object) && member(name, table)) ||
        (object->resource_kind == FVM_RESOURCE_ARRAY && array_method(name)) ||
        (object->resource_kind == FVM_RESOURCE_AVM2_ASYNC_TASK && member(name, task)) ||
        (member(name, async) && is_async(context, object)))
    {
        return fvm_object_call_bytes(context, object, name.string, fvm_value_string_size(&name), count, args, &out);
    }
    return FVM_UNSUPPORTED;
}
}
