/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve computed names against authored traits and rooted lexical scopes.
 * RU: Разрешать вычисляемые имена в авторских трейтах и удерживаемых областях.
 */
#include "runtime_traits.hpp"
#include "activation.hpp"
#include "class_layout.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "runtime_globals.hpp"
#include "xml_value.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Match an exact counted URI without comparing Namespace object identity.
 * RU: Сопоставить точный URI известной длины без сравнения идентичности Namespace. */
bool equal_uri(const FVM_Value &left, const FVM_Value &right)
{
    const size_t size = fvm_value_string_size(&left);
    return right.type == FVM_VALUE_STRING && size == fvm_value_string_size(&right) &&
        (!size || !std::memcmp(left.string, right.string, size));
}


/* EN: Lookup an exact key starting at klass. Optional distance receives the
 * number of base classes traversed. Static traits belong to the exact class.
 * RU: Найти точный ключ начиная с klass. В distance записать число переходов
 * к базовому классу. Статические трейты принадлежат конкретному классу. */
const ClassMember *lookup(const FVM_AVM2Movie &movie, size_t klass, size_t lexical, bool statics,
                          const TraitKey &key, MemberAccess access, size_t *distance = 0)
{
    return statics ? static_member(movie, klass, lexical, key, access) :
        named_member(movie, klass, lexical, key, access, distance);
}


/* EN: Keep the closest visible trait, recording distinct matches at that
 * level. Repeated namespaces and aliases of the same trait count once.
 * RU: Сохранить ближайший доступный трейт и отметить разные совпадения на
 * этом уровне. Повторные пространства и ссылки на тот же трейт учесть один раз. */
struct RuntimeMatch
{
    const ClassMember *member; /* Closest declaration. / Ближайшее объявление. */
    size_t space;              /* Exact successful namespace. / Пространство совпадения. */
    size_t distance;           /* Number of traversed bases. / Число переходов к базе. */
    bool ambiguous;           /* Two distinct matches at this level. / Два совпадения на уровне. */


    /* EN: Prepare an empty match. / RU: Подготовить пустой результат. */
    RuntimeMatch() : member(0), space(0), distance(0), ambiguous(false)
    {
    }


    /* EN: Consider the visible trait for key in one authored class lineage.
     * RU: Учесть доступный трейт key в одной иерархии авторских классов. */
    void consider(const FVM_AVM2Movie &movie, size_t klass, size_t lexical, bool statics, const TraitKey &key)
    {
        size_t depth = 0;
        const ClassMember *candidate = lookup(movie, klass, lexical, statics, key, AnyMember, &depth);
        if (candidate && (!member || depth < distance))
        {
            member = candidate;
            space = key.space;
            distance = depth;
            ambiguous = false;
        }
        else if (candidate && depth == distance && candidate != member)
        {
            ambiguous = true;
        }
    }
};
}


/* EN/RU: See runtime_traits.hpp. / См. runtime_traits.hpp. */
bool runtime_public_name(const XmlName &selector, const Property *set)
{
    return set ? set->runtime_public : selector.uri.type == FVM_VALUE_UNDEFINED ||
        (selector.uri.type == FVM_VALUE_STRING && !fvm_value_string_size(&selector.uri));
}


/* EN/RU: See runtime_traits.hpp. / См. runtime_traits.hpp. */
FVM_Result resolve_runtime_trait(Script &script, size_t klass, size_t lexical, bool statics,
                                 const Property *set, const XmlName &name, MemberAccess access,
                                 const ClassMember *&out)
{
    out = 0;
    if (klass == FVM_AVM2_NO_CLASS)
    {
        return FVM_OK;
    }
    const FVM_AVM2Movie &movie = script.movie;
    TraitKey key = {movie.public_namespace, name.local.string, fvm_value_string_size(&name.local)};
    RuntimeMatch match;
    if (set)
    {
        for (size_t i = 0; i < set->name_count; ++i)
        {
            const FVM_Result budget = script.work.step();
            if (budget != FVM_OK)
            {
                return budget;
            }
            key.space = movie.member_names[set->names + i].space;
            match.consider(movie, klass, lexical, statics, key);
        }
    }
    else if (runtime_public_name(name, 0))
    {
        match.consider(movie, klass, lexical, statics, key);
    }
    else if (name.uri.type == FVM_VALUE_STRING)
    {
        const fvm_detail::map<size_t, FVM_Value> &uris = movie.proxy_uris;
        for (fvm_detail::map<size_t, FVM_Value>::const_iterator i = uris.begin(); i != uris.end(); ++i)
        {
            const FVM_Result budget = script.work.step();
            if (budget != FVM_OK)
            {
                return budget;
            }
            if (equal_uri(name.uri, i->second))
            {
                key.space = i->first;
                match.consider(movie, klass, lexical, statics, key);
            }
        }
    }
    if (match.ambiguous)
    {
        return raise_error(script.context, NativeTypeError, "Ambiguous property binding", FVM_AVM2_AMBIGUOUS_BINDING_ERROR);
    }
    if (match.member && access != AnyMember)
    {
        key.space = match.space;
        out = lookup(movie, klass, lexical, statics, key, access);
        return out ? FVM_OK : FVM_NOT_FOUND;
    }
    out = match.member;
    return FVM_OK;
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::find_qualified_scope(const XmlName &selector, const Property *set, bool strict, FVM_Value &out)
{
    FVM_Context *context = script_.context;
    const XmlName fixed = resolve_xml_name(selector, empty_xml_uri());
    const bool public_name = !selector.attribute && runtime_public_name(fixed, set);
    const FVM_Value *fallback = 0;
    for (size_t depth = outer_count_ + scopes_.size(); depth > 0; --depth)
    {
        FVM_Result result = script_.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t index = depth - 1;
        const FVM_Value &scope = scope_at(index);
        const bool dynamic_scope = with_scope_at(index);
        if (dynamic_scope && xml_value(context, scope))
        {
            XmlName key = selector;
            if (selector.uri.type == FVM_VALUE_UNDEFINED && fvm_value_string_size(&selector.local) &&
                selector.local.string[0] == '@')
            {
                result = XmlOperation(*this).selection_name(selector.local, selector.attribute, key);
            }
            XmlName xml;
            if (result == FVM_OK)
            {
                result = xml_resolve_binding(script_, set, key, default_xml_uri(), xml);
            }
            FVM_ObjectRootScope root(context, xml.alternates);
            int present = 0;
            if (result == FVM_OK)
            {
                result = xml_has_name(*scope.object, xml, script_.work, present);
            }
            if (result != FVM_OK || present)
            {
                out = scope;
                return result;
            }
            if (!fallback && xml.attribute)
            {
                fallback = &scope;
            }
            continue;
        }
        if (selector.attribute)
        {
            continue;
        }
        const size_t entry = global_entry(script_, scope);
        if (entry != FVM_AVM2_NO_ENTRY)
        {
            const Property *definition;
            result = runtime_global_trait(script_, entry, set, selector, definition);
            if (result != FVM_OK || definition)
            {
                out = scope;
                return result;
            }
        }
        const size_t klass = class_index(script_.movie, scope);
        const bool statics = klass != FVM_AVM2_NO_CLASS;
        const Instance target = statics ? Instance() : instance(script_.movie, scope);
        const ClassMember *member = 0;
        result = resolve_runtime_trait(script_, statics ? klass : target.index, method_.lexical_class,
                                       statics, set, fixed, AnyMember, member);
        if (result != FVM_OK || member)
        {
            out = scope;
            return result;
        }
        if (public_name && (dynamic_scope || target.storage || script_.owns(scope)))
        {
            int present = 0;
            result = has_public_member(scope, selector.local, present);
            if (result != FVM_OK || present)
            {
                out = scope;
                return result;
            }
        }
    }
    const Property *definition;
    const FVM_Result found = runtime_global_trait(script_, FVM_AVM2_NO_ENTRY, set, selector, definition);
    if (found != FVM_OK)
    {
        return found;
    }
    if (definition)
    {
        return script_.resolve(definition->entry, available_, depth_ + 1, out);
    }
    if (fallback || !strict)
    {
        out = fallback ? *fallback : script_.global();
        return FVM_OK;
    }
    return raise_error(context, NativeReferenceError, "Qualified name is not in scope",
                       FVM_AVM2_DEFINITION_MISSING_ERROR);
}


}
