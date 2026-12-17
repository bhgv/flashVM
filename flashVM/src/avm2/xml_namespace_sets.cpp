/* Copyright (c) 2026 bhgv
 * [GC:] EN: Prepare linked E4X namespace sets and keep the result rooted during queries.
 * RU: Подготовить связанные наборы пространств E4X и удерживать их на время запроса.
 */
#include "activation.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "native_prototypes.hpp"
#include "xml_value.hpp"
#include "xml_notification.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_compare.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Return the E4X URI for one linked namespace. Private and protected
 * declarations do not denote XML namespaces.
 * RU: Вернуть URI связанного пространства. Закрытые и защищённые имена
 * класса не обозначают пространства XML. */
bool namespace_uri(const FVM_AVM2Movie &movie, size_t space, FVM_Value &out)
{
    if (space == movie.public_namespace)
    {
        out = empty_xml_uri();
        return true;
    }
    const fvm_detail::map<size_t, FVM_Value>::const_iterator uri = movie.proxy_uris.find(space);
    if (uri == movie.proxy_uris.end())
    {
        return false;
    }
    out = uri->second;
    return true;
}


/* [GC:] EN: Copy additional URIs from first into a managed carrier.
 * Caller immediately roots the published object in out.
 * RU: Скопировать дополнительные URI начиная с first в управляемый объект.
 * Вызывающий сразу удерживает опубликованный объект из out. */
FVM_Result copy_uris(Script &script, const Property &binding, size_t first, XmlName &out)
{
    FVM_NativeCallGuard guard(script.context);
    FVM_Object *uris = 0;
    FVM_Result result = fvm_object_create(script.context, &uris);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(script.context, uris);
    for (size_t i = first; i < binding.xml_count; ++i)
    {
        result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value uri;
        if (namespace_uri(script.movie, script.movie.member_names[binding.names + i].space, uri) &&
            !fvm_values_strict_equal(uri, out.uri))
        {
            result = fvm_native_result(script.context, FVM_OK, &uri);
            if (result != FVM_OK)
            {
                return result;
            }
            uris->indexed[uris->indexed.size()] = uri;
        }
    }
    out.alternates = uris;
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_resolve_binding(Script &script, const Property *binding, const XmlName &selector,
                              const FVM_Value &default_uri, XmlName &out)
{
    out = resolve_xml_name(selector, default_uri);
    if (!binding || out.uri.type == FVM_VALUE_NULL)
    {
        return FVM_OK;
    }
    for (size_t i = 0; i < binding->xml_count; ++i)
    {
        const FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value uri;
        if (namespace_uri(script.movie, script.movie.member_names[binding->names + i].space, uri) &&
            !fvm_values_strict_equal(uri, out.uri))
        {
            return copy_uris(script, *binding, i, out);
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::linked_selection(FVM_Object &value, const Property &binding, bool remove, bool deep,
                                          const FVM_Value *assigned, FVM_Value &out)
{
    XmlName selector;
    Script &script = frame_.script_;
    if (!remove && !deep && !assigned && binding.as3_member && binding.member.type != FVM_VALUE_STRING)
    {
        const FVM_Value name = core_member_key(script.movie, binding);
        const GlobalNative type = value.resource_kind == FVM_RESOURCE_AVM2_XML ? NativeXml : NativeXmlList;
        const size_t arity = xml_method_arity(type, name);
        if (arity != FVM_AVM2_NO_METHOD)
        {
            return bind_core_method(script, fvm_movieclip_storage::object(&value), name, arity, out, type);
        }
    }
    const FVM_Result result = xml_resolve_binding(script, &binding, binding.xml_name, frame_.default_xml_uri(), selector);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(script.context, selector.alternates);
    return remove || assigned ? update_selection(value, selector, assigned, out) :
        xml_select(value, selector, deep, script.work, out);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::linked_has(FVM_Object &value, const Property &binding, int &present)
{
    XmlName selector;
    Script &script = frame_.script_;
    const FVM_Result result = xml_resolve_binding(script, &binding, binding.xml_name, frame_.default_xml_uri(), selector);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(script.context, selector.alternates);
    return xml_has_name(value, selector, script.work, present);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::call_member(FVM_Object &value, const FVM_Value &name, size_t count,
                                     const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Value method;
    bool intrinsic = false;
    FVM_Result result = read_xml_prototype_method(script, value, name, method, intrinsic);
    if (result != FVM_OK)
    {
        return result;
    }
    if (intrinsic)
    {
        return call(value, name, count, args, out);
    }
    if (method.type == FVM_VALUE_UNDEFINED)
    {
        if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && xml_notification_method(name))
        {
            return raise_error(script.context, NativeTypeError, "XMLList property is not callable", FVM_AVM2_NONCALLABLE_ERROR);
        }
        if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && value.indexed.size() == 1)
        {
            XmlName key = XmlName();
            key.local = name;
            int present = 0;
            result = xml_has_name(value, resolve_xml_name(key, frame_.default_xml_uri()), script.work, present);
            if (result != FVM_OK)
            {
                return result;
            }
            if (!present)
            {
                return call_member(*value.indexed.begin()->second.object, name, count, args, out);
            }
        }
        return call_simple_string(value, name, count, args, out);
    }
    if (method.type == FVM_VALUE_OBJECT && method.object &&
        (method.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION || builtin_class_id(script.context, method) != NoNative))
    {
        FVM_ObjectRootScope roots(script.context, method.object);
        return frame_.call_value(method, fvm_movieclip_storage::object(&value), count, args, out);
    }
    return raise_error(script.context, NativeTypeError, "XML property is not callable", FVM_AVM2_NONCALLABLE_ERROR);
}
}
