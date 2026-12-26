/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert AVM2 objects through public methods on the active call stack.
 * RU: Преобразовывать объекты AVM2 через публичные методы активного стека вызовов.
 */
#include "native_library.hpp"
#include "activation.hpp"
#include "vector_value.hpp"
#include "url_variables.hpp"
#include "xml_value.hpp"
#include "abc_ids.h"
#include "array_instance.hpp"
#include "byte_array.hpp"
#include "bitmap.hpp"
#include "matrix.hpp"
#include "vector3d.hpp"
#include "core_members.hpp"
#include "date.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "reflection.hpp"
#include "runtime_globals.hpp"
#include "regexp.hpp"
#include "scalar_classes.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/execution.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Format the intrinsic text for a same-context receiver and its authored class.
 * RU: Сформировать встроенное строковое представление receiver и его авторского класса. */
FVM_Result default_text(Script &script, const FVM_Value &receiver, const Instance &target,
                        const FVM_Value &to_string, FVM_Value &out)
{
    FVM_Object *object = receiver.object;
    if (object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        return call_array_builtin(script.context, object, to_string, 0, 0, out);
    }
    if (regex_pattern(script.context, receiver))
    {
        return format_regexp(script, receiver, out);
    }
    if (object->resource_kind == FVM_RESOURCE_ERROR)
    {
        return error_to_string(script.context, object, out);
    }
    if (object->resource_kind == FVM_RESOURCE_AVM2_MATRIX3D)
    {
        return fvm_value_string(&out, "[object Matrix3D]");
    }
    if (object->resource_kind == FVM_RESOURCE_AVM2_PROJECTION)
    {
        return fvm_value_string(&out, "[object PerspectiveProjection]");
    }
    if (object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION)
    {
        return fvm_value_string(&out, "function Function() {}");
    }
    if (global_entry(script, receiver) != FVM_AVM2_NO_ENTRY)
    {
        return fvm_value_string(&out, "[object global]");
    }
    const size_t index = target.storage ? target.index : class_index(script.movie, receiver);
    const GlobalNative builtin = builtin_class_id(script.context, receiver);
    const char *prefix = "[object ";
    FVM_Value name;
    if (builtin != NoNative)
    {
        const FVM_Result result = builtin_class_local_name(builtin, name);
        if (result != FVM_OK)
        {
            return result == FVM_NOT_FOUND ? fvm_value_string(&out, "[object Object]") : result;
        }
        prefix = "[class ";
    }
    else if (index == FVM_AVM2_NO_CLASS)
    {
        if (object->resource_kind != FVM_RESOURCE_MOVIECLIP && object->resource_kind != FVM_RESOURCE_AVM2_STAGE &&
            object->resource_kind != FVM_RESOURCE_AVM2_LOADER_INFO)
        {
            return fvm_value_string(&out, "[object Object]");
        }
        const FVM_Result result = object_class_name(script, receiver, name);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        name = script.movie.classes[index].name;
        if (!target.storage)
        {
            prefix = "[class ";
        }
    }

    const size_t size = fvm_value_string_size(&name);
    const size_t start = std::strlen(prefix);
    fvm_detail::vector<char> text(start + size + 1);
    std::memcpy(text.begin(), prefix, start);
    std::memcpy(text.begin() + start, name.string, size);
    text.back() = ']';
    const FVM_Result result = fvm_value_string_bytes(&out, text.begin(), text.size());
    return fvm_native_result(script.context, result, &out);
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::primitive_member(const FVM_Value &receiver, const Instance &target,
                                         const FVM_Value &name, FVM_Value &out, bool &found)
{
    const TraitKey key = {script_.movie.public_namespace, name.string, fvm_value_string_size(&name)};
    const ClassMember *member = named_member(script_.movie, target.index, method_.lexical_class, key, ReadMember);
    FVM_Value callable;
    found = member != 0;
    ByteArray *bytes = byte_array(script_.context, receiver);
    if (library_value_id(script_.context, receiver) != NoNative && core_name(name, "toString") &&
        library_method_arity(script_.context, receiver, name) != FVM_AVM2_NO_METHOD)
    {
        found = true;
        const FVM_Result status = read_core_property(receiver, name, callable);
        return status == FVM_OK ? call_value(callable, receiver, 0, 0, out) : status;
    }
    VectorValue *vector = vector_value(script_.context, receiver);
    if (vector && core_name(name, "toString"))
    {
        found = true;
        return VectorOperation(*this).sequence(receiver, *vector, name, 0, 0, out);
    }
    if (bytes && core_name(name, "toString"))
    {
        found = true;
        return ByteArrayOperation(*this).method(*bytes, name, 0, 0, out);
    }
    FVM_Object *date = fvm_date_calendar::native(script_.context, receiver);
    if (date)
    {
        found = true;
        return DateOperation(*this).method(*date, name, 0, 0, out);
    }
    if (member && member->binding == MethodBinding)
    {
        return call_script(member->target, receiver, 0, 0, out);
    }
    if (!member && core_name(name, "toString") &&
        (loader_instance(script_.context, EventType, receiver) || matrix_value(script_.context, receiver) ||
         vector3d_value(script_.context, receiver) ||
         bitmap_arity(bitmap_value_type(script_.context, receiver), name) != FVM_AVM2_NO_METHOD))
    {
        found = true;
        return call_late_property(receiver, name, 0, 0, out);
    }
    FVM_Result status = FVM_NOT_FOUND;
    if (member)
    {
        status = read_member(*member, receiver, target.storage, callable);
    }
    else if (target.storage)
    {
        status = read_dynamic(array_instance_fields(receiver.object) ? receiver.object : target.storage, name, callable);
    }
    else if (url_variables(script_.context, receiver) && core_name(name, "toString"))
    {
        status = read_core_property(receiver, name, callable);
    }
    else if (receiver.object->resource_kind == FVM_RESOURCE_ARRAY || receiver.object->resource_kind == FVM_RESOURCE_OBJECT)
    {
        status = read_dynamic(receiver.object, name, callable);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    found = true;
    if (callable.type != FVM_VALUE_OBJECT || !callable.object ||
        callable.object->resource_kind != FVM_RESOURCE_AVM2_FUNCTION)
    {
        return raise_error(script_.context, NativeTypeError, "Conversion member is not callable", FVM_AVM2_NONCALLABLE_ERROR);
    }
    return call_value(callable, receiver, 0, 0, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::primitive(const FVM_Value &receiver, bool string_first, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT)
    {
        out = receiver;
        return FVM_OK;
    }
    if (!receiver.object || receiver.object->owner != script_.context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope root(script_.context, receiver.object);
    if (xml_value(script_.context, receiver))
    {
        return xml_format(*receiver.object, false, script_.work, out);
    }
    const Instance target = instance(script_.movie, receiver);
    FVM_Value name[2];
    fvm_value_string(name, "valueOf");
    fvm_value_string(name + 1, "toString");
    for (size_t i = 0; i < 2; ++i)
    {
        const bool stringify = string_first == (i == 0);
        const FVM_Value &key = name[stringify ? 1 : 0];
        bool found;
        const FVM_Result status = primitive_member(receiver, target, key, out, found);
        if (!found && status == FVM_NOT_FOUND)
        {
            if (stringify)
            {
                return default_text(script_, receiver, target, key, out);
            }
        }
        else if (status != FVM_OK || out.type != FVM_VALUE_OBJECT)
        {
            return status;
        }
    }
    return raise_error(script_.context, NativeTypeError, "Cannot convert object to primitive", FVM_AVM2_PRIMITIVE_ERROR);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::coerce_operand(FVM_Value &operand, Type type, size_t klass, bool explicit_string)
{
    if (type == ApplicationClassType)
    {
        FVM_AVM2Movie *domain = 0;
        const FVM_Result resolved = resolve_application_class(script_, klass, available_, depth_ + 1, domain, klass);
        if (resolved != FVM_OK)
        {
            return resolved;
        }
        const FVM_Result status = coerce_linked(*domain, operand, ClassInstanceType, klass);
        return status == FVM_ERROR ?
            raise_error(script_.context, NativeTypeError, "Incompatible value for linked class", FVM_AVM2_COERCION_ERROR) :
            status;
    }
    if (operand.type == FVM_VALUE_OBJECT && type >= NumberType && type <= StringType)
    {
        fvm_detail::vector<FVM_Value> value(1);
        FVM_ValueVectorRootScope root(script_.context, value);
        FVM_Result status = primitive(operand, type == StringType, value[0]);
        if (status == FVM_OK)
        {
            status = coerce(script_.context, value[0], type, type == StringType);
        }
        if (status == FVM_OK)
        {
            operand = value[0];
        }
        return status;
    }
    return explicit_string ? coerce(script_.context, operand, StringType, true) :
        coerce_linked(script_.movie, operand, type, klass);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::cast_native_reference(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count != 1)
    {
        return raise_error(script_.context, NativeArgumentError, "Class cast expects one value", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    out = args[0];
    const FVM_Result result = coerce_operand(out, core_class_type(id), FVM_AVM2_NO_CLASS);
    return result == FVM_ERROR ?
        raise_error(script_.context, NativeTypeError, "Incompatible value for native class", FVM_AVM2_COERCION_ERROR) : result;
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::scalar_class_call(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const Type type = core_class_type(id);
    if (!count)
    {
        return scalar_class_default(type, out);
    }
    out = args[0];
    return coerce_operand(out, type, FVM_AVM2_NO_CLASS, type == StringType);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::trace_values(size_t count, const FVM_Value *args)
{
    FVM_Context *context = script_.context;
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? (size_t)configured : (size_t)FVM_SWF_DEFAULT_LIMIT;
    fvm_detail::vector<char> line;
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value text = args[i];
        FVM_Result result = coerce_operand(text, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t length = fvm_value_string_size(&text);
        const size_t space = i ? 1 : 0;
        const size_t start = line.size();
        if (space > limit - start || length > limit - start - space)
        {
            return FVM_OUT_OF_MEMORY;
        }
        line.resize(start + space + length);
        if (space)
        {
            line[start] = ' ';
        }
        if (length)
        {
            std::memcpy(line.begin() + start + space, text.string, length);
        }
    }
    FVM_Value text;
    const FVM_Result result = fvm_value_string_bytes(&text, line.begin(), line.size());
    return result == FVM_OK ? fvm_exec_trace(context, &text) : result;
}
}
