/* Copyright (c) 2026 bhgv
 * [GC:] EN: Link external bases to existing verified definitions without executing their scripts.
 * RU: Связывать внешние базовые классы с проверенными определениями без исполнения их скриптов.
 */
#include "external_classes.hpp"
#include "abc_ids.h"
#include "application_search.hpp"
#include "prepare.hpp"
#include "reader.hpp"
#include "runtime_globals.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Borrow the exact public QName and write the first matching class into base.
 * RU: Заимствовать точное открытое имя и записать первый совпавший класс в base. */
struct BaseLookup
{
    FVM_ExecutionWorkScope &work; /* Budget shared with the Loader request. */
    const FVM_Value &package;     /* Package URI borrowed from the importing ABC. */
    const FVM_Value &name;        /* Counted local part of the name. */
    ExternalBase &base;          /* Resolved class in a retained, registered plan. */


    /* EN: Check plan's first visible export, rejecting a matching declaration of another kind.
     * RU: Проверить видимый экспорт plan, отклоняя совпавшее объявление другого вида. */
    FVM_Result operator()(FVM_AVM2Movie *plan) const
    {
        if (!plan)
        {
            return FVM_NOT_FOUND;
        }
        const Property *trait = 0;
        const FVM_Result status = public_global_trait(work, *plan, package, name, trait);
        if (status != FVM_OK || !trait)
        {
            return status == FVM_OK ? FVM_NOT_FOUND : status;
        }
        if (trait->binding != ClassBinding)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t index = plan->slots[plan->entries[trait->entry].slots + trait->target].klass;
        base.movie = plan;
        base.index = index;
        return FVM_OK;
    }
};


/* EN: Resolve a qualified public class without materializing its script.
 * RU: Разрешить квалифицированный открытый класс без исполнения его скрипта. */
FVM_Result visible_class(Linker &linker, const Block &block, unsigned long name, ExternalBase &base)
{
    if (!linker.scope || !name || name >= block.constants.names.values.size())
    {
        return FVM_UNSUPPORTED;
    }
    const Name &encoded = block.constants.names.values[name];
    if (!encoded.qualified || !encoded.text || encoded.xml_any_namespace)
    {
        return FVM_UNSUPPORTED;
    }
    const Namespace &space = block.constants.names.spaces[encoded.space];
    if (space.kind != FVM_ABC_PACKAGE_NS && !encoded.public_member)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value package;
    fvm_value_string(&package, "");
    if (space.uri)
    {
        package = block.constants.strings[space.uri];
    }
    FVM_ExecutionWorkScope work(linker.scope->owner);
    const BaseLookup lookup = {work, package, block.constants.strings[encoded.text], base};
    return visit_domains(*linker.scope, work, lookup);
}


/* EN: Compare the resolved type, using exact plan and ordinal for authored classes.
 * RU: Сравнить разрешённый тип по точному плану и номеру авторского класса. */
FVM_Result compare_type(Linker &linker, const Block &block, unsigned long name, const FVM_AVM2Movie &domain,
                        Type expected, size_t expected_class)
{
    Type type;
    size_t index;
    const FVM_Result result = resolve_type(linker, block, name, type, index);
    if (expected == ClassInstanceType && result == FVM_UNSUPPORTED)
    {
        ExternalBase actual = {0, FVM_AVM2_NO_CLASS};
        const FVM_Result found = visible_class(linker, block, name, actual);
        return found == FVM_OK && actual.movie == &domain && actual.index == expected_class ? FVM_OK :
            (found == FVM_OK || found == FVM_NOT_FOUND ? FVM_INVALID_ARGUMENT : found);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    return type == expected && index == expected_class && type != ClassInstanceType ?
        FVM_OK : FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
FVM_Result link_external_base(Linker &linker, const Block &block, unsigned long name, Class &klass)
{
    const FVM_Result result = visible_class(linker, block, name, klass.external_base);
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_UNSUPPORTED : result;
    }
    const ExternalBase &base = klass.external_base;
    const Class &parent = base.movie->classes[base.index];
    return parent.final_class || parent.interface_type ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
FVM_Result verify_external_override(Linker &linker, const ClassMember &inherited, size_t overriding)
{
    const FVM_AVM2Movie &domain = *inherited.domain;
    const Method &method = domain.methods[inherited.target];
    const Block &block = *linker.blocks[linker.movie.entries[linker.movie.methods[overriding].entry].block];
    const FVM_ABCMethod &encoded = block.signatures[overriding - block.base];
    if (method.parameter_count != encoded.parameters || method.required != encoded.parameters - encoded.optional ||
        method.rest != static_cast<bool>(encoded.flags & FVM_ABC_METHOD_REST))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader types(block.source.data, block.source.size, encoded.parameter_types);
    FVM_Result result = compare_type(linker, block, encoded.return_type, domain, method.result, method.result_class);
    for (size_t i = 0; result == FVM_OK && i < method.parameter_count; ++i)
    {
        unsigned long name;
        if (!types.number(name))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Parameter &param = domain.parameters[method.parameters + i];
        result = compare_type(linker, block, name, domain, param.type, param.klass);
    }
    return result;
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
ExternalBase parent_class(FVM_AVM2Movie &movie, size_t index)
{
    const Class &klass = movie.classes[index];
    const ExternalBase local = {&movie, klass.base_class};
    return klass.base_class == FVM_AVM2_NO_CLASS ? klass.external_base : local;
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
ExternalBase foreign_ancestor(const FVM_AVM2Movie &movie, size_t index)
{
    while (movie.external_bases && index != FVM_AVM2_NO_CLASS)
    {
        const Class &klass = movie.classes[index];
        if (klass.external_base.movie)
        {
            return klass.external_base;
        }
        index = klass.base_class;
    }
    const ExternalBase absent = {0, FVM_AVM2_NO_CLASS};
    return absent;
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
const ClassMember *inherited_public_member(const FVM_AVM2Movie &movie, size_t index, const TraitKey &key,
                                          MemberAccess access)
{
    TraitKey name = {movie.public_namespace, key.text, key.length};
    const ClassMember *member = named_member(movie, index, FVM_AVM2_NO_CLASS, name, access);
    for (ExternalBase base = foreign_ancestor(movie, index); !member && base.movie;
         base = foreign_ancestor(*base.movie, base.index))
    {
        name.space = base.movie->public_namespace;
        member = named_member(*base.movie, base.index, FVM_AVM2_NO_CLASS, name, access);
    }
    return member;
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
ForeignSlot foreign_instance_slot(const FVM_AVM2Movie &movie, size_t index, unsigned long id)
{
    for (ExternalBase base = foreign_ancestor(movie, index); base.movie; base = foreign_ancestor(*base.movie, base.index))
    {
        const size_t slot = typed_instance_slot(*base.movie, base.index, FVM_AVM2_NO_CLASS, id);
        if (slot != FVM_AVM2_NO_SLOT)
        {
            const ForeignSlot found = {base.movie, slot};
            return found;
        }
    }
    const ForeignSlot missing = {0, FVM_AVM2_NO_SLOT};
    return missing;
}
}
