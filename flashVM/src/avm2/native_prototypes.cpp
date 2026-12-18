/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain native and authored AVM2 prototypes and evaluate their ancestry.
 * RU: Удерживать нативные и авторские прототипы AVM2 и проверять их цепочки.
 */
#include "native_prototypes.hpp"
#include "xml_notification.hpp"
#include "display_options.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "function_constructor.hpp"
#include "class_layout.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "object_properties.hpp"
#include "reflection.hpp"
#include "xml_value.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "../standard/super.hpp"
#include "flashvm/property.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using fvm_movieclip_storage::object;
const char PrototypeKey[] = "prototype"; /* Managed prototype value on the class token. */


/* EN: Describe one exposed method and its declared Function.length.
 * RU: Описать доступный метод и его объявленное Function.length. */
struct MethodSpec
{
    const char *name; /* Exact public method spelling. */
    size_t arity;    /* Declared number of parameters. */
};

const MethodSpec ObjectMethods[] = {
    {"toString", 0}, {"toLocaleString", 0}, {"valueOf", 0},
    {"hasOwnProperty", 1}, {"propertyIsEnumerable", 1}, {"isPrototypeOf", 1}, {"setPropertyIsEnumerable", 2}
}; /* Implemented intrinsic methods of Object.prototype. */

const MethodSpec XmlMethods[] = {
    {"addNamespace", 1}, {"appendChild", 1}, {"attribute", 1}, {"attributes", 0},
    {"child", 1}, {"childIndex", 0}, {"children", 0}, {"comments", 0}, {"contains", 1},
    {"copy", 0}, {"descendants", 1}, {"elements", 1}, {"hasComplexContent", 0},
    {"hasOwnProperty", 1}, {"hasSimpleContent", 0}, {"inScopeNamespaces", 0},
    {"insertChildAfter", 2}, {"insertChildBefore", 2}, {"length", 0}, {"localName", 0},
    {"name", 0}, {"namespace", 1}, {"namespaceDeclarations", 0}, {"nodeKind", 0},
    {"normalize", 0}, {"notification", 0}, {"parent", 0}, {"prependChild", 1}, {"processingInstructions", 1},
    {"propertyIsEnumerable", 1}, {"removeNamespace", 1}, {"replace", 2},
    {"setChildren", 1}, {"setLocalName", 1}, {"setName", 1}, {"setNamespace", 1}, {"setNotification", 1},
    {"text", 0}, {"toString", 0}, {"toXMLString", 0}, {"valueOf", 0}
}; /* Intrinsic XML and XMLList calls backed by XmlOperation. */


/* [GC:] EN: Return the existing prototype retained by token, or null before publication.
 * RU: Вернуть прототип, удерживаемый token, либо null до публикации. */
FVM_Object *installed_prototype(FVM_Object *token)
{
    if (!token)
    {
        return 0;
    }
    const fvm_movieclip_storage::Properties::const_iterator value = token->properties.find(PrototypeKey);
    return value != token->properties.end() && value->second.type == FVM_VALUE_OBJECT ? value->second.object : 0;
}


/* [GC:] EN: Cache one prototype only after all of its native functions are ready.
 * RU: Опубликовать прототип в кэше после подготовки всех его нативных функций. */
FVM_Result install(Script &script, FVM_Object &klass, GlobalNative id, FVM_Value &out)
{
    FVM_Context *context = script.context;
    FVM_NativeCallGuard guard(context);
    FVM_Object *prototype = 0;
    FVM_Result result = fvm_object_create(context, &prototype);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, prototype);
    prototype->resource_kind = FVM_RESOURCE_OBJECT;
    prototype->resource_result = object(&klass);
    prototype->resource_result_valid = true;
    if (id != NativeObject)
    {
        FVM_Value object_klass, base, key;
        result = builtin_class(script.movie, NativeObject, object_klass);
        fvm_value_string(&key, PrototypeKey);
        if (result == FVM_OK)
        {
            result = read_native_prototype(script, object_klass, key, base);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        prototype->prototype = base.object;
    }
    const MethodSpec *methods = id == NativeObject ? ObjectMethods : XmlMethods;
    const bool inherits_methods = option_constructor_class(id) || id == NativeClass || id == NativeNumber;
    const size_t count = id == NativeObject ? sizeof(ObjectMethods) / sizeof(*ObjectMethods) :
        inherits_methods ? 0 : sizeof(XmlMethods) / sizeof(*XmlMethods);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value name, function, unbound;
        fvm_value_string(&name, methods[i].name);
        if (id == NativeXmlList && xml_notification_method(name))
        {
            continue;
        }
        fvm_value_undefined(&unbound);
        if (id == NativeObject && core_name(name, "toLocaleString"))
        {
            function = prototype->properties.find("toString")->second;
        }
        else
        {
            result = bind_core_method(script, unbound, name, methods[i].arity, function, id);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        prototype->properties[methods[i].name] = function;
        prototype->attributes[methods[i].name] = FVM_PROPERTY_DONT_ENUM;
    }
    if (inherits_methods)
    {
        prototype->properties["constructor"] = object(&klass);
        prototype->attributes["constructor"] = FVM_PROPERTY_DONT_ENUM;
    }
    out = object(prototype);
    klass.properties[PrototypeKey] = out;
    return FVM_OK;
}


/* EN: Read the verified authored class domain represented by token.
 * RU: Прочитать проверенный домен авторского класса, представленный token. */
FVM_AVM2Movie *authored_domain(FVM_Object &token)
{
    return token.resource_kind == FVM_RESOURCE_AVM2_CLASS && token.resource_result_valid &&
        token.resource_result.type == FVM_VALUE_OBJECT ? fvm_avm2_domain_plan(token.resource_result.object) : 0;
}


/* [GC:] EN: Materialize or reuse the verified authored prototype, retaining its base chain.
 * RU: Создать или повторно использовать прототип авторского класса, удерживая цепочку базы. */
FVM_Result authored_prototype(Script &script, FVM_AVM2Movie &domain, size_t index, FVM_Object &token, FVM_Value &out)
{
    if (FVM_Object *existing = installed_prototype(&token))
    {
        out = object(existing);
        return FVM_OK;
    }
    FVM_Result result = script.work.step();
    const Class &klass = domain.classes[index];
    FVM_Value base;
    if (result == FVM_OK && (klass.base_class != FVM_AVM2_NO_CLASS || klass.external_base.movie))
    {
        FVM_Object *parent = class_base_token(domain, index, token);
        if (!parent)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_AVM2Movie &base_domain = klass.external_base.movie ? *klass.external_base.movie : domain;
        const size_t base_index = klass.external_base.movie ? klass.external_base.index : klass.base_class;
        result = authored_prototype(script, base_domain, base_index, *parent, base);
    }
    else if (result == FVM_OK)
    {
        const GlobalNative builtin = klass.base == NativeArray && script.context->array_builtin_prototype ?
            NativeArray : NativeObject;
        FVM_Value parent, key;
        result = builtin_class(domain, builtin, parent);
        fvm_value_string(&key, PrototypeKey);
        if (result == FVM_OK)
        {
            result = read_native_prototype(script, parent, key, base);
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope base_root(script.context, base.object);
    FVM_Object *prototype = 0;
    result = fvm_object_create(script.context, &prototype);
    if (result == FVM_OK)
    {
        prototype->resource_kind = FVM_RESOURCE_OBJECT;
        prototype->prototype = base.object;
        prototype->resource_result = object(&token);
        prototype->resource_result_valid = true;
        out = object(prototype);
        token.properties[PrototypeKey] = out;
    }
    return result;
}
}


/* [GC:] EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
FVM_Result read_native_prototype(Script &script, const FVM_Value &klass, const FVM_Value &name, FVM_Value &out)
{
    if (!core_name(name, PrototypeKey))
    {
        return FVM_NOT_FOUND;
    }
    if (klass.type == FVM_VALUE_OBJECT && klass.object && klass.object->owner == script.context &&
        klass.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION)
    {
        return read_function_instance_prototype(script, *klass.object, out);
    }
    const GlobalNative id = builtin_class_id(script.context, klass);
    if (id == NativeArray && script.context->array_builtin_prototype)
    {
        out = object(script.context->array_builtin_prototype);
        return FVM_OK;
    }
    if (id == NoNative && klass.type == FVM_VALUE_OBJECT && klass.object && klass.object->owner == script.context)
    {
        FVM_AVM2Movie *domain = authored_domain(*klass.object);
        const size_t index = domain ? class_index(*domain, klass) : FVM_AVM2_NO_CLASS;
        if (index != FVM_AVM2_NO_CLASS)
        {
            return authored_prototype(script, *domain, index, *klass.object, out);
        }
    }
    if (id != NativeObject && id != NativeClass && id != NativeXml && id != NativeXmlList &&
        id != NativeNumber && !option_constructor_class(id))
    {
        return FVM_NOT_FOUND;
    }
    if (FVM_Object *prototype = installed_prototype(klass.object))
    {
        out = object(prototype);
        return FVM_OK;
    }
    return install(script, *klass.object, id, out);
}


/* [GC:] EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
FVM_Result read_number_prototype_member(Script &script, const FVM_Value &name, FVM_Value &out)
{
    FVM_Object *prototype = installed_prototype(load_object(script.movie.resource, NativeNumber));
    if (!prototype)
    {
        prototype = installed_prototype(load_object(script.movie.resource, NativeObject));
    }
    if (!prototype)
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    FVM_ObjectRootScope root(script.context, prototype);
    fvm_detail::string key;
    const FVM_Result result = fvm_property_key(name.string, fvm_value_string_size(&name), key);
    return result == FVM_OK ? fvm_object_get_from(script.context, prototype, prototype, key, &out, false, false) : result;
}


/* EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
FVM_Result object_is_prototype(Script &script, const FVM_Value &receiver, const FVM_Value &candidate, FVM_Value &out)
{
    fvm_value_boolean(&out, false);
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || candidate.type == FVM_VALUE_NULL ||
        candidate.type == FVM_VALUE_UNDEFINED || (candidate.type == FVM_VALUE_OBJECT && !candidate.object))
    {
        return FVM_OK;
    }
    FVM_Object &prototype = *receiver.object;
    if (candidate.type == FVM_VALUE_OBJECT && candidate.object == &prototype)
    {
        return FVM_OK;
    }
    const FVM_Value token = prototype.resource_result_valid ? prototype.resource_result : object(0);
    const bool class_prototype = token.type == FVM_VALUE_OBJECT && installed_prototype(token.object) == &prototype;
    if (class_prototype && builtin_class_id(script.context, token) == NativeObject)
    {
        fvm_value_boolean(&out, true);
        return FVM_OK;
    }
    if (candidate.type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    bool matches = false;
    FVM_Result result = has_native_prototype(*candidate.object, &prototype, script.work, matches);
    if (result == FVM_OK && !matches && class_prototype)
    {
        if (FVM_AVM2Movie *domain = authored_domain(*token.object))
        {
            const size_t index = class_index(*domain, token);
            matches = index != FVM_AVM2_NO_CLASS && !domain->classes[index].interface_type &&
                instance_class_token(*domain, instance(*domain, candidate), index) == token.object;
        }
        else
        {
            const GlobalNative id = builtin_class_id(script.context, token);
            matches = (id == NativeXml && candidate.object->resource_kind == FVM_RESOURCE_AVM2_XML) ||
                (id == NativeXmlList && candidate.object->resource_kind == FVM_RESOURCE_AVM2_XML_LIST);
        }
    }
    fvm_value_boolean(&out, matches || (script.context->array_builtin_prototype == &prototype &&
        candidate.object->resource_kind == FVM_RESOURCE_ARRAY));
    return result;
}


/* EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
size_t xml_method_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeXmlList && xml_notification_method(name))
    {
        return FVM_AVM2_NO_METHOD;
    }
    for (size_t i = 0; i < sizeof(XmlMethods) / sizeof(*XmlMethods); ++i)
    {
        if (core_name(name, XmlMethods[i].name))
        {
            return XmlMethods[i].arity;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
FVM_Result read_xml_prototype_method(Script &script, FVM_Object &value, const FVM_Value &name,
                                     FVM_Value &out, bool &intrinsic)
{
    const GlobalNative id = value.resource_kind == FVM_RESOURCE_AVM2_XML ? NativeXml : NativeXmlList;
    FVM_Object *prototype = installed_prototype(load_object(script.movie.resource, id));
    fvm_value_undefined(&out);
    intrinsic = !prototype && xml_method_arity(id, name) != FVM_AVM2_NO_METHOD;
    if (intrinsic)
    {
        return FVM_OK;
    }
    if (!prototype)
    {
        prototype = installed_prototype(load_object(script.movie.resource, NativeObject));
    }
    if (!prototype)
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope root(script.context, prototype);
    fvm_detail::string key;
    const FVM_Result normalized = fvm_property_key(name.string, fvm_value_string_size(&name), key);
    if (normalized != FVM_OK)
    {
        return normalized;
    }
    const FVM_Result result = fvm_object_get_from(script.context, prototype, prototype, key, &out, false, false);
    intrinsic = result == FVM_OK && is_core_prototype_method(script.movie, out, id, name);
    return result;
}


/* EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
FVM_Result xml_prototype_has(Script &script, const FVM_Value &receiver, const FVM_Value &name, int &present)
{
    const GlobalNative id = receiver.object->resource_kind == FVM_RESOURCE_AVM2_XML ? NativeXml : NativeXmlList;
    FVM_Object *prototype = installed_prototype(load_object(script.movie.resource, id));
    if (!prototype)
    {
        present = xml_method_arity(id, name) != FVM_AVM2_NO_METHOD || core_name(name, "toLocaleString");
        prototype = installed_prototype(load_object(script.movie.resource, NativeObject));
        if (present || !prototype)
        {
            return FVM_OK;
        }
    }
    const size_t width = fvm_value_string_size(&name);
    FVM_Result result = fvm_object_has_own_bytes(script.context, prototype, name.string, width, &present);
    if (result == FVM_OK && !present && prototype->prototype)
    {
        result = fvm_object_has_own_bytes(script.context, prototype->prototype, name.string, width, &present);
    }
    return result;
}


/* [GC:] EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
FVM_Result call_object_prototype(Script &script, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "valueOf"))
    {
        out = receiver;
        return FVM_OK;
    }
    FVM_Value label;
    const FVM_Result result = object_class_name(script, receiver, label);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t length = fvm_value_string_size(&label);
    const char Prefix[] = "[object ";
    const size_t prefix = sizeof(Prefix) - 1;
    fvm_detail::vector<char> text(prefix + length + 1);
    std::memcpy(text.begin(), Prefix, prefix);
    std::memcpy(text.begin() + prefix, label.string, length);
    text.back() = ']';
    return fvm_native_result(script.context, fvm_value_string_bytes(&out, text.begin(), text.size()), &out);
}


/* EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
bool is_xml_prototype(Script &script, const FVM_Value &receiver)
{
    return receiver.type == FVM_VALUE_OBJECT && receiver.object &&
        receiver.object == installed_prototype(load_object(script.movie.resource, NativeXml));
}
}
