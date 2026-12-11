/* Copyright (c) 2026 bhgv
 * [GC:] EN: Build AVM2 data literals and resolve runtime keys on native data.
 * RU: Создавать литералы данных AVM2 и разрешать ключи нативных данных.
 */
#include "activation.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/standard.h"

namespace fvm_avm2
{
namespace
{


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
FVM_Result Activation::data_literal(const Instruction &ins)
{
    FVM_Context *context = script_.context;
    const bool array = ins.opcode == NewArray;
    const size_t count = ins.arguments;
    const size_t width = array ? 1 : 2;
    const size_t first = stack_.size() - count * width;
    FVM_Object *object = NULL;
    FVM_Result status = array ? fvm_array_create_like(context, NULL, static_cast<unsigned long>(count), &object, true) :
        fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, object);
    if (!array)
    {
        object->resource_kind = FVM_RESOURCE_OBJECT;
        object->prototype = context->object_builtin_prototype;
    }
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


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::late_property(const Instruction &ins)
{
    const bool read = ins.opcode == GetPublicLate;
    const size_t first = stack_.size() - (read ? 2 : 3);
    FVM_Value value;
    const FVM_Value &receiver = stack_[first];
    const FVM_Value &key = stack_[first + 1];
    const size_t klass = class_index(script_.movie, receiver);
    FVM_Result status;
    if (klass == FVM_AVM2_NO_CLASS)
    {
        status = late_native(script_.context, receiver, key, read ? NULL : &stack_.back(), value);
    }
    else
    {
        FVM_Value name = key;
        status = coerce(script_.context, name, StringType, true);
        if (status != FVM_OK)
        {
            return status;
        }
        const TraitKey public_key = {script_.movie.public_namespace, name.string, fvm_value_string_size(&name)};
        const ClassMember *member = static_member(script_.movie, klass, method_.lexical_class, public_key,
                                                   read ? ReadMember : WriteMember);
        if (!member)
        {
            return FVM_NOT_FOUND;
        }
        status = read ? read_member(*member, receiver, receiver.object, value) :
            write_member(*member, receiver, receiver.object, stack_.back(), false);
    }
    if (status == FVM_OK)
    {
        stack_.resize(first);
        if (read)
        {
            stack_.push_back(value);
        }
    }
    return status;
}
}
