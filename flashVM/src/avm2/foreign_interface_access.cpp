/* Copyright (c) 2026 bhgv
 * EN: Use retained interface contracts to check values and dispatch qualified methods across SWFs.
 * RU: Проверять значения и вызывать квалифицированные методы между SWF по сохранённым интерфейсам.
 */
#include "external_classes.hpp"
#include "foreign_interfaces.hpp"
#include "instance.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/value_compare.hpp"

namespace fvm_avm2
{
namespace
{
typedef fvm_detail::map<size_t, FVM_Value> NamespaceUris; /* Public namespace spellings in one plan. */
typedef fvm_detail::map<size_t, unsigned char> NamespaceKinds; /* Exact kinds of the retained spellings. */
typedef fvm_detail::map<TraitKey, ClassTraits> MemberTraits; /* Instance declarations indexed by qualified name. */


/* EN: Translate a qualified key to the contract plan, matching both ABC namespace kind and URI.
 * RU: Перенести квалифицированный ключ в план контракта, учитывая вид пространства ABC и URI. */
FVM_Result contract_key(const FVM_AVM2Movie &caller, const FVM_AVM2Movie &contract,
                        const TraitKey &key, FVM_ExecutionWorkScope &work, TraitKey &out)
{
    out = key;
    if (&caller == &contract)
    {
        return FVM_OK;
    }
    if (key.space == caller.public_namespace && contract.public_namespace)
    {
        out.space = contract.public_namespace;
        return FVM_OK;
    }
    const NamespaceUris::const_iterator uri = caller.proxy_uris.find(key.space);
    const NamespaceKinds::const_iterator kind = caller.namespace_kinds.find(key.space);
    if (uri == caller.proxy_uris.end() || kind == caller.namespace_kinds.end())
    {
        return FVM_NOT_FOUND;
    }
    for (NamespaceKinds::const_iterator candidate = contract.namespace_kinds.begin();
        candidate != contract.namespace_kinds.end(); ++candidate)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        if (candidate->second != kind->second)
        {
            continue;
        }
        const NamespaceUris::const_iterator spelling = contract.proxy_uris.find(candidate->first);
        if (spelling != contract.proxy_uris.end() && fvm_values_strict_equal(uri->second, spelling->second))
        {
            out.space = candidate->first;
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Resolve one contract side against the verified public implementation on the concrete receiver.
 * RU: Найти реализацию стороны контракта по точному открытому имени конкретного получателя. */
FVM_Result candidate(const FVM_AVM2Movie &caller, const ExternalBase &receiver, const ExternalBase &contract,
                      const TraitKey &key, MemberAccess access, FVM_ExecutionWorkScope &work, const ClassMember *&out)
{
    FVM_Result result = work.step();
    if (result != FVM_OK)
    {
        return result;
    }
    TraitKey translated;
    result = contract_key(caller, *contract.movie, key, work, translated);
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    const MemberTraits &members = contract.movie->classes[contract.index].instance.members;
    const MemberTraits::const_iterator required = members.find(translated);
    if (required == members.end())
    {
        return FVM_OK;
    }
    const bool write = access == WriteMember || (access == AnyMember && required->second.read.binding == NoBinding);
    const ClassMember &required_member = write ? required->second.write : required->second.read;
    if (required_member.binding == NoBinding)
    {
        return FVM_OK;
    }
    const MemberAccess side = write ? WriteMember : ReadMember;
    const ClassMember *member = 0;
    if (contract.movie == receiver.movie)
    {
        member = named_member(*receiver.movie, receiver.index, FVM_AVM2_NO_CLASS, translated, side);
    }
    if (!member)
    {
        member = inherited_public_member(*receiver.movie, receiver.index, key, side);
    }
    if (!member || member->binding != required_member.binding || (out && out != member))
    {
        return FVM_ERROR;
    }
    out = member;
    return FVM_OK;
}
}


/* EN/RU: See foreign_interfaces.hpp. / См. foreign_interfaces.hpp. */
bool matches_authored_type(const FVM_AVM2Movie &domain, const FVM_Value &value, size_t klass)
{
    const size_t local = instance(domain, value).index;
    if (matches_instance_type(domain, local, klass))
    {
        return true;
    }
    if (klass == FVM_AVM2_NO_CLASS || !domain.classes[klass].interface_type)
    {
        return false;
    }
    const FVM_AVM2Movie *actual = instance_domain(domain.owner, value);
    if (!actual || actual == &domain || !actual->external_interface_edges)
    {
        return false;
    }
    const size_t index = instance(*actual, value).index;
    if (index == FVM_AVM2_NO_CLASS)
    {
        return false;
    }
    const ExternalInterfaces &interfaces = actual->classes[index].external_interfaces;
    const ExternalBase definition = {const_cast<FVM_AVM2Movie *>(&domain), klass};
    return interfaces.find(definition) != interfaces.end();
}


/* EN/RU: See foreign_interfaces.hpp. / См. foreign_interfaces.hpp. */
FVM_Result find_foreign_interface_member(const FVM_AVM2Movie &caller, const FVM_Value &value,
                                         const Property &binding, MemberAccess access, FVM_ExecutionWorkScope &work,
                                         const ClassMember *&out)
{
    if (!binding.name_count || !caller.namespace_kinds.size())
    {
        return FVM_OK;
    }
    FVM_AVM2Movie *actual = instance_domain(caller.owner, value);
    const size_t index = actual ? instance(*actual, value).index : FVM_AVM2_NO_CLASS;
    if (index == FVM_AVM2_NO_CLASS)
    {
        return FVM_OK;
    }
    const ExternalBase receiver = {actual, index};
    const Class &klass = actual->classes[index];
    for (size_t k = 0; k < binding.name_count; ++k)
    {
        const TraitKey &key = caller.member_names[binding.names + k];
        if (caller.namespace_kinds.find(key.space) == caller.namespace_kinds.end())
        {
            continue;
        }
        const ExternalInterfaces &interfaces = klass.external_interfaces;
        for (ExternalInterfaces::const_iterator i = interfaces.begin(); i != interfaces.end(); ++i)
        {
            const FVM_Result result = candidate(caller, receiver, i->first, key, access, work, out);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (actual != &caller)
        {
            typedef fvm_detail::map<size_t, unsigned char> Interfaces;
            for (Interfaces::const_iterator i = klass.interfaces.begin(); i != klass.interfaces.end(); ++i)
            {
                const ExternalBase declaration = {actual, i->first};
                const FVM_Result result = candidate(caller, receiver, declaration, key, access, work, out);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
    }
    return FVM_OK;
}
}
