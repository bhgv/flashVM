/* Copyright (c) 2026 bhgv
 * EN: Retain transitive ABC interfaces and verify concrete dispatch contracts.
 * RU: Сохранять транзитивные интерфейсы ABC и проверять контракты их реализаций.
 */
#include "prepare.hpp"
#include "class_layout.hpp"
#include "external_classes.hpp"
#include "foreign_interfaces.hpp"

namespace fvm_avm2
{
namespace
{
typedef fvm_detail::map<size_t, unsigned char> Interfaces; /* Interface indices with a direct-declaration flag. */
typedef fvm_detail::map<TraitKey, unsigned char> Aliases;  /* Exact names with public dispatch sides. */


/* EN: Add a verified interface to klass and charge its retained entry. A second
 * direct declaration is invalid. The same inherited interface can arrive by several paths.
 * RU: Добавить проверенный интерфейс с учётом памяти записи. Повторное прямое
 * объявление недопустимо. Один интерфейс может наследоваться по нескольким путям. */
FVM_Result retain_interface(Linker &linker, Class &klass, size_t index, bool direct)
{
    if (!linker.lookup_budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    --linker.lookup_budget;
    const Interfaces::iterator found = klass.interfaces.find(index);
    if (found != klass.interfaces.end())
    {
        if (direct && found->second)
        {
            return FVM_INVALID_ARGUMENT;
        }
        found->second |= static_cast<unsigned char>(direct);
        return FVM_OK;
    }
    const size_t retained = plan_size(linker.movie);
    if (retained > linker.limit || sizeof(Interfaces::entry) > linker.limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.movie.class_bytes += sizeof(Interfaces::entry);
    klass.interfaces[index] = static_cast<unsigned char>(direct);
    return FVM_OK;
}


/* EN: Verify one required method or accessor side against owner. Retain an alias
 * only when a compatible implementation uses the public namespace.
 * RU: Проверить метод или сторону аксессора класса owner. Сохранить привязку,
 * если совместимая реализация находится в открытом пространстве. */
FVM_Result bind_member(Linker &linker, size_t owner, const TraitKey &key, const ClassMember &required,
                       MemberAccess access)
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
    FVM_AVM2Movie &movie = linker.movie;
    const ClassMember *method = named_member(movie, owner, owner, key, access);
    const bool alias = !method && key.space != movie.public_namespace;
    if (!method && movie.public_namespace)
    {
        const TraitKey public_key = {movie.public_namespace, key.text, key.length};
        method = inherited_public_member(movie, owner, public_key, access);
    }
    if (!method || method->binding != required.binding)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = method->domain ? verify_external_override(linker, *method, required.target) :
        verify_override(linker, required.target, method->target);
    if (result != FVM_OK || !alias)
    {
        return result;
    }
    Aliases &aliases = movie.classes[owner].interface_aliases;
    const Aliases::iterator found = aliases.find(key);
    const unsigned char side = access == WriteMember ? InterfaceWrite : InterfaceRead;
    if (found != aliases.end())
    {
        found->second |= side;
        return FVM_OK;
    }
    const size_t retained = plan_size(movie);
    if (retained > linker.limit || sizeof(Aliases::entry) > linker.limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    movie.class_bytes += sizeof(Aliases::entry);
    aliases[key] = side;
    return FVM_OK;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result inherit_interfaces(Linker &linker, Class &klass, size_t parent, bool direct)
{
    if (direct)
    {
        const FVM_Result result = retain_interface(linker, klass, parent, true);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const Interfaces &inherited = linker.movie.classes[parent].interfaces;
    for (Interfaces::const_iterator i = inherited.begin(); i != inherited.end(); ++i)
    {
        const FVM_Result result = retain_interface(linker, klass, i->first, false);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const ExternalBase source = {&linker.movie, parent};
    return inherit_foreign_interfaces(linker, klass, source, false);
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result bind_interfaces(Linker &linker, size_t owner)
{
    const FVM_AVM2Movie &movie = linker.movie;
    const Interfaces &interfaces = movie.classes[owner].interfaces;
    for (Interfaces::const_iterator i = interfaces.begin(); i != interfaces.end(); ++i)
    {
        typedef fvm_detail::map<TraitKey, ClassTraits> Members;
        const Members &members = movie.classes[i->first].instance.members;
        for (Members::const_iterator trait = members.begin(); trait != members.end(); ++trait)
        {
            FVM_Result result = bind_member(linker, owner, trait->first, trait->second.read, ReadMember);
            if (result == FVM_OK)
            {
                result = bind_member(linker, owner, trait->first, trait->second.write, WriteMember);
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
