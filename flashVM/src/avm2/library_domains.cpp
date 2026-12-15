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
const unsigned int DomainLimit = 64U; /* Work bound for following inherited definition scopes. */
const int DefinitionMissing = 1065;  /* Lookup could not find a visible definition. */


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
    if (result == FVM_OK)
    {
        out.object->indexed[LibraryFirst] = object(&domain);
    }
    return result;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result bind_application_domain(FVM_Object &domain, FVM_Object &target)
{
    FVM_Context *context = domain.owner;
    if (target.owner != context || library_value_id(context, object(&target)) != NativeApplicationDomain ||
        load_object(&target, LibraryFirst))
    {
        return FVM_UNSUPPORTED;
    }
    target.indexed[LibraryFirst] = object(&domain);
    try
    {
        domain.properties[ApplicationKey] = object(&target);
    }
    catch (const std::bad_alloc &)
    {
        target.indexed[LibraryFirst] = object(0);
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
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(script.context, values);
    values[0] = name;
    FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
    for (unsigned int depth = 0; result == FVM_OK && scope && depth < DomainLimit; ++depth)
    {
        FVM_AVM2Movie *domain = fvm_avm2_domain_plan(load_object(scope, LibraryFirst));
        result = lookup_definition(script, domain, values[0], exists, frame_.available_, frame_.depth_ + 1, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
        result = read_parent_domain(*scope, values[1]);
        if (result == FVM_OK)
        {
            scope = values[1].object;
            result = script.work.step();
        }
    }
    if (result != FVM_OK)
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
