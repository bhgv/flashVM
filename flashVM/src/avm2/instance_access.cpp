/* Copyright (c) 2026 bhgv
 * EN: Execute accesses to linked AS3 methods, accessors and slots.
 * RU: Выполнять обращения к связанным методам, свойствам и слотам AS3.
 */
#include "activation.hpp"
#include "bound_method.hpp"
#include "instance.hpp"
#include "../core/value_compare.hpp"
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::read_member(const ClassMember &member, const FVM_Value &receiver,
                                   FVM_Object *storage, FVM_Value &out)
{
    if (member.binding == MethodBinding)
    {
        return bind_method(script_, member.target, receiver, out);
    }
    if (member.binding == GetterBinding)
    {
        return call_script(member.target, receiver, 0, 0, out);
    }
    return read_field(script_.movie, storage, member.target, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::write_member(const ClassMember &member, const FVM_Value &receiver, FVM_Object *storage,
                                    const FVM_Value &value, bool init)
{
    if (member.binding == SetterBinding)
    {
        FVM_Value ignored;
        return call_script(member.target, receiver, 1, &value, ignored);
    }
    if (init && storage->resource_kind == FVM_RESOURCE_AVM2_CLASS)
    {
        const size_t klass = class_index(script_.movie, receiver);
        init = klass != FVM_AVM2_NO_CLASS && &method_ == &script_.movie.methods[script_.movie.classes[klass].static_init];
        const Slot &field = script_.movie.fields[member.target].slot;
        if (init && field.constant && field.initialized)
        {
            // EN: Flex debug builds can also emit initproperty for a trait literal.
            // RU: Отладочная сборка Flex может повторить литерал поля через initproperty.
            const FVM_Value *current = stored_field(storage, member.target);
            if (current && current->type == value.type &&
                (value.type == FVM_VALUE_NUMBER ?
                    !std::memcmp(&current->number, &value.number, sizeof(value.number)) :
                    fvm_values_strict_equal(*current, value)))
            {
                return FVM_OK;
            }
        }
    }
    return set_field(script_.movie, storage, member.target, value, init);
}
}
