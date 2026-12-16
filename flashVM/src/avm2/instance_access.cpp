/* Copyright (c) 2026 bhgv
 * EN: Execute accesses to linked AS3 methods, accessors and slots.
 * RU: Выполнять обращения к связанным методам, свойствам и слотам AS3.
 */
#include "activation.hpp"
#include "array_instance.hpp"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "external_classes.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "../core/value_compare.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Run index from script's movie with its lexical scopes, receiver and arguments.
 * Use the owner's shared limits and propagate initialization and execution failures.
 * RU: Вызвать index из фильма script с его областями, получателем и аргументами.
 * Использовать общие ограничения владельца и вернуть ошибки инициализации и выполнения. */
FVM_Result invoke_script(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                         const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out)
{
    const Method &method = script.movie.methods[index];
    const FVM_Value *outer = 0;
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        if (!class_method_receiver(script.movie, index, receiver))
        {
            return FVM_ERROR;
        }
        outer = script.movie.classes[method.klass].scope.begin();
    }
    if (method.entry == script.index)
    {
        return Activation::invoke(script, index, receiver, count, args, available, depth, out, outer);
    }
    FVM_Value global;
    const FVM_Result result = script.resolve(method.entry, available, depth, global);
    if (result != FVM_OK)
    {
        return result;
    }
    Script owner(script.context, script.movie, method.entry, script.root, script.work);
    return Activation::invoke(owner, index, receiver, count, args, available, depth, out, outer);
}


/* EN: Access a fixed declaration using the receiving instance's storage in the declaring plan.
 * RU: Обратиться к фиксированному члену через хранилище экземпляра в объявившем его плане. */
FVM_Result retained_member(Script &caller, const ClassMember &member, const FVM_Value &receiver,
                           const FVM_Value *assigned, size_t available, unsigned int depth, FVM_Value &out)
{
    FVM_AVM2Movie &domain = *member.domain;
    const size_t token = class_index(domain, receiver);
    const Instance target = token == FVM_AVM2_NO_CLASS ? instance(domain, receiver) : Instance();
    FVM_Object *storage = token == FVM_AVM2_NO_CLASS ? target.storage : receiver.object;
    if (!storage)
    {
        return FVM_ERROR;
    }
    if (!assigned && member.binding == SlotBinding)
    {
        return read_field(domain, storage, member.target, out);
    }
    FVM_Object *root = 0;
    const FVM_Result status = fvm_movieclip_storage::private_object(domain.library, "root", root);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t klass = token == FVM_AVM2_NO_CLASS ? target.index : token;
    Script owner(caller.context, domain, domain.classes[klass].entry, root, caller.work);
    if (member.binding == MethodBinding)
    {
        return bind_method(owner, member.target, receiver, out);
    }
    if (member.binding == GetterBinding || member.binding == SetterBinding)
    {
        return invoke_script(owner, member.target, receiver, assigned ? 1U : 0U, assigned, available, depth, out);
    }
    if (domain.fields[member.target].slot.constant)
    {
        return raise_error(caller.context, NativeReferenceError, "Cannot write read-only property", FVM_AVM2_READ_ONLY_ERROR);
    }
    return set_field(owner, storage, member.target, *assigned, false);
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_script(size_t index, const FVM_Value &receiver, size_t count,
                                   const FVM_Value *args, FVM_Value &out)
{
    return invoke_script(script_, index, receiver, count, args, available_, depth_ + 1, out);
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result access_foreign_member(Script &caller, const FVM_Value &receiver, const FVM_Value &key,
                                 const FVM_Value *assigned, size_t available, unsigned int depth, FVM_Value &out)
{
    if (key.type != FVM_VALUE_STRING || receiver.type != FVM_VALUE_OBJECT)
    {
        return FVM_NOT_FOUND;
    }
    FVM_AVM2Movie *domain = fvm_avm2_class_domain(caller.context, receiver);
    const bool statics = domain != 0;
    if (!statics)
    {
        domain = instance_domain(caller.context, receiver);
    }
    if (!domain || domain == &caller.movie)
    {
        return FVM_NOT_FOUND;
    }
    const Instance target = statics ? Instance() : instance(*domain, receiver);
    const size_t klass = statics ? class_index(*domain, receiver) : target.index;
    if (klass == FVM_AVM2_NO_CLASS)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result step = caller.work.step();
    if (step != FVM_OK)
    {
        return step;
    }
    const TraitKey public_key = {domain->public_namespace, key.string, fvm_value_string_size(&key)};
    const MemberAccess access = assigned ? WriteMember : ReadMember;
    const ClassMember *member = statics ?
        static_member(*domain, klass, FVM_AVM2_NO_CLASS, public_key, access) :
        inherited_public_member(*domain, klass, public_key, access);
    if (!member)
    {
        const ClassMember *fixed = statics ?
            static_member(*domain, klass, FVM_AVM2_NO_CLASS, public_key, AnyMember) :
            inherited_public_member(*domain, klass, public_key, AnyMember);
        if (fixed)
        {
            return raise_error(caller.context, NativeReferenceError, "Property access is prohibited",
                assigned ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_WRITE_ONLY_ERROR);
        }
        const Class &definition = domain->classes[klass];
        if (!target.storage || definition.sealed || definition.base == NativeProxy || array_instance_fields(receiver.object))
        {
            return FVM_NOT_FOUND;
        }
        if (loader_instance(caller.context, DisplayObjectType, receiver) &&
            (has_display_property(receiver.object, key, display_matches(receiver.object, MovieClipType)) ||
             (!assigned && has_display_method(receiver.object, key))))
        {
            return FVM_NOT_FOUND;
        }
        return assigned ? write_dynamic(caller.context, target.storage, key, *assigned) :
            read_dynamic(target.storage, key, out);
    }
    return retained_member(caller, *member, receiver, assigned, available, depth, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::read_member(const ClassMember &member, const FVM_Value &receiver,
                                   FVM_Object *storage, FVM_Value &out)
{
    if (member.domain != &script_.movie)
    {
        return retained_member(script_, member, receiver, 0, available_, depth_ + 1, out);
    }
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
FVM_Result Activation::call_member(const ClassMember &member, const FVM_Value &receiver, size_t count,
                                   const FVM_Value *args, FVM_Value &out)
{
    if (member.domain == &script_.movie)
    {
        return call_script(member.target, receiver, count, args, out);
    }
    FVM_AVM2Movie &domain = *member.domain;
    FVM_Object *root = 0;
    const FVM_Result status = fvm_movieclip_storage::private_object(domain.library, "root", root);
    if (status != FVM_OK)
    {
        return status;
    }
    Script owner(script_.context, domain, domain.methods[member.target].entry, root, script_.work);
    return invoke_script(owner, member.target, receiver, count, args, available_, depth_ + 1, out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::write_member(const ClassMember &member, const FVM_Value &receiver, FVM_Object *storage,
                                    const FVM_Value &value, bool init)
{
    if (member.domain != &script_.movie)
    {
        FVM_Value ignored;
        return retained_member(script_, member, receiver, &value, available_, depth_ + 1, ignored);
    }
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
    return set_field(script_, storage, member.target, value, init);
}
}
