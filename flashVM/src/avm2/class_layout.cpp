/* Copyright (c) 2026 bhgv
 * EN: Share bounded class lookup between bytecode verification and execution.
 * RU: Переиспользовать ограниченный поиск по классам в верификаторе и исполнителе.
 */
#include "amf_contracts.hpp"
#include "class_layout.hpp"
#include "../core/value_compare.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Select the requested side of key in one member layout.
 * RU: Выбрать нужную сторону key в одной таблице членов. */
const ClassMember *side(const MemberLayout &layout, const TraitKey &key, MemberAccess access)
{
    const fvm_detail::map<TraitKey, ClassTraits>::const_iterator found = layout.members.find(key);
    if (found == layout.members.end())
    {
        return 0;
    }
    const ClassTraits &traits = found->second;
    const bool write = access == WriteMember || (access == AnyMember && traits.read.binding == NoBinding);
    const ClassMember &member = write ? traits.write : traits.read;
    return member.binding == NoBinding ? 0 : &member;
}


/* EN: Check class-side private and protected access from a lexical method owner.
 * RU: Проверить private и protected статики по лексическому владельцу метода. */
bool static_visible(const FVM_AVM2Movie &movie, size_t owner, size_t lexical, MemberVisibility visibility)
{
    if (visibility == StaticProtectedMember)
    {
        return is_subclass(movie, lexical, owner);
    }
    return visibility != PrivateMember || lexical == owner;
}


/* EN: Advance current through verified local or external inheritance.
 * RU: Перейти от current к проверенному локальному или внешнему предку. */
void advance_class(ClassLocation &current)
{
    const Class &klass = current.movie->classes[current.index];
    if (klass.base_class != FVM_AVM2_NO_CLASS)
    {
        current.index = klass.base_class;
        return;
    }
    current.movie = klass.external_base.movie;
    current.index = klass.external_base.index;
}


/* EN: Compare the exact declaring plan and index along the verified chain.
 * RU: Сопоставить точный план и номер класса в проверенной цепочке. */
bool inherits_class(ClassLocation current, const ClassLocation &owner)
{
    for (; current.movie && current.index != FVM_AVM2_NO_CLASS; advance_class(current))
    {
        if (current.movie == owner.movie && current.index == owner.index)
        {
            return true;
        }
    }
    return false;
}


}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
ClassLocation protected_namespace_owner(const FVM_AVM2Movie &movie, size_t lexical, size_t space)
{
    const fvm_detail::map<size_t, size_t>::const_iterator local = movie.protected_spaces.find(space);
    if (local != movie.protected_spaces.end())
    {
        const ClassLocation owner = {&movie, local->second};
        return owner;
    }
    const ClassLocation absent = {0, FVM_AVM2_NO_CLASS};
    typedef fvm_detail::map<size_t, FVM_Value> Uris;
    const Uris::const_iterator sought = movie.protected_uris.find(space);
    if (sought == movie.protected_uris.end() || !fvm_value_string_size(&sought->second))
    {
        return absent;
    }
    ClassLocation current = {&movie, lexical};
    for (; current.movie && current.index != FVM_AVM2_NO_CLASS; advance_class(current))
    {
        const size_t declared = current.movie->classes[current.index].protected_namespace;
        if (current.movie != &movie && declared)
        {
            const Uris &uris = current.movie->protected_uris;
            const Uris::const_iterator actual = uris.find(declared);
            if (actual != uris.end() && fvm_values_strict_equal(actual->second, sought->second))
            {
                return current;
            }
        }
    }
    return absent;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
const ClassMember *qualified_protected_member(const FVM_AVM2Movie &movie, size_t lexical, const ExternalBase &first,
                                             const ClassLocation &owner, const TraitKey &key, MemberAccess access,
                                             size_t &distance)
{
    const ClassLocation caller = {&movie, lexical};
    const ClassLocation receiver = {first.movie, first.index};
    if (!first.movie || !owner.movie || !inherits_class(caller, owner) ||
        (!inherits_class(receiver, owner) && !inherits_class(owner, receiver)))
    {
        return 0;
    }
    return inherited_protected_member(*first.movie, first.index, key, access, &distance);
}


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
const ClassMember *inherited_protected_member(const FVM_AVM2Movie &movie, size_t first, const TraitKey &key,
                                              MemberAccess access, size_t *distance)
{
    ClassLocation current = {&movie, first};
    size_t levels = 0;
    for (; current.movie && current.index != FVM_AVM2_NO_CLASS; advance_class(current), ++levels)
    {
        const Class &klass = current.movie->classes[current.index];
        if (klass.protected_namespace)
        {
            const TraitKey local = {klass.protected_namespace, key.text, key.length};
            const ClassMember *member = side(klass.instance, local, access);
            if (member)
            {
                if (distance)
                {
                    *distance = levels;
                }
                return member;
            }
        }
    }
    return 0;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
const ClassMember *named_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical,
                               const TraitKey &key, MemberAccess access, size_t *distance)
{
    const fvm_detail::map<size_t, size_t>::const_iterator owner = movie.protected_spaces.find(key.space);
    const bool protected_name = owner != movie.protected_spaces.end();
    if (protected_name && (!is_subclass(movie, lexical, owner->second) ||
        (!is_subclass(movie, first, owner->second) && !is_subclass(movie, owner->second, first))))
    {
        return 0;
    }
    size_t levels = 0;
    for (size_t current = first; current != FVM_AVM2_NO_CLASS; current = movie.classes[current].base_class, ++levels)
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
        const ClassMember *member = side(klass.instance, local, access);
        /* EN: A private QName carries its exact ABC namespace identity. A
         * file-local namespace can be shared by the classes in that file.
         * RU: Закрытый QName несёт точную идентичность пространства ABC.
         * Классы одного файла могут разделять его локальное пространство. */
        if (member)
        {
            if (distance)
            {
                *distance = levels;
            }
            return member;
        }
    }
    return 0;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
const ClassMember *static_member(const FVM_AVM2Movie &movie, size_t owner, size_t lexical,
                                 const TraitKey &key, MemberAccess access)
{
    const ClassMember *member = side(movie.classes[owner].statics, key, access);
    return member && (member->visibility != StaticProtectedMember || is_subclass(movie, lexical, owner)) ? member : 0;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
const ClassMember *qualified_class_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical,
                                          TraitKey key, MemberAccess access, bool statics, size_t &distance,
                                          const ExternalBase *protected_start)
{
    if (statics)
    {
        return static_member(movie, first, lexical, key, access);
    }
    if (protected_start && movie.protected_uris.find(key.space) != movie.protected_uris.end())
    {
        const ClassLocation owner = protected_namespace_owner(movie, lexical, key.space);
        return qualified_protected_member(movie, lexical, *protected_start, owner, key, access, distance);
    }
    if (first == FVM_AVM2_NO_CLASS)
    {
        return 0;
    }
    const Class &klass = movie.classes[first];
    const ClassMember *member = named_member(movie, first, lexical, key, access, &distance);
    if (!member && access != WriteMember && amf_alias(movie, klass.amf_interfaces, key))
    {
        TraitKey public_key = key;
        public_key.space = movie.public_namespace;
        member = named_member(movie, first, lexical, public_key, ReadMember, &distance);
    }
    if (!member && !klass.interface_aliases.empty())
    {
        const fvm_detail::map<TraitKey, unsigned char>::const_iterator alias = klass.interface_aliases.find(key);
        if (alias != klass.interface_aliases.end())
        {
            key.space = movie.public_namespace;
            if (access != WriteMember && (alias->second & InterfaceRead))
            {
                member = named_member(movie, first, lexical, key, ReadMember, &distance);
            }
            if (!member && access != ReadMember && (alias->second & InterfaceWrite))
            {
                member = named_member(movie, first, lexical, key, WriteMember, &distance);
            }
        }
    }
    return member;
}


namespace
{


/* EN: Cache only owner-local runtime accesses to an immutable linked QName.
 * Copies used for qualified, lexical or static dispatch keep their own resolution.
 * RU: Кэшировать только исполнение неизменяемого связанного имени в его домене.
 * Временные копии для квалифицированного, лексического или статического доступа разрешаются отдельно. */
PublicMemberCache *public_cache(const FVM_AVM2Movie &movie, const Property &name, const TraitKey &key,
                                MemberAccess access, bool statics, const ExternalBase *protected_start)
{
    if (statics || protected_start || access == AnyMember || key.space != movie.public_namespace ||
        name.runtime_name || name.runtime_namespace || !movie.resource)
    {
        return 0;
    }
    const uintptr_t start = reinterpret_cast<uintptr_t>(movie.properties.begin());
    const uintptr_t at = reinterpret_cast<uintptr_t>(&name);
    return at >= start && at - start < movie.properties.size() * sizeof(Property) ?
        &name.public_cache : 0;
}
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
FVM_Result find_member(const FVM_AVM2Movie &movie, size_t first, size_t lexical, const Property &name,
                        MemberAccess access, const ClassMember *&out, bool statics, const ExternalBase *protected_start)
{
    out = 0;
    if ((first == FVM_AVM2_NO_CLASS && !protected_start) || !name.name_count)
    {
        return FVM_OK;
    }
    const TraitKey *keys = movie.member_names.begin() + name.names;
    if (name.name_count == 1)
    {
        PublicMemberCache *const cache = public_cache(movie, name, keys[0], access, statics, protected_start);
        if (cache && cache->klass == first)
        {
            out = access == ReadMember ? cache->read : cache->write;
            if (out)
            {
                return FVM_OK;
            }
        }
        size_t distance = 0;
        out = qualified_class_member(movie, first, lexical, keys[0], access, statics, distance, protected_start);
        if (cache && out && out->domain == &movie && out->visibility == PublicMember &&
            movie.protected_spaces.find(keys[0].space) == movie.protected_spaces.end())
        {
            if (cache->klass != first)
            {
                cache->klass = first;
                cache->read = 0;
                cache->write = 0;
            }
            (access == ReadMember ? cache->read : cache->write) = out;
        }
        return FVM_OK;
    }

    const ClassMember *candidate = 0;
    size_t nearest = 0;
    size_t selected = 0;
    bool ambiguous = false;
    for (size_t i = 0; i < name.name_count; ++i)
    {
        size_t distance = 0;
        const ClassMember *member = qualified_class_member(movie, first, lexical, keys[i], AnyMember, statics, distance, protected_start);
        if (member && (!candidate || distance < nearest))
        {
            candidate = member;
            nearest = distance;
            selected = i;
            ambiguous = false;
        }
        else if (member && distance == nearest && member != candidate)
        {
            ambiguous = true;
        }
    }
    if (ambiguous)
    {
        return FVM_ERROR;
    }
    out = candidate && access != AnyMember ?
        qualified_class_member(movie, first, lexical, keys[selected], access, statics, nearest, protected_start) : candidate;
    return FVM_OK;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
size_t static_slot(const FVM_AVM2Movie &movie, size_t owner, size_t lexical, unsigned long id)
{
    const MemberLayout &layout = movie.classes[owner].statics;
    const fvm_detail::map<unsigned long, size_t>::const_iterator slot = layout.slot_ids.find(id);
    if (slot == layout.slot_ids.end())
    {
        return FVM_AVM2_NO_SLOT;
    }
    const MemberVisibility visibility = movie.fields[slot->second].visibility;
    return (visibility != NamedMember || owner == lexical) && static_visible(movie, owner, lexical, visibility) ?
        slot->second : FVM_AVM2_NO_SLOT;
}


/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
size_t instance_slot(const FVM_AVM2Movie &movie, size_t lexical, unsigned long id)
{
    for (size_t current = lexical; current != FVM_AVM2_NO_CLASS; current = movie.classes[current].base_class)
    {
        const Class &klass = movie.classes[current];
        const MemberLayout &layout = klass.instance;
        const fvm_detail::map<unsigned long, size_t>::const_iterator slot = layout.slot_ids.find(id);
        if (slot != layout.slot_ids.end())
        {
            return movie.fields[slot->second].visibility != PrivateMember || current == lexical ?
                slot->second : FVM_AVM2_NO_SLOT;
        }
    }
    return FVM_AVM2_NO_SLOT;
}

/* EN/RU: See class_layout.hpp. / См. class_layout.hpp. */
size_t typed_instance_slot(const FVM_AVM2Movie &movie, size_t actual, size_t lexical, unsigned long id)
{
    if (is_subclass(movie, actual, lexical))
    {
        const size_t declared = instance_slot(movie, lexical, id);
        if (declared != FVM_AVM2_NO_SLOT)
        {
            return declared;
        }
    }
    const size_t field = instance_slot(movie, actual, id);
    return field != FVM_AVM2_NO_SLOT && movie.fields[field].visibility == PublicMember ? field : FVM_AVM2_NO_SLOT;
}

}
