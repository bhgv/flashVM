/* Copyright (c) 2026 bhgv
 * EN: Dispatch approved AS3 names to the existing Channel, Mutex, Table and trace implementations.
 * RU: Направлять поддерживаемые имена AS3 в существующие реализации Channel, Mutex, Table и trace.
 */
#include "native_library.hpp"
#include "slot_records.hpp"
#include "host_bindings.hpp"
#include "activation.hpp"
#include "activation_slots.hpp"
#include "function_constructor.hpp"
#include "text_field.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "object_properties.hpp"
#include "filters.hpp"
#include "instance.hpp"
#include "scalar_classes.hpp"
#include "channel_bindings.hpp"
#include "timeline_scenes.hpp"
#include "stage.hpp"
#include "../avm1/member_key.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/property_key.hpp"
#include "../core/native_extension_namespace.h"
#include "../standard/base_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/limbo_values.hpp"
#include "../standard/movieclip_storage.hpp"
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


/* EN: Test whether the receiver has native data members or a shared cell path.
 * RU: Проверить, есть ли у получателя нативные поля или путь к общей ячейке. */
bool data_object(FVM_Context *context, const FVM_Object *object)
{
    const unsigned int kind = object->resource_kind;
    return kind == FVM_RESOURCE_STYXRPC_CELL_VIEW || kind == FVM_RESOURCE_ARRAY ||
        kind == FVM_RESOURCE_OBJECT || kind == FVM_RESOURCE_AVM2_URL_VARIABLES || extension_table_instance(context, object);
}


}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool native_data_object(FVM_Context *context, const FVM_Object *object)
{
    return object && object->owner == context && data_object(context, object);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result native_class(FVM_Context *context, GlobalNative id, FVM_Value &out)
{
    if (id == NativeExtensions)
    {
        const FVM_Result result = own_value(context->global, FVM_NATIVE_EXTENSION_NAMESPACE_NAME, out);
        if (result == FVM_NOT_FOUND)
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        return out.type == FVM_VALUE_OBJECT && out.object && out.object->owner == context &&
            out.object->resource_kind == FVM_RESOURCE_OBJECT ? FVM_OK : FVM_UNSUPPORTED;
    }
    if (id == NativeStyxTerminal)
    {
        const FVM_Result result = own_value(context->global, "styxTerminal", out);
        if (result == FVM_NOT_FOUND)
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        return result;
    }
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
        if (result == FVM_OK && (out.type != FVM_VALUE_OBJECT || !extension_async_namespace(context, out.object)))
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
    if (type >= BitmapFilterType && type <= DisplacementMapFilterType)
    {
        if (type == BitmapFilterType && library_value_id(context, value) == NativeShaderFilter)
        {
            return true;
        }
        const GlobalNative id = filter_value_id(context, value);
        return id != NoNative && (type == BitmapFilterType || type == core_class_type(id));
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
    return type == TableType && extension_table_instance(context, value.object);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result construct_native(FVM_Context *context, const FVM_Value &klass,
                            unsigned int count, const FVM_Value *args, FVM_Value &out)
{
    const GlobalNative id = klass.type == FVM_VALUE_OBJECT && klass.object ?
        installed_extension_class(context, klass.object) : NoNative;
    if (id == NoNative)
    {
        return raise_error(context, NativeTypeError, "Instantiation attempted on a non-constructor.",
            FVM_AVM2_NOT_A_CONSTRUCTOR_ERROR);
    }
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
    if (count == 1)
    {
        return fvm_capture_variable_ref(context, 0, static_cast<unsigned int>(count), args, &out, 0);
    }
    if (count != 2 || args[0].type != FVM_VALUE_OBJECT || !args[0].object || args[0].object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (args[0].object->resource_kind == FVM_RESOURCE_AVM2_ACTIVATION)
    {
        return capture_activation_ref(context, *args[0].object, args[1], out);
    }
    return data_object(context, args[0].object) ?
        fvm_capture_variable_ref(context, 0, static_cast<unsigned int>(count), args, &out, 0) :
        capture_member_reference(context, args, out);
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
        return read_stage(*object, 0, name, out);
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
    if (has_extension_field(context, receiver, name))
    {
        return fvm_object_get_bytes(context, object, name.string, fvm_value_string_size(&name), &out);
    }
    if (installed_extension_class(context, object) == NativeChannel && member(name, channel_properties))
    {
        const fvm_detail::string key(name.string, fvm_value_string_size(&name));
        return own_value(object, key.c_str(), out);
    }
    if (object->resource_kind == FVM_RESOURCE_TEXT_FORMAT)
    {
        return read_text_format(*object, name, out);
    }
    if (data_object(context, object))
    {
        return fvm_object_get_bytes(context, object, name.string, fvm_value_string_size(&name), &out);
    }
    return FVM_UNSUPPORTED;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_extension_field(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return false;
    }
    FVM_Object *object = receiver.object;
    const char *const mutex_properties[] = {"state", "origin"};
    const char *const task_result_properties[] = {"done", "status", "value"};
    return (fvm_is_variable_ref(&receiver) && matches(name, "value")) ||
        (object->resource_kind == FVM_RESOURCE_MUTEX && member(name, mutex_properties)) ||
        (is_channel(context, object) && matches(name, "token")) ||
        (object->resource_kind == FVM_RESOURCE_AVM2_ASYNC_RESULT && member(name, task_result_properties));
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
    if (receiver.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION && matches(name, "prototype"))
    {
        return write_function_instance_prototype(context, *receiver.object, value);
    }
    const FVM_Result library = write_library_member(context, receiver, name, value);
    if (library != FVM_NOT_FOUND)
    {
        return library;
    }
    const FVM_Result record = write_record(context, receiver, name, value);
    if (record != FVM_NOT_FOUND)
    {
        return record;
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
FVM_Result late_native(Script &script, const FVM_Value &receiver, const FVM_Value &key,
                      const FVM_Value *assigned, FVM_Value &out)
{
    FVM_Context *context = script.context;
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return FVM_UNSUPPORTED;
    }
    if ((extension_table_instance(context, receiver.object) && fvm_avm1_raw_table_key(context, receiver, key)) ||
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
    if (assigned)
    {
        return set_native(context, receiver, name, *assigned);
    }
    FVM_Result read = read_extension_method(script, receiver, name, out);
    if (read == FVM_NOT_FOUND)
    {
        read = read_object_property(script, receiver, name, out);
    }
    return read == FVM_NOT_FOUND ? get_native(context, receiver, name, out) : read;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result call_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name,
                        unsigned int count, const FVM_Value *args, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || name.type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    FVM_Object *object = receiver.object;
    if (object->resource_kind == FVM_RESOURCE_ERROR)
    {
        if (matches(name, "toString"))
        {
            return error_to_string(context, object, out);
        }
        if (matches(name, "getStackTrace"))
        {
            if (count)
            {
                return raise_error(context, NativeArgumentError, "getStackTrace expects no arguments",
                    FVM_AVM2_ARGUMENT_COUNT_ERROR);
            }
            out = fvm_movieclip_storage::object(0);
            return FVM_OK;
        }
    }
    bool synthetic;
    const size_t arity = extension_method_arity(context, object, name, synthetic);
#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
    if (synthetic)
    {
        return fvm_styxrpc_channel_open(context, count, args, &out);
    }
#endif
    if (arity != FVM_AVM2_NO_METHOD || (object->resource_kind == FVM_RESOURCE_ARRAY && native_array_method(name)))
    {
        return fvm_object_call_bytes(context, object, name.string, fvm_value_string_size(&name), count, args, &out);
    }
    return FVM_UNSUPPORTED;
}
}
