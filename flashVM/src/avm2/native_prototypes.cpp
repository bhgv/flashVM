/* Copyright (c) 2026 bhgv
 * [GC:] EN: Allocate and retain native AVM2 prototype objects and their functions.
 * RU: Выделять и удерживать нативные прототипы AVM2 и их функции.
 */
#include "native_prototypes.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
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
const char PrototypeKey[] = "prototype"; /* Managed prototype value on the built-in class token. */


/* EN: Describe one exposed method and its declared Function.length.
 * RU: Описать доступный метод и его объявленное Function.length. */
struct MethodSpec
{
    const char *name; /* Exact public method spelling. */
    size_t arity;    /* Declared number of parameters. */
};

const MethodSpec ObjectMethods[] = {
    {"toString", 0}, {"toLocaleString", 0}, {"valueOf", 0},
    {"hasOwnProperty", 1}, {"propertyIsEnumerable", 1}, {"setPropertyIsEnumerable", 2}
}; /* Implemented intrinsic methods of Object.prototype. */

const MethodSpec XmlMethods[] = {
    {"addNamespace", 1}, {"appendChild", 1}, {"attribute", 1}, {"attributes", 0},
    {"child", 1}, {"childIndex", 0}, {"children", 0}, {"comments", 0}, {"contains", 1},
    {"copy", 0}, {"descendants", 1}, {"elements", 1}, {"hasComplexContent", 0},
    {"hasOwnProperty", 1}, {"hasSimpleContent", 0}, {"inScopeNamespaces", 0},
    {"insertChildAfter", 2}, {"insertChildBefore", 2}, {"length", 0}, {"localName", 0},
    {"name", 0}, {"namespace", 1}, {"namespaceDeclarations", 0}, {"nodeKind", 0},
    {"normalize", 0}, {"parent", 0}, {"prependChild", 1}, {"processingInstructions", 1},
    {"propertyIsEnumerable", 1}, {"removeNamespace", 1}, {"replace", 2},
    {"setChildren", 1}, {"setLocalName", 1}, {"setName", 1}, {"setNamespace", 1},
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
    const size_t count = id == NativeObject ? sizeof(ObjectMethods) / sizeof(*ObjectMethods) :
        sizeof(XmlMethods) / sizeof(*XmlMethods);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value name, function, unbound;
        fvm_value_string(&name, methods[i].name);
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
    out = object(prototype);
    klass.properties[PrototypeKey] = out;
    return FVM_OK;
}
}


/* [GC:] EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
FVM_Result read_native_prototype(Script &script, const FVM_Value &klass, const FVM_Value &name, FVM_Value &out)
{
    if (!core_name(name, PrototypeKey))
    {
        return FVM_NOT_FOUND;
    }
    const GlobalNative id = builtin_class_id(script.context, klass);
    if (id == NativeArray && script.context->array_builtin_prototype)
    {
        out = object(script.context->array_builtin_prototype);
        return FVM_OK;
    }
    if (id != NativeObject && id != NativeXml && id != NativeXmlList)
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


/* EN/RU: See native_prototypes.hpp. / См. native_prototypes.hpp. */
size_t xml_method_arity(const FVM_Value &name)
{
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
    intrinsic = !prototype && xml_method_arity(name) != FVM_AVM2_NO_METHOD;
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
        present = xml_method_arity(name) != FVM_AVM2_NO_METHOD || core_name(name, "toLocaleString");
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
