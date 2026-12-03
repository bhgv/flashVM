/* Copyright (c) 2026 bhgv
 * EN: Publish XML parse results and maintain document-specific references.
 * RU: Публиковать результаты разбора XML и поддерживать ссылки документа.
 */
#include "xml_internal.hpp"

namespace fvm_xml
{


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result parse(FVM_Context *context, FVM_Object *document, const FVM_Value &input)
{
    FVM_Object *data = state(context, document);
    if (!data || kind(data) != FVM_XML_DOCUMENT || input.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value ignore_white, flag;
    FVM_Result result = fvm_object_get(context, document, "ignoreWhite", &ignore_white);
    if (result == FVM_OK)
    {
        result = fvm_exec_to_boolean(context, &ignore_white, &flag);
    }
    FVM_Object *temporary = 0, *prototype = edge(data, "nodePrototype");
    if (result == FVM_OK)
    {
        result = make_node(context, document->prototype, prototype, FVM_XML_DOCUMENT, object(0), &temporary);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    int status = 0;
    result = parse_into(context, temporary, prototype, input, flag.boolean != 0, status);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *ids = 0;
    Properties entries;
    result = stage_ids(context, document, temporary, ids, entries);
    if (result != FVM_OK)
    {
        return result;
    }
    Properties properties = document->properties;
    const char *const declarations[] = {"xmlDecl", "docTypeDecl"};
    for (size_t i = 0; i < sizeof(declarations) / sizeof(declarations[0]); ++i)
    {
        const Properties::const_iterator value = temporary->properties.find(declarations[i]);
        if (value == temporary->properties.end())
        {
            properties.erase(declarations[i]);
        }
        else
        {
            properties[declarations[i]] = value->second;
        }
    }
    properties["status"] = number(status);
    if (ids)
    {
        properties["idMap"] = object(ids);
    }
    FVM_Object *staged = state(context, temporary);
    const fvm_detail::string parent("parent");
    /* [GC:] Stage the rewiring list before publishing document state. */
    fvm_detail::vector<FVM_Value *> detached, attached;
    for (Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
    {
        FVM_Object *child = i->second.type == FVM_VALUE_OBJECT ? state(context, i->second.object) : 0;
        if (child)
        {
            detached.push_back(&child->properties.find(parent)->second);
        }
    }
    for (Slots::const_iterator i = staged->indexed.begin(); i != staged->indexed.end(); ++i)
    {
        attached.push_back(&state(context, i->second.object)->properties.find(parent)->second);
    }
    ChildArrayUpdate view(data, staged->indexed);
    document->properties.swap(properties);
    view.publish();
    if (ids)
    {
        ids->properties.swap(entries);
    }
    data->indexed.swap(staged->indexed);
    staged->indexed.clear();
    for (size_t i = 0; i < detached.size(); ++i)
    {
        *detached[i] = object(0);
    }
    for (size_t i = 0; i < attached.size(); ++i)
    {
        *attached[i] = object(document);
    }
    return FVM_OK;
}
}
