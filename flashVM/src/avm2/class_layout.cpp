/* Copyright (c) 2026 bhgv
 * EN: Share bounded class lookup between bytecode verification and execution.
 * RU: Переиспользовать ограниченный поиск по классам в верификаторе и исполнителе.
 */
#include "class_layout.hpp"

namespace fvm_avm2
{


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
bool is_subclass(const FVM_AVM2Movie &movie, size_t actual, size_t expected)
{
    while (actual != FVM_AVM2_NO_CLASS)
    {
        if (actual == expected)
        {
            return true;
        }
        actual = movie.classes[actual].base_class;
    }
    return false;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
bool matches_instance_type(const FVM_AVM2Movie &movie, size_t actual, size_t expected)
{
    if (actual == FVM_AVM2_NO_CLASS || expected == FVM_AVM2_NO_CLASS)
    {
        return false;
    }
    const Class &klass = movie.classes[actual];
    return movie.classes[expected].interface_type ? klass.interfaces.find(expected) != klass.interfaces.end() :
        is_subclass(movie, actual, expected);
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
const InstanceMember *named_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical,
                                   const TraitKey &key, MemberAccess access)
{
    const fvm_detail::map<size_t, size_t>::const_iterator owner = movie.protected_spaces.find(key.space);
    const bool protected_name = owner != movie.protected_spaces.end();
    if (protected_name && (!is_subclass(movie, lexical, owner->second) ||
        (!is_subclass(movie, first, owner->second) && !is_subclass(movie, owner->second, first))))
    {
        return 0;
    }
    for (size_t current = first; current != FVM_AVM2_NO_CLASS; current = movie.classes[current].base_class)
    {
        const Class &klass = movie.classes[current];
        TraitKey local = key;
        if (protected_name)
        {
            if (!klass.protected_namespace)
            {
                continue;
            }
            local.space = klass.protected_namespace;
        }
        const fvm_detail::map<TraitKey, InstanceTraits>::const_iterator found = klass.members.find(local);
        if (found != klass.members.end())
        {
            const InstanceTraits &traits = found->second;
            const bool write = access == WriteMember || (access == AnyMember && traits.read.binding == NoBinding);
            const InstanceMember &member = write ? traits.write : traits.read;
            if (member.binding != NoBinding && (!member.private_name || current == lexical))
            {
                return &member;
            }
        }
    }
    return 0;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
FVM_Result find_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical, const Property &name,
                        MemberAccess access, const InstanceMember *&out)
{
    const InstanceMember *candidate = 0;
    if (first != FVM_AVM2_NO_CLASS)
    {
        for (size_t i = 0; i < name.name_count; ++i)
        {
            TraitKey key = movie.member_names[name.names + i];
            const Class &klass = movie.classes[first];
            const InstanceMember *member = named_member(movie, first, lexical, key, access);
            if (!member && !klass.interface_aliases.empty())
            {
                const fvm_detail::map<TraitKey, unsigned char>::const_iterator alias = klass.interface_aliases.find(key);
                if (alias != klass.interface_aliases.end())
                {
                    key.space = movie.public_namespace;
                    if (access != WriteMember && (alias->second & InterfaceRead))
                    {
                        member = named_member(movie, first, lexical, key, ReadMember);
                    }
                    if (!member && access != ReadMember && (alias->second & InterfaceWrite))
                    {
                        member = named_member(movie, first, lexical, key, WriteMember);
                    }
                }
            }
            if (member)
            {
                if (candidate && candidate != member)
                {
                    return FVM_ERROR;
                }
                candidate = member;
            }
        }
    }
    out = candidate;
    return FVM_OK;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
size_t instance_slot(const FVM_AVM2Movie &movie, size_t lexical, unsigned long id)
{
    for (size_t current = lexical; current != FVM_AVM2_NO_CLASS; current = movie.classes[current].base_class)
    {
        const Class &klass = movie.classes[current];
        const fvm_detail::map<unsigned long, size_t>::const_iterator slot = klass.slot_ids.find(id);
        if (slot != klass.slot_ids.end())
        {
            return !movie.fields[slot->second].private_name || current == lexical ? slot->second : FVM_AVM2_NO_SLOT;
        }
    }
    return FVM_AVM2_NO_SLOT;
}
}
