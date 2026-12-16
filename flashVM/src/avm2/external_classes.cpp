/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve foreign class contracts against verified definitions without executing their scripts.
 * RU: Связывать контракты внешних классов с проверенными определениями без исполнения их скриптов.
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


/* EN: Borrow the exact public QName and write the first matching class into found.
 * RU: Заимствовать точное открытое имя и записать первый совпавший класс в found. */
struct ClassLookup
{
    FVM_ExecutionWorkScope &work; /* Budget shared with the Loader request. */
    const FVM_Value &package;     /* Package URI borrowed from the importing ABC. */
    const FVM_Value &name;        /* Counted local part of the name. */
    const FVM_AVM2Movie *excluded; /* Lexical plan whose unresolved import is being inspected. */
    ExternalBase &found;          /* Resolved class in a retained, registered plan. */


    /* EN: Check plan's first visible export, rejecting a matching declaration of another kind.
     * RU: Проверить видимый экспорт plan, отклоняя совпавшее объявление другого вида. */
    FVM_Result operator()(FVM_AVM2Movie *plan) const
    {
        if (!plan || plan == excluded)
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
        found.movie = plan;
        found.index = index;
        return FVM_OK;
    }
};


/* [GC:] EN: Resolve an imported signature type from the declaring plan's own application domain.
 * The property stores the exact package QName. No exporting script is executed.
 * RU: Разрешить импортированный тип сигнатуры в домене плана-объявителя.
 * Свойство хранит точное имя из пакета. Скрипт-экспортёр не выполняется. */
FVM_Result signature_class(FVM_AVM2Movie &domain, size_t property, ExternalBase &out)
{
    FVM_Value scope;
    const FVM_Result ready = application_domain(*domain.resource, scope);
    if (ready != FVM_OK)
    {
        return ready;
    }
    FVM_ExecutionWorkScope work(domain.owner);
    const Property &binding = domain.properties[property];
    const ClassLookup lookup = {work, binding.xml_name.uri, binding.xml_name.local, &domain, out};
    return visit_domains(*scope.object, work, lookup);
}
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
FVM_Result resolve_external_definition(Linker &linker, const Block &block, unsigned long name, ExternalBase &out)
{
    if (!linker.scope || !name || name >= block.constants.names.values.size())
    {
        return FVM_UNSUPPORTED;
    }
    const Name &encoded = block.constants.names.values[name];
    if (!encoded.text || encoded.late_member || encoded.late_namespace || encoded.xml_any_namespace ||
        encoded.xml_attribute)
    {
        return FVM_UNSUPPORTED;
    }
    const Names &names = block.constants.names;
    size_t space_index = encoded.space;
    if (!encoded.qualified)
    {
        const NamespaceSet &candidates = names.sets[space_index];
        if (candidates.count != 1)
        {
            return FVM_UNSUPPORTED;
        }
        space_index = names.namespace_members[candidates.first];
    }
    const Namespace &space = names.spaces[space_index];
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
    const ClassLookup lookup = {work, package, block.constants.strings[encoded.text], 0, out};
    return visit_domains(*linker.scope, work, lookup);
}


namespace
{


/* EN: Compare the resolved type, using exact plan and ordinal for authored classes.
 * RU: Сравнить разрешённый тип по точному плану и номеру авторского класса. */
FVM_Result compare_type(Linker &linker, const Block &block, unsigned long name, FVM_AVM2Movie &domain,
                        Type expected, size_t expected_class)
{
    Type type;
    size_t index;
    const FVM_Result result = resolve_type(linker, block, name, type, index);
    const bool authored = expected == ClassInstanceType || expected == ApplicationClassType;
    if (authored && result == FVM_UNSUPPORTED)
    {
        ExternalBase actual = {0, FVM_AVM2_NO_CLASS};
        FVM_Result status = resolve_external_definition(linker, block, name, actual);
        ExternalBase original = {&domain, expected_class};
        if (status == FVM_OK && expected == ApplicationClassType)
        {
            status = signature_class(domain, expected_class, original);
        }
        if (status != FVM_OK)
        {
            return status == FVM_NOT_FOUND ? FVM_INVALID_ARGUMENT : status;
        }
        return actual.movie == original.movie && actual.index == original.index ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    return !authored && type == expected && index == expected_class ?
        FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Compare types from two published plans without materializing either type.
 * RU: Сравнить типы из двух опубликованных планов без создания объектов классов. */
FVM_Result compare_published_type(FVM_AVM2Movie &left, Type left_type, size_t left_index,
                                  FVM_AVM2Movie &right, Type right_type, size_t right_index)
{
    const bool left_class = left_type == ClassInstanceType || left_type == ApplicationClassType;
    const bool right_class = right_type == ClassInstanceType || right_type == ApplicationClassType;
    if (!left_class || !right_class)
    {
        return left_type == right_type && left_index == right_index ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    ExternalBase first = {&left, left_index};
    ExternalBase second = {&right, right_index};
    FVM_Result result = left_type == ApplicationClassType ? signature_class(left, left_index, first) : FVM_OK;
    if (result == FVM_OK && right_type == ApplicationClassType)
    {
        result = signature_class(right, right_index, second);
    }
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_INVALID_ARGUMENT : result;
    }
    return first.movie == second.movie && first.index == second.index ? FVM_OK : FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See external_classes.hpp. / См. external_classes.hpp. */
FVM_Result link_external_base(Linker &linker, const Block &block, unsigned long name, Class &klass)
{
    const FVM_Result result = resolve_external_definition(linker, block, name, klass.external_base);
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
    FVM_AVM2Movie &domain = *inherited.domain;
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
FVM_Result compare_external_methods(const ClassMember &required, const ClassMember &implementation)
{
    FVM_AVM2Movie &left = *required.domain;
    FVM_AVM2Movie &right = *implementation.domain;
    const Method &a = left.methods[required.target];
    const Method &b = right.methods[implementation.target];
    if (a.parameter_count != b.parameter_count || a.required != b.required || a.rest != b.rest)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = compare_published_type(left, a.result, a.result_class, right, b.result, b.result_class);
    for (size_t i = 0; result == FVM_OK && i < a.parameter_count; ++i)
    {
        const Parameter &first = left.parameters[a.parameters + i];
        const Parameter &second = right.parameters[b.parameters + i];
        result = compare_published_type(left, first.type, first.klass, right, second.type, second.klass);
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
