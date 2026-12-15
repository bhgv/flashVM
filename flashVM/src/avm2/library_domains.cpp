/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish lexical application domains and owner-local security tokens.
 * RU: Предоставлять лексические домены приложений и маркеры безопасности владельца.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "native_prototypes.hpp"
#include "reflection.hpp"
#include "runtime_globals.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../gc/common/weak_object.hpp"
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char ApplicationKey[] = "__avm2_application_domain"; /* Managed facade on the verified domain. */
const char SecurityKey[] = "__avm2_security_domain"; /* Owner-local security token. */
const char NamespaceUri[] = "http://adobe.com/AS3/2006/builtin"; /* AS3 builtin namespace URI. */
const char ProxyUri[] = "http://www.adobe.com/2006/actionscript/flash/proxy"; /* Player 9 proxy namespace. */
const unsigned long AdditionalPlans = LibraryFourth; /* Dense managed list of plans after the primary plan. */
const unsigned int DomainLimit = 64U; /* Work bound for following inherited definition scopes. */
const int DefinitionMissing = 1065;  /* Lookup could not find a visible definition. */
const int ClassNotFound = 1014;       /* The named type has no visible class definition. */


/* [GC:] EN: Release the non-owning parent edge of an imported domain.
 * RU: Освободить невладеющую ссылку на родителя загруженного домена. */
void release_parent(void *raw)
{
    delete static_cast<FVM_WeakObjectRef *>(raw);
}


/* [GC:] EN: Cache one rooted identity per native owner or verified domain.
 * RU: Сохранить удерживаемый идентификатор для владельца либо проверенного домена. */
FVM_Result cached_value(FVM_Object &owner, const char *key, GlobalNative id, FVM_Value &out)
{
    const Properties::const_iterator prior = owner.properties.find(key);
    if (prior != owner.properties.end() && library_value_id(owner.owner, prior->second) == id)
    {
        out = prior->second;
        return FVM_OK;
    }
    const FVM_Result result = new_library_value(owner.owner, id, out);
    if (result == FVM_OK)
    {
        owner.properties[key] = out;
    }
    return result;
}
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result application_domain(FVM_Object &domain, FVM_Value &out)
{
    const FVM_Result result = cached_value(domain, ApplicationKey, NativeApplicationDomain, out);
    if (result == FVM_OK && !load_object(out.object, LibraryFirst))
    {
        out.object->indexed[LibraryFirst] = object(&domain);
    }
    return result;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result bind_application_domain(FVM_Object &domain, FVM_Object &target)
{
    FVM_Context *context = domain.owner;
    if (target.owner != context || library_value_id(context, object(&target)) != NativeApplicationDomain)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *first = load_object(&target, LibraryFirst);
    FVM_Object *plans = load_object(&target, AdditionalPlans);
    if (first && !plans)
    {
        const FVM_Result created = fvm_object_create(context, &plans);
        if (created != FVM_OK)
        {
            return created;
        }
    }
    FVM_ObjectRootScope rooted(context, plans);
    try
    {
        domain.properties[ApplicationKey] = object(&target);
        if (!first)
        {
            target.indexed[LibraryFirst] = object(&domain);
        }
        else
        {
            plans->indexed[plans->indexed.size()] = object(&domain);
            target.indexed[AdditionalPlans] = object(plans);
        }
    }
    catch (const std::bad_alloc &)
    {
        domain.properties.erase(ApplicationKey);
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result security_domain(FVM_Context *context, FVM_Value &out)
{
    return cached_value(*context->global, SecurityKey, NativeSecurityDomain, out);
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result library_namespace_value(Script &script, GlobalNative id, FVM_Value &out)
{
    const FVM_Value cached = load_slot(script.movie.resource, id);
    if (cached.type == FVM_VALUE_OBJECT)
    {
        out = cached;
        return FVM_OK;
    }
    const FVM_Result result = new_library_value(script.context, NativeNamespace, out);
    if (result == FVM_OK)
    {
        fvm_value_string(&out.object->indexed[LibraryFirst], id == NativeAS3Namespace ? NamespaceUri : ProxyUri);
        fvm_value_undefined(&out.object->indexed[LibrarySecond]);
        script.movie.resource->indexed[id] = out;
    }
    return result;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::construct_domain(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const bool context_class = id == NativeLoaderContext;
    if (count > (context_class ? 3U : 1U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of domain arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    fvm_value_boolean(&values[0], 0);
    values[1] = object(0);
    values[2] = object(0);
    const Type types[] = {BooleanType, ApplicationDomainType, SecurityDomainType};
    FVM_Result result = FVM_OK;
    for (size_t i = 0; result == FVM_OK && i < count; ++i)
    {
        const size_t slot = context_class ? i : 1;
        values[slot] = args[i];
        result = frame_.coerce_operand(values[slot], types[slot], FVM_AVM2_NO_CLASS);
    }
    if (result == FVM_ERROR)
    {
        return raise_error(context, NativeTypeError, "Incompatible domain argument", FVM_AVM2_COERCION_ERROR);
    }
    if (result == FVM_OK)
    {
        result = new_library_value(context, id, out);
    }
    if (result == FVM_OK)
    {
        out.object->indexed[LibraryFirst] = context_class ? values[0] : object(0);
        out.object->indexed[LibrarySecond] = values[1];
        out.object->indexed[LibraryThird] = values[2];
    }
    return result;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::contextual(const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    Script &script = frame_.script_;
    if (!core_name(name, "currentDomain"))
    {
        return read_native_prototype(script, receiver, name, out);
    }
    const GlobalNative id = builtin_class_id(script.context, receiver);
    if (id == NativeApplicationDomain)
    {
        return application_domain(*script.movie.resource, out);
    }
    return id == NativeSecurityDomain ? security_domain(script.context, out) : FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::lookup(FVM_Object *scope, const FVM_Value &name, bool exists, FVM_Value &out)
{
    Script &script = frame_.script_;
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(script.context, values);
    values[0] = name;
    FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
    if (result != FVM_OK)
    {
        return result;
    }
    result = lookup_application_definition(script, *scope, values[0], exists, frame_.available_, frame_.depth_ + 1, out);
    if (result != FVM_NOT_FOUND)
    {
        return result;
    }
    if (exists)
    {
        fvm_value_boolean(&out, 0);
        return FVM_OK;
    }
    return raise_error(script.context, NativeReferenceError, "Definition is not in this ApplicationDomain", DefinitionMissing);
}


namespace
{


/* [GC:] EN: Visit live plans in domain order until lookup returns a result other than NOT_FOUND.
 * Charge the caller for each additional plan and parent edge. Root the current facade.
 * RU: Обойти живые планы в порядке домена до результата lookup, отличного от NOT_FOUND.
 * Учесть дополнительные планы и родителей в бюджете. Удерживать текущий домен. */
template <typename Lookup>
FVM_Result visit_domains(Script &script, FVM_Object &scope, const Lookup &lookup)
{
    fvm_detail::vector<FVM_Value> search(1);
    FVM_ValueVectorRootScope roots(script.context, search);
    search[0] = object(&scope);
    for (unsigned int level = 0; search[0].object && level < DomainLimit; ++level)
    {
        FVM_Object *current = search[0].object;
        FVM_AVM2Movie *primary = fvm_avm2_domain_plan(load_object(current, LibraryFirst));
        FVM_Result result = lookup(primary);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
        FVM_Object *plans = load_object(current, AdditionalPlans);
        if (plans)
        {
            for (size_t i = 0; i < plans->indexed.size(); ++i)
            {
                result = script.work.step();
                if (result != FVM_OK)
                {
                    return result;
                }
                FVM_AVM2Movie *member = fvm_avm2_domain_plan(load_object(plans, i));
                result = lookup(member);
                if (result != FVM_NOT_FOUND)
                {
                    return result;
                }
            }
        }
        result = read_parent_domain(*current, search[0]);
        if (result == FVM_OK)
        {
            result = script.work.step();
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Borrow the arguments of one reflective name lookup during the domain walk.
 * RU: Заимствовать аргументы поиска через рефлексию во время обхода доменов. */
struct ReflectiveLookup
{
    Script &script;       /* Calling script and execution budget. */
    const FVM_Value &name; /* Counted reflective name. */
    bool probe;           /* Check presence without initialization. */
    size_t available;     /* Stack capacity offered to the script initializer. */
    unsigned int depth;   /* Depth for the script initializer. */
    FVM_Value &out;       /* Destination for a found value. */


    /* [GC:] EN: Look up a reflective name in plan, or leave further plans to the visitor.
     * RU: Найти имя через рефлексию в plan либо продолжить обход планов. */
    FVM_Result operator()(FVM_AVM2Movie *plan) const
    {
        return lookup_definition(script, plan, name, probe, available, depth, out);
    }
};


/* EN: Find a visible external export for which the runtime has a package binding.
 * RU: Найти видимый внешний экспорт с привязкой к пакету времени исполнения. */
FVM_Result package_trait(Script &script, const Property &binding, FVM_AVM2Movie *plan, const Property *&target)
{
    if (!plan || plan == &script.movie)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result result = public_global_trait(script, *plan, binding.xml_name.uri, binding.xml_name.local, target);
    if (result == FVM_OK && (!target ||
        (target->binding != SlotBinding && target->binding != MethodBinding && target->binding != ClassBinding)))
    {
        return FVM_NOT_FOUND;
    }
    return result;
}


/* EN: Borrow the arguments of one qualified external lexical binding during the domain walk.
 * RU: Заимствовать аргументы поиска внешнего лексического имени при обходе доменов. */
struct PackageLookup
{
    Script &script;          /* Calling script and execution budget. */
    const Property &binding; /* Exact external QName. */
    size_t available;        /* Stack capacity offered to the script initializer. */
    unsigned int depth;      /* Depth for the script initializer. */
    FVM_Value &out;           /* Destination for the exporting global or its class token. */
    bool class_type;          /* Resolve only a class trait when used as a type. */


    /* [GC:] EN: Initialize the visible exporting script for a compatible trait and return its global.
     * RU: Инициализировать видимый скрипт с подходящим трейтом и вернуть его глобал. */
    FVM_Result operator()(FVM_AVM2Movie *plan) const
    {
        const Property *target = 0;
        FVM_Result result = package_trait(script, binding, plan, target);
        if (result != FVM_OK)
        {
            return result;
        }
        if (class_type && target->binding != ClassBinding)
        {
            return raise_error(script.context, NativeVerifyError, "ApplicationDomain type is not a class", ClassNotFound);
        }
        FVM_Object *root = 0;
        result = private_object(plan->library, "root", root);
        if (result != FVM_OK)
        {
            return result;
        }
        Script owner(script.context, *plan, target->entry, root, script.work);
        result = owner.initialize(available, depth);
        if (result == FVM_OK)
        {
            if (class_type)
            {
                return owner.get(target->target, out);
            }
            out = owner.global();
        }
        return result;
    }
};


/* EN: Match an exception against linked class metadata while the throw is pending.
 * RU: Сопоставить ожидающее исключение с метаданными связанного класса. */
struct PackageClassMatch
{
    Script &script;         /* Caller and execution budget. */
    const Property &binding; /* Exact external QName. */
    const FVM_Value &value; /* Borrowed rooted value. */
    bool &matched;          /* Result for the first visible export. */


    /* EN: Check the declaring class in the verified plan without running a script.
     * RU: Проверить объявленный класс в проверенном плане без запуска скрипта. */
    FVM_Result operator()(FVM_AVM2Movie *plan) const
    {
        const Property *target = 0;
        const FVM_Result result = package_trait(script, binding, plan, target);
        if (result == FVM_OK && target->binding == ClassBinding)
        {
            const size_t slot = plan->entries[target->entry].slots + target->target;
            matched = matches_type(*plan, value, ClassInstanceType, plan->slots[slot].klass);
        }
        return result;
    }
};
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result lookup_application_definition(Script &script, FVM_Object &scope, const FVM_Value &name,
                                         bool probe, size_t available, unsigned int depth, FVM_Value &out)
{
    const ReflectiveLookup lookup = {script, name, probe, available, depth, out};
    return visit_domains(script, scope, lookup);
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result resolve_package_global(Script &script, const Property &binding, size_t available,
                                  unsigned int depth, FVM_Value &out)
{
    if (!script.movie.resource)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value scope;
    const FVM_Result result = application_domain(*script.movie.resource, scope);
    const PackageLookup lookup = {script, binding, available, depth, out, false};
    return result == FVM_OK ? visit_domains(script, *scope.object, lookup) : result;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result resolve_application_class(Script &script, size_t property, size_t available, unsigned int depth,
                                     FVM_AVM2Movie *&domain, size_t &klass)
{
    FVM_Value scope, token;
    FVM_Result result = script.movie.resource ? application_domain(*script.movie.resource, scope) : FVM_NOT_FOUND;
    if (result == FVM_OK)
    {
        const PackageLookup lookup = {script, script.movie.properties[property], available, depth, token, true};
        result = visit_domains(script, *scope.object, lookup);
    }
    if (result == FVM_OK)
    {
        domain = fvm_avm2_class_domain(script.context, token);
        klass = domain ? class_index(*domain, token) : FVM_AVM2_NO_CLASS;
        if (klass != FVM_AVM2_NO_CLASS)
        {
            return FVM_OK;
        }
        result = FVM_NOT_FOUND;
    }
    return result == FVM_NOT_FOUND ?
        raise_error(script.context, NativeVerifyError, "ApplicationDomain class was not found", ClassNotFound) : result;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result match_application_class(Script &script, size_t property, const FVM_Value &value, bool &matched)
{
    matched = false;
    FVM_Value scope;
    FVM_Result result = script.movie.resource ? application_domain(*script.movie.resource, scope) : FVM_NOT_FOUND;
    if (result == FVM_OK)
    {
        const PackageClassMatch lookup = {script, script.movie.properties[property], value, matched};
        result = visit_domains(script, *scope.object, lookup);
    }
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result parent_application_domain(FVM_Object &child, FVM_Object &origin)
{
    FVM_Value value;
    const FVM_Result result = application_domain(child, value);
    if (result != FVM_OK || value.object->resource)
    {
        return result;
    }
    FVM_WeakObjectRef *weak = new (std::nothrow) FVM_WeakObjectRef(origin);
    if (!weak)
    {
        return FVM_OUT_OF_MEMORY;
    }
    value.object->resource = weak;
    value.object->release_resource = release_parent;
    return FVM_OK;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result read_parent_domain(FVM_Object &scope, FVM_Value &out)
{
    if (scope.release_resource == release_parent)
    {
        FVM_Object *parent = static_cast<FVM_WeakObjectRef *>(scope.resource)->get();
        if (parent)
        {
            FVM_ObjectRootScope root(scope.owner, parent);
            return application_domain(*parent, out);
        }
    }
    out = object(load_object(&scope, LibrarySecond));
    return FVM_OK;
}
}
