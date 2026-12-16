/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve imported interface identities and verify their concrete public implementations.
 * RU: Сохранять идентичность импортированных интерфейсов и проверять их открытые реализации.
 */
#include "external_classes.hpp"
#include "foreign_interfaces.hpp"
#include "prepare.hpp"

namespace fvm_avm2
{


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
bool ExternalBase::operator==(const ExternalBase &other) const
{
    return movie == other.movie && index == other.index;
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
unsigned long hash_key(const ExternalBase &definition)
{
    const uintptr_t identity = reinterpret_cast<uintptr_t>(definition.movie);
    return fvm_detail::hash_key(static_cast<unsigned long>(identity ^ definition.index));
}


namespace
{


/* EN: Add one exact interface and charge the retained entry and the duplicate check.
 * RU: Добавить точный интерфейс с учётом памяти записи и проверки повторов. */
FVM_Result retain(Linker &linker, Class &klass, const ExternalBase &definition, bool direct)
{
    if (!linker.lookup_budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    --linker.lookup_budget;
    const ExternalInterfaces::iterator entry = klass.external_interfaces.find(definition);
    if (entry != klass.external_interfaces.end())
    {
        if (direct && entry->second)
        {
            return FVM_INVALID_ARGUMENT;
        }
        entry->second = static_cast<unsigned char>(entry->second || direct);
        return FVM_OK;
    }
    const size_t retained = plan_size(linker.movie);
    if (retained > linker.limit || sizeof(ExternalInterfaces::entry) > linker.limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    klass.external_interfaces[definition] = static_cast<unsigned char>(direct);
    linker.movie.class_bytes += sizeof(ExternalInterfaces::entry);
    ++linker.movie.external_interface_edges;
    return FVM_OK;
}


/* EN: Verify an imported method or accessor side against its concrete public implementation.
 * RU: Проверить импортированный метод или сторону аксессора по точной открытой реализации. */
FVM_Result bind(Linker &linker, size_t owner, const TraitKey &key, const ClassMember &required, MemberAccess access)
{
    if (required.binding == NoBinding)
    {
        return FVM_OK;
    }
    if (key.length >= linker.lookup_budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.lookup_budget -= key.length + 1;
    const ClassMember *implementation = inherited_public_member(linker.movie, owner, key, access);
    if (!implementation || implementation->binding != required.binding)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return implementation->domain ? compare_external_methods(required, *implementation) :
        verify_external_override(linker, required, implementation->target);
}
}


/* EN/RU: See foreign_interfaces.hpp. / См. foreign_interfaces.hpp. */
FVM_Result inherit_foreign_interfaces(Linker &linker, Class &klass, const ExternalBase &parent, bool direct)
{
    if (direct)
    {
        const FVM_Result added = retain(linker, klass, parent, true);
        if (added != FVM_OK)
        {
            return added;
        }
    }
    const Class &source = parent.movie->classes[parent.index];
    if (parent.movie != &linker.movie)
    {
        typedef fvm_detail::map<size_t, unsigned char> Interfaces;
        for (Interfaces::const_iterator i = source.interfaces.begin(); i != source.interfaces.end(); ++i)
        {
            const ExternalBase definition = {parent.movie, i->first};
            const FVM_Result added = retain(linker, klass, definition, false);
            if (added != FVM_OK)
            {
                return added;
            }
        }
    }
    const ExternalInterfaces &interfaces = source.external_interfaces;
    for (ExternalInterfaces::const_iterator i = interfaces.begin(); i != interfaces.end(); ++i)
    {
        const FVM_Result added = retain(linker, klass, i->first, false);
        if (added != FVM_OK)
        {
            return added;
        }
    }
    return FVM_OK;
}


/* EN/RU: See foreign_interfaces.hpp. / См. foreign_interfaces.hpp. */
FVM_Result bind_foreign_interfaces(Linker &linker, size_t owner)
{
    const Class &klass = linker.movie.classes[owner];
    typedef fvm_detail::map<TraitKey, ClassTraits> Members;
    const ExternalInterfaces &interfaces = klass.external_interfaces;
    for (ExternalInterfaces::const_iterator i = interfaces.begin(); i != interfaces.end(); ++i)
    {
        const ExternalBase &definition = i->first;
        const Members &members = definition.movie->classes[definition.index].instance.members;
        for (Members::const_iterator member = members.begin(); member != members.end(); ++member)
        {
            FVM_Result result = bind(linker, owner, member->first, member->second.read, ReadMember);
            if (result == FVM_OK)
            {
                result = bind(linker, owner, member->first, member->second.write, WriteMember);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}
}
