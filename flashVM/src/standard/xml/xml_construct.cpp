/* Copyright (c) 2026 bhgv
 * EN: Native document construction and lazy per-prototype XML defaults.
 * RU: Создание XML-документов и отложенные свойства каждого прототипа.
 */
#include "xml_internal.hpp"
#include "flashvm/property.h"

namespace fvm_xml
{
namespace
{
typedef fvm_detail::map<fvm_detail::string, unsigned int> Attributes; /* Own property flags. */
const fvm_detail::string defaults_key("$xmlDefaults"); /* Record first initialization, even after field deletion. */
const char content_type[] = "application/x-www-form-urlencoded"; /* Initial XML send MIME type. */


/* [GC:] EN: Add the ordinary XML defaults once to the live prototype, after initial parsing.
 * RU: Добавить обычные начальные поля XML к выбранному прототипу один раз после первого разбора. */
FVM_Result initialize_prototype(FVM_Context *context, FVM_Object *prototype)
{
    if (!prototype || prototype->properties.find(defaults_key) != prototype->properties.end())
    {
        return FVM_OK;
    }
    FVM_Value mime, unset, disabled;
    FVM_Result result = fvm_value_string(&mime, content_type);
    result = fvm_native_result(context, result, &mime);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_undefined(&unset);
    fvm_value_boolean(&disabled, 0);
    Properties properties = prototype->properties;
    Attributes attributes = prototype->attributes;
    properties["xmlDecl"] = unset;
    properties["status"] = number(0);
    properties["loaded"] = unset;
    properties["ignoreWhite"] = disabled;
    properties["docTypeDecl"] = unset;
    properties["contentType"] = mime;
    properties[defaults_key] = disabled;
    attributes[defaults_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    prototype->properties.swap(properties);
    prototype->attributes.swap(attributes);
    return FVM_OK;
}


/* [GC:] EN: Adopt a complete staged XML document into a scripted subclass instance.
 * RU: Установить готовое состояние XML в существующий экземпляр подкласса. */
FVM_Result adopt(FVM_Context *context, FVM_Object *receiver, FVM_Object *staged)
{
    Properties properties = receiver->properties;
    Attributes attributes = receiver->attributes;
    const fvm_detail::string ignore_white("ignoreWhite");
    for (Properties::const_iterator i = staged->properties.begin(); i != staged->properties.end(); ++i)
    {
        if (i->first != ignore_white)
        {
            properties[i->first] = i->second;
        }
    }
    for (Attributes::const_iterator i = staged->attributes.begin(); i != staged->attributes.end(); ++i)
    {
        attributes[i->first] = i->second;
    }
    const fvm_detail::string parent("parent");
    fvm_detail::vector<FVM_Value *> children;
    FVM_Object *data = state(context, staged);
    for (Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
    {
        FVM_Object *child = state(context, i->second.object);
        children.push_back(&child->properties.find(parent)->second);
    }
    const FVM_Result result = initialize_prototype(context, receiver->prototype);
    if (result != FVM_OK)
    {
        return result;
    }
    receiver->properties.swap(properties);
    receiver->attributes.swap(attributes);
    for (size_t i = 0; i < children.size(); ++i)
    {
        *children[i] = object(receiver);
    }
    return FVM_OK;
}


/* [GC:] EN: Build a fresh document or stage the parts of an existing subclass receiver.
 * RU: Создать документ или подготовить состояние для существующего экземпляра подкласса. */
FVM_Result document(FVM_Context *context, FVM_Object *klass, FVM_Object *receiver, bool defaults,
    unsigned int argc, const FVM_Value *argv, FVM_Value *out)
{
    FVM_Object *prototype = receiver ? receiver->prototype : edge(klass, "prototype");
    FVM_Object *node_prototype = edge(klass, "$nodePrototype");
    FVM_Object *staged = 0;
    FVM_Result result = make_node(context, prototype, node_prototype, FVM_XML_DOCUMENT, object(0), &staged);
    if (result == FVM_OK && argc)
    {
        FVM_Value source;
        result = fvm_exec_to_string(context, argv, &source);
        if (result == FVM_OK && receiver)
        {
            FVM_Value whitespace;
            result = fvm_object_get(context, receiver, "ignoreWhite", &whitespace);
            if (result == FVM_OK)
            {
                staged->properties["ignoreWhite"] = whitespace;
            }
        }
        if (result == FVM_OK)
        {
            result = parse(context, staged, source);
        }
    }
    if (result == FVM_OK && receiver)
    {
        result = adopt(context, receiver, staged);
    }
    else if (result == FVM_OK && defaults)
    {
        result = initialize_prototype(context, prototype);
    }
    if (result == FVM_OK)
    {
        *out = object(receiver ? receiver : staged);
    }
    return result;
}
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result construct_document(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *capture)
{
    return document(context, static_cast<FVM_Object *>(capture), 0, true, argc, argv, out);
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result invoke_document(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *capture)
{
    FVM_Object *klass = static_cast<FVM_Object *>(capture);
    const bool super = self && self != context->global && context->calling_constructor == klass &&
        context->calling_function == klass;
    if (super && state(context, self))
    {
        return FVM_OK; /* An already initialized native receiver keeps its live tree. */
    }
    return document(context, klass, super ? self : 0, super, argc, argv, out);
}
}
