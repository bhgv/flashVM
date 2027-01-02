/* Copyright (c) 2026 bhgv
 * EN: Execute accesses to linked AS3 methods, accessors and slots.
 * RU: Выполнять обращения к связанным методам, свойствам и слотам AS3.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "array_instance.hpp"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "external_classes.hpp"
#include "foreign_interfaces.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/property_key.hpp"
#include "../core/value_compare.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result has_dynamic(FVM_Object *storage, const FVM_Value &name, bool &present)
{
    fvm_detail::string key;
    const FVM_Result status = fvm_property_key(name.string, fvm_value_string_size(&name), key);
    if (status == FVM_OK)
    {
        present = storage->properties.get(key) ||
            (storage->resource_kind == FVM_RESOURCE_AVM2_INSTANCE && storage->accessors.find(key) != storage->accessors.end());
    }
    return status;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result capture_member_reference(FVM_Context *context, const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *object = args[0].object;
    const FVM_AVM2Movie *domain = fvm_avm2_class_domain(context, args[0]);
    const bool statics = domain != 0;
    if (!domain && object->resource_kind == FVM_RESOURCE_AVM2_INSTANCE)
    {
        domain = instance_domain(context, args[0]);
    }
    if (!domain)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Instance target = statics ? Instance() : instance(*domain, args[0]);
    const size_t klass = statics ? class_index(*domain, args[0]) : target.index;
    if (klass == FVM_AVM2_NO_CLASS || (!statics && (!target.storage || domain->classes[klass].base != NativeObject)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = args[0];
    values[1] = args[1];
    const FVM_Result converted = coerce(context, values[1], StringType, true);
    if (converted != FVM_OK)
    {
        return converted;
    }
    const FVM_Value &key = values[1];
    const TraitKey trait = {domain->public_namespace, key.string, fvm_value_string_size(&key)};
    const ClassMember *member = statics ? static_member(*domain, klass, FVM_AVM2_NO_CLASS, trait, AnyMember) :
        inherited_public_member(*domain, klass, trait, AnyMember);
    if (member)
    {
        if (member->binding != SlotBinding)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *storage = statics ? object : instance(*member->domain, args[0]).storage;
        return storage ? capture_field(*member->domain, *storage, member->target, out) : FVM_INVALID_ARGUMENT;
    }
    if (statics || domain->classes[klass].sealed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool own = false;
    const FVM_Result result = has_dynamic(target.storage, key, own);
    if (result != FVM_OK)
    {
        return result;
    }
    return own ? fvm_capture_variable_ref(context, 0, 2, values.begin(), &out, 0) : FVM_NOT_FOUND;
}


namespace
{


/* [GC:] EN: Run index with rooted receiver and args within the owner's limits. A direct
 * ABC call uses the first method environment registered by its declaring class.
 * RU: Вызвать index с удерживаемыми receiver и args в пределах бюджета владельца.
 * Прямой вызов ABC использует первую область метода, зарегистрированную его классом. */
FVM_Result invoke_script(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                         const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out,
                         bool direct = false)
{
    const Method &method = script.movie.methods[index];
    const FVM_Value *outer = 0;
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        if (!class_method_receiver(script.movie, index, receiver))
        {
            return FVM_ERROR;
        }
        if (direct)
        {
            outer = script.movie.classes[method.klass].scope.begin();
        }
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


/* EN: Choose the receiver's actual plan for a protected use, or the immediate parent for super.
 * RU: Выбрать реальный план получателя для защищённого доступа или ближайшего предка для super. */
ExternalBase protected_start(FVM_AVM2Movie &movie, const Property &binding, const FVM_Value &receiver,
                             size_t super_class)
{
    const ExternalBase absent = {0, FVM_AVM2_NO_CLASS};
    if (movie.protected_uris.empty())
    {
        return absent;
    }
    for (size_t i = 0; i < binding.name_count; ++i)
    {
        const size_t space = movie.member_names[binding.names + i].space;
        if (movie.protected_uris.find(space) != movie.protected_uris.end())
        {
            if (super_class != FVM_AVM2_NO_CLASS)
            {
                return parent_class(movie, super_class);
            }
            FVM_AVM2Movie *actual = instance_domain(movie.owner, receiver);
            const ExternalBase start = {actual, actual ? instance(*actual, receiver).index : FVM_AVM2_NO_CLASS};
            return start;
        }
    }
    return absent;
}
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result invoke_public_instance(FVM_Context *context, FVM_AVM2Movie &domain, const FVM_Value &receiver,
                                  const char *name, bool property, size_t count, const FVM_Value *args,
                                  size_t available, unsigned int depth, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const Instance target = instance(domain,receiver);
    if (!target.storage || target.index == FVM_AVM2_NO_CLASS || domain.owner != context ||
        domain.classes[target.index].base != NativeObject || (property && count > 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const TraitKey key = {domain.public_namespace,name,std::strlen(name)};
    const bool write = property && count;
    const ClassMember *member = inherited_public_member(domain,target.index,key,write ? WriteMember : ReadMember);
    if (!member || member->visibility != PublicMember || member->domain != &domain ||
        (member->binding == MethodBinding) == property)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *root = 0;
    const FVM_Result ready = fvm_movieclip_storage::private_object(domain.library,"root",root);
    if (ready != FVM_OK)
    {
        return ready;
    }
    Script script(context,domain,domain.classes[target.index].entry,root,work);
    if (property)
    {
        return retained_member(script,*member,receiver,write ? args : 0,available,depth,out);
    }
    return invoke_script(script,member->target,receiver,count,args,available,depth,out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::super_base(size_t instance_class, size_t &base) const
{
    if (!is_subclass(script_.movie, instance_class, method_.klass))
    {
        return raise_error(script_.context, NativeTypeError, "Incompatible super receiver", FVM_AVM2_COERCION_ERROR);
    }
    base = script_.movie.classes[method_.klass].base_class;
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::lookup_member(size_t klass, const Instance &target, const FVM_Value &receiver,
                                     const Property &binding, MemberAccess access, bool super, const ClassMember *&out)
{
    FVM_AVM2Movie &movie = script_.movie;
    const bool statics = klass != FVM_AVM2_NO_CLASS && !super;
    size_t first = statics ? klass : (target.storage ? target.index : FVM_AVM2_NO_CLASS);
    if (super)
    {
        const FVM_Result result = super_base(first, first);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const ExternalBase absent = {0, FVM_AVM2_NO_CLASS};
    const ExternalBase start = statics ? absent :
        protected_start(movie, binding, receiver, super ? method_.klass : FVM_AVM2_NO_CLASS);
    FVM_Result result = find_member(movie, first, method_.lexical_class, binding, access,
                                    out, statics, start.movie ? &start : 0);
    if (result == FVM_OK && !out && !statics && binding.member.type == FVM_VALUE_STRING)
    {
        const ExternalBase base = foreign_ancestor(movie, super ? method_.klass : first);
        if (base.movie)
        {
            const FVM_Value &name = binding.member;
            const TraitKey key = {base.movie->public_namespace, name.string, fvm_value_string_size(&name)};
            out = inherited_public_member(*base.movie, base.index, key, access);
        }
    }
    if (result == FVM_OK && !super && !statics && binding.member.type != FVM_VALUE_STRING &&
        (!out || out->visibility == PublicMember))
    {
        const ClassMember *implementation = 0;
        result = find_foreign_interface_member(movie, receiver, binding, access, script_.work, implementation);
        if (result == FVM_OK && implementation)
        {
            out = implementation;
        }
    }
    return result == FVM_ERROR ? raise_error(script_.context, NativeTypeError,
        "Ambiguous property binding", FVM_AVM2_AMBIGUOUS_BINDING_ERROR) : result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_script(size_t index, const FVM_Value &receiver, size_t count,
                                   const FVM_Value *args, FVM_Value &out, bool direct)
{
    return invoke_script(script_, index, receiver, count, args, available_, depth_ + 1, out, direct);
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
        if (target.storage && loader_instance(caller.context, EventType, receiver))
        {
            const FVM_Result intrinsic = assigned ? write_loader(caller.context, receiver, key, *assigned) :
                read_loader(caller.context, receiver, key, out);
            if (intrinsic != FVM_NOT_FOUND)
            {
                return intrinsic;
            }
        }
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
            (has_display_property(receiver.object, key, display_matches(receiver.object, MovieClipType),
                                  caller.movie.swf_version) ||
             (!assigned && has_display_method(receiver.object, key, caller.movie.swf_version))))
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
