/* Copyright (c) 2026 bhgv
 * [GC:] EN: Build AVM2 data literals and resolve runtime keys on native data.
 * RU: Создавать литералы данных AVM2 и разрешать ключи нативных данных.
 */
#include "activation.hpp"
#include "array_instance.hpp"
#include "xml_value.hpp"
#include "library_dictionary.hpp"
#include "data_literals.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "../avm1/member_key.hpp"
#include "flashvm/execution.h"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "../core/numeric_constants.h"
#include "../gc/background/epoch.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/standard.h"
#include "flashvm/table.h"
#include <cmath>

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Allocate the native Object with its rooted prototype. Only an
 * empty literal can use the newborn reservation of the current epoch.
 * RU: Выделить нативный Object с удерживаемым прототипом. Резерв новых объектов
 * текущего прохода используется только для пустого литерала. */
FVM_Result create_object(FVM_Context *context, FVM_Object **out, bool newborn = false)
{
    const FVM_Result status = newborn ? fvm_gc_create_newborn(context, out) : fvm_object_create(context, out);
    if (status == FVM_OK)
    {
        (*out)->resource_kind = FVM_RESOURCE_OBJECT;
        (*out)->prototype = context->object_builtin_prototype;
    }
    return status;
}



/* [GC:] EN: Define one own member of a fresh literal. name and input remain
 * rooted on the stack. Use the existing counted string and numeric key rules.
 * RU: Задать собственный член нового литерала. name и input удерживает
 * стек. Использовать общие правила строковых и числовых ключей. */
FVM_Result literal_member(FVM_Context *context, FVM_Object *object, const FVM_Value &name,
                          const FVM_Value &input)
{
    FVM_Value member = name;
    FVM_Result status = coerce(context, member, StringType, true);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::string key;
    status = fvm_property_key(member.string, fvm_value_string_size(&member), key);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value value = input;
    if (input.type == FVM_VALUE_STRING)
    {
        status = fvm_value_to_string(context, &input, &value);
        if (status != FVM_OK)
        {
            return status;
        }
        value.metatable = input.metatable;
    }
    unsigned long index;
    if (fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index))
    {
        object->indexed[index] = value;
    }
    else
    {
        object->properties[key] = value;
    }
    return FVM_OK;
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::construct_array(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script_.context;
    unsigned long length = 0;
    bool length_only = false;
    const FVM_Result checked = array_arguments(context, count, args, length, length_only);
    if (checked != FVM_OK)
    {
        return checked;
    }
    if (!length_only)
    {
        return copy_arguments(count, args, out);
    }
    FVM_Object *array = 0;
    const FVM_Result status = fvm_array_create_like(context, 0, length, &array, true);
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(array);
    }
    return status;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::copy_arguments(size_t count, const FVM_Value *args, FVM_Value &out)
{
    return packed_array(script_.context, script_.work, count, args, out);
}


/* [GC:] EN/RU: See data_literals.hpp. / См. data_literals.hpp. */
FVM_Result packed_array(FVM_Context *context, FVM_ExecutionWorkScope &work, size_t count,
                        const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *array = 0;
    FVM_Result status = fvm_array_create_like(context, 0, static_cast<unsigned long>(count), &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, array);
    for (size_t i = 0; i < count; ++i)
    {
        status = work.step();
        if (status == FVM_OK)
        {
            status = fvm_array_store_own(context, array, static_cast<unsigned long>(i), args[i]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    out = fvm_movieclip_storage::object(array);
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::construct_object(size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count && args[0].type != FVM_VALUE_NULL && args[0].type != FVM_VALUE_UNDEFINED)
    {
        out = args[0];
        return FVM_OK;
    }
    FVM_Object *object = 0;
    const FVM_Result status = create_object(script_.context, &object);
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(object);
    }
    return status;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::data_literal(const Instruction &ins)
{
    FVM_Context *context = script_.context;
    const bool array = ins.opcode == NewArray;
    const size_t count = ins.arguments;
    const size_t width = array ? 1 : 2;
    const size_t first = stack_.size() - count * width;
    FVM_Object *object = NULL;
    FVM_Result status = array ? fvm_array_create_like(context, NULL, static_cast<unsigned long>(count), &object, true) :
        create_object(context, &object, !count);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, object);
    for (size_t i = 0; i < count; ++i)
    {
        status = script_.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const size_t slot = first + i * width;
        status = array ? fvm_array_store_own(context, object, static_cast<unsigned long>(i), stack_[slot]) :
            literal_member(context, object, stack_[slot], stack_[slot + 1]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    stack_.resize(first);
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    stack_.push_back(value);
    return FVM_OK;
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::delete_late_property(const FVM_Value &receiver, const FVM_Value &key, FVM_Value &value)
{
    const FVM_Result checked = check_property_receiver(receiver, &key);
    if (checked != FVM_OK)
    {
        return checked;
    }
    if (xml_value(script_.context, receiver))
    {
        XmlName name;
        FVM_Result result = XmlOperation(*this).selection_name(key, false, name, true);
        if (result == FVM_OK)
        {
            return XmlOperation(*this).update_selection(*receiver.object, name, 0, value);
        }
        return result;
    }
    if (dictionary_value(script_.context, receiver))
    {
        return remove_property(receiver, key, 0, value);
    }
    if (receiver.type == FVM_VALUE_OBJECT && receiver.object &&
        extension_table_instance(script_.context, receiver.object) && fvm_avm1_raw_table_key(script_.context, receiver, key))
    {
        return fvm_exec_delete_member(script_.context, &receiver, &key, &value);
    }
    FVM_Value name = key;
    const FVM_Result result = coerce(script_.context, name, StringType, true);
    if (result == FVM_OK)
    {
        const size_t klass = class_index(script_.movie, receiver);
        const TraitKey public_key = {script_.movie.public_namespace, name.string, fvm_value_string_size(&name)};
        const ClassMember *fixed = klass == FVM_AVM2_NO_CLASS ?
            named_member(script_.movie, instance(script_.movie, receiver).index, method_.lexical_class, public_key, AnyMember) :
            static_member(script_.movie, klass, method_.lexical_class, public_key, AnyMember);
        return remove_property(receiver, name, fixed, value);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::late_property(const Instruction &ins)
{
    const bool write = ins.opcode == SetPublicLate;
    const size_t first = stack_.size() - (write ? 3 : 2);
    FVM_Value value;
    const FVM_Value &receiver = stack_[first];
    const FVM_Value &key = stack_[first + 1];
    const FVM_Result result = public_property(ins, receiver, key, write ? &stack_.back() : 0, value);
    if (result == FVM_OK)
    {
        stack_.resize(first);
        if (!write)
        {
            stack_.push_back(value);
        }
    }
    return result;
}


/* EN/RU: See activation_property.inc. / См. activation_property.inc. */
FVM_Result Activation::public_property(const Instruction &ins, const FVM_Value &receiver, const FVM_Value &key,
                                       const FVM_Value *assigned, FVM_Value &value)
{
    unsigned long index;
    if (!assigned && ins.opcode == GetPublicLate && array_number_index(script_.context, receiver, key, index))
    {
        if (const FVM_Value *const cell = array_own_cell(*receiver.object, index))
        {
            value = *cell;
            return FVM_OK;
        }
        return fvm_table_get_index(script_.context, receiver.object, index, &value);
    }
    const bool write = assigned != 0;
    FVM_Result result;
    XmlName qualified;
    if (dictionary_value(script_.context, receiver))
    {
        /* EN: The receiver has already been resolved. Preserve the typed key even for QName.
         * RU: Получатель уже определён. Сохранить тип ключа даже для QName. */
        if (ins.opcode == DeletePublicLate)
        {
            dictionary_erase(*receiver.object, key);
            fvm_value_boolean(&value, 1);
            result = FVM_OK;
        }
        else
        {
            bool found = false;
            result = write ? dictionary_write(*receiver.object, key, *assigned) :
                dictionary_read(*receiver.object, key, value, found);
        }
    }
    else if (xml_qname(script_.context, key, qualified))
    {
        Property binding = Property();
        binding.runtime_name = true;
        Instruction operation = ins;
        operation.opcode = write ? SetQualifiedLate : ins.opcode == DeletePublicLate ?
            DeleteQualifiedLate : GetQualifiedLate;
        result = dispatch_qualified(operation, binding, receiver, &key, assigned, value);
    }
    else if (ins.opcode == DeletePublicLate)
    {
        result = delete_late_property(receiver, key, value);
    }
    else
    {
        result = access_late(receiver, key, assigned, value);
    }
    return result;
}
}
