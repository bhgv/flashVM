/* Copyright (c) 2026 bhgv
 * EN: Expose the XML and XMLNode prototypes and tree operations to ActionScript.
 * RU: Прототипы XML и XMLNode и операции с деревом для ActionScript.
 */
#include "xml_internal.hpp"
#include "../base_state.hpp"
#include "../data/data_internal.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/property.h"
#include "flashvm/standard.h"
#include <cstring>

namespace
{
using namespace fvm_xml;

/* EN: Select a node relationship returned to AVM1. / RU: Выбор связи узла для AVM1. */
enum Relation
{
    NODE_TYPE,    /* Public numeric node kind. */
    PARENT_NODE,  /* Immediate containing node. */
    FIRST_CHILD,  /* Earliest child in display order. */
    LAST_CHILD,   /* Latest child in display order. */
    CHILD_NODES,  /* Persistent Array view of direct children. */
    NEXT_SIBLING, /* Next child of the same parent. */
    PREV_SIBLING  /* Previous child of the same parent. */
};


/* [GC:] EN: Return a relationship for self, lazily allocating the childNodes Array.
 * RU: Вернуть связь узла self, при первом чтении childNodes создать массив.
 */
template <Relation relation>
FVM_Result relation_get(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *,
    FVM_Value *out, void *)
{
    FVM_Object *data = state(context, self);
    if (!data)
    {
        return FVM_OK;
    }
    if (relation == NODE_TYPE)
    {
        const unsigned int type = kind(data);
        *out = number(type == FVM_XML_DOCUMENT ? FVM_XML_ELEMENT : type);
        return FVM_OK;
    }
    FVM_Object *parent = edge(data, "parent");
    if (relation == PARENT_NODE)
    {
        *out = object(parent);
        return FVM_OK;
    }
    if (relation == NEXT_SIBLING || relation == PREV_SIBLING)
    {
        *out = object(0);
        FVM_Object *siblings = state(context, parent);
        if (siblings)
        {
            const Slots &list = siblings->indexed;
            for (Slots::const_iterator i = list.begin(); i != list.end(); ++i)
            {
                if (i->second.object == self)
                {
                    if (relation == NEXT_SIBLING)
                    {
                        ++i;
                        if (i != list.end())
                        {
                            *out = i->second;
                        }
                    }
                    else if (i->first)
                    {
                        const Slots::const_iterator previous = list.find(i->first - 1);
                        if (previous != list.end())
                        {
                            *out = previous->second;
                        }
                    }
                    break;
                }
            }
        }
        return FVM_OK;
    }
    if (relation == CHILD_NODES)
    {
        return child_array(context, data, out);
    }
    if (kind(data) == FVM_XML_TEXT)
    {
        return FVM_OK;
    }
    const unsigned long count = (unsigned long)data->indexed.size();
    const Slots::const_iterator child = data->indexed.find(relation == FIRST_CHILD || !count ? 0 : count - 1);
    *out = child == data->indexed.end() ? object(0) : child->second;
    return FVM_OK;
}


/* EN: Define the three read-only QName fields. / RU: Три свойства квалифицированного имени. */
enum NamePart
{
    LOCAL_NAME,    /* Portion after the namespace separator. */
    NAME_PREFIX,   /* Optional portion before the separator. */
    NAMESPACE_URI  /* Namespace resolved against ancestor declarations. */
};


/* [GC:] EN: Resolve a qualified component of self.nodeName into out.
 * RU: Получить компонент квалифицированного имени self.nodeName в out.
 */
template <NamePart part>
FVM_Result name_get(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *,
    FVM_Value *out, void *)
{
    *out = object(0);
    if (!state(context, self))
    {
        return FVM_OK;
    }
    FVM_Value name;
    FVM_Result result = fvm_object_get(context, self, "nodeName", &name);
    if (result != FVM_OK || name.type != FVM_VALUE_STRING)
    {
        return result;
    }
    const size_t size = fvm_string_size(name);
    const char *separator = (const char *)std::memchr(name.string, ':', size);
    const size_t prefix_size = separator ? (size_t)(separator - name.string) : 0;
    if (part == NAMESPACE_URI)
    {
        FVM_Value prefix;
        result = fvm_value_string_bytes(&prefix, name.string, prefix_size);
        return result == FVM_OK ? namespace_value(context, self, prefix, false, out) : result;
    }
    const size_t begin = part == LOCAL_NAME && separator ? prefix_size + 1 : 0;
    result = fvm_value_string_bytes(out, name.string + begin, part == LOCAL_NAME ? size - begin : prefix_size);
    return fvm_native_result(context, result, out);
}


/* [GC:] EN: Return self's name or text according to the requested property and node kind.
 * RU: Вернуть имя или текст self согласно запрошенному свойству и типу узла. */
template <bool text>
FVM_Result label_get(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out,
    void *)
{
    FVM_Object *data = state(context, self);
    *out = data && (kind(data) == FVM_XML_TEXT) == text ? label(data) : object(0);
    return FVM_OK;
}


/* [GC:] EN: Coerce a defined assignment to the writable node name or its text.
 * RU: Преобразовать заданное значение при записи имени или текста узла. */
FVM_Result label_set(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    FVM_Object *data = state(context, self);
    if (!data || !argc || argv[0].type == FVM_VALUE_UNDEFINED)
    {
        return FVM_OK;
    }
    FVM_Value text;
    const FVM_Result result = fvm_exec_to_string(context, argv, &text);
    return result == FVM_OK ? fvm_base_store_data(context, data, "label", text, false) : result;
}


/* [GC:] EN: Look up a URI or prefix from argv[0] using self's in-scope declarations.
 * RU: Найти URI или префикс из argv[0] в области видимости self.
 */
template <bool reverse>
FVM_Result namespace_get(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    *out = object(0);
    return argc && state(context, self) ? namespace_value(context, self, argv[0], reverse, out) : FVM_OK;
}


/* [GC:] EN: Append argv[0] to self or insert it before argv[1].
 * RU: Добавить argv[0] к self или вставить перед argv[1].
 */
template <bool insert>
FVM_Result add_child(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    if (!argc || argv[0].type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_Object *before = 0;
    if (insert && argc > 1)
    {
        if (argv[1].type != FVM_VALUE_OBJECT && argv[1].type != FVM_VALUE_NULL &&
            argv[1].type != FVM_VALUE_UNDEFINED)
        {
            return FVM_OK;
        }
        before = argv[1].type == FVM_VALUE_OBJECT ? argv[1].object : 0;
    }
    return move_node(context, self, argv[0].object, before);
}


/* [GC:] EN: Detach self from its parent. / RU: Удалить self из списка детей родителя. */
FVM_Result detach(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    return remove_node(context, self);
}


/* [GC:] EN: Report whether self has direct children. / RU: Сообщить, есть ли дети у self. */
FVM_Result has_children(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = state(context, self);
    fvm_value_boolean(out, data && !data->indexed.empty());
    return FVM_OK;
}


/* [GC:] EN: Clone self, including descendants when argv[0] is true after coercion.
 * RU: Скопировать self вместе с потомками, если argv[0] преобразуется в true.
 */
FVM_Result clone(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    if (!state(context, self))
    {
        return FVM_OK;
    }
    FVM_Value deep;
    fvm_value_boolean(&deep, 0);
    FVM_Result result = argc ? fvm_exec_to_boolean(context, argv, &deep) : FVM_OK;
    FVM_Object *copy = 0;
    FVM_ExecutionWorkScope work(context);
    if (result == FVM_OK)
    {
        result = clone_node(context, self, deep.boolean != 0, &copy, work, 0);
    }
    if (result == FVM_OK)
    {
        *out = object(copy);
    }
    return result;
}


/* [GC:] EN: Serialize self into out as XML. / RU: Записать self в out в виде XML. */
FVM_Result to_string(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return state(context, self) ? stringify(context, self, out) : FVM_OK;
}


/* [GC:] EN: Coerce argv[0] to XML text and replace self's document contents.
 * RU: Преобразовать argv[0] в текст XML и заменить содержимое документа self.
 */
FVM_Result parse_xml(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    FVM_Object *data = state(context, self);
    if (!data || kind(data) != FVM_XML_DOCUMENT)
    {
        return FVM_OK;
    }
    FVM_Value text;
    const FVM_Result result = argc ? fvm_exec_to_string(context, argv, &text) : fvm_value_string_bytes(&text, "", 0);
    return result == FVM_OK ? parse(context, self, text) : result;
}


/* [GC:] EN: Construct a detached node from a document's retained node prototype and argv[0].
 * RU: Создать отдельный узел из сохранённого прототипа документа и argv[0].
 */
template <unsigned int type>
FVM_Result create(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    FVM_Object *data = state(context, self);
    if (!data || kind(data) != FVM_XML_DOCUMENT)
    {
        return FVM_OK;
    }
    FVM_Object *prototype = edge(data, "nodePrototype"), *node = 0;
    FVM_Value text;
    FVM_Result result = argc ? fvm_exec_to_string(context, argv, &text) : fvm_value_string_bytes(&text, "", 0);
    if (result == FVM_OK)
    {
        result = make_node(context, prototype, prototype, type, text, &node);
    }
    if (result == FVM_OK)
    {
        *out = object(node);
    }
    return result;
}


/* [GC:] EN: Use the captured class to construct XML from source or XMLNode from kind and text.
 * RU: Использовать сохранённый класс для создания XML из текста или XMLNode из типа и текста.
 */
template <bool document>
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *userdata)
{
    FVM_Object *klass = static_cast<FVM_Object *>(userdata);
    FVM_Object *prototype = edge(klass, "prototype");
    FVM_Object *node_prototype = document ? edge(klass, "$nodePrototype") : prototype;
    FVM_Object *node = 0;
    unsigned int type = document ? FVM_XML_DOCUMENT : FVM_XML_ELEMENT;
    if (!document && argc)
    {
        double input = 0;
        const FVM_Result result = fvm_value_to_number(context, argv, &input);
        if (result != FVM_OK)
        {
            return result;
        }
        type = input == FVM_XML_TEXT ? FVM_XML_TEXT : FVM_XML_ELEMENT;
    }
    const unsigned int source = document ? 0 : 1;
    FVM_Value text;
    FVM_Result result = argc > source ?
        fvm_exec_to_string(context, argv + source, &text) : fvm_value_string_bytes(&text, "", 0);
    if (result == FVM_OK)
    {
        result = make_node(context, prototype, node_prototype, type, document ? object(0) : text, &node);
    }
    if (result == FVM_OK && document && argc)
    {
        result = parse(context, node, text);
    }
    if (result == FVM_OK)
    {
        *out = object(node);
    }
    return result;
}


/* EN: Store an XML callback's transport ID and prototype descriptor.
 * RU: Хранение транспортного ID и дескриптора обработчика XML.
 */
struct Binding
{
    unsigned long id;            /* Stable serialized callback ID. */
    const char *name;            /* Own prototype field, null for a constructor. */
    FVM_NativeFunction callback; /* C-native implementation. */
    bool document;              /* Install on XML rather than XMLNode. */
    bool accessor;              /* Install as a read-only property. */
    unsigned int version;       /* SWF property visibility bits. */
};

const Binding bindings[] = { /* XML callback IDs, append new entries without renumbering. */
    {4900, 0, construct<false>, false, false, 0},
    {4901, 0, construct<true>, true, false, 0},
    {4902, "nodeType", relation_get<NODE_TYPE>, false, true, 0},
    {4903, "parentNode", relation_get<PARENT_NODE>, false, true, 0},
    {4904, "firstChild", relation_get<FIRST_CHILD>, false, true, 0},
    {4905, "lastChild", relation_get<LAST_CHILD>, false, true, 0},
    {4906, "childNodes", relation_get<CHILD_NODES>, false, true, 0},
    {4907, "nextSibling", relation_get<NEXT_SIBLING>, false, true, 0},
    {4908, "previousSibling", relation_get<PREV_SIBLING>, false, true, 0},
    {4909, "localName", name_get<LOCAL_NAME>, false, true, FVM_XML_NAMESPACE_VERSION},
    {4910, "prefix", name_get<NAME_PREFIX>, false, true, FVM_XML_NAMESPACE_VERSION},
    {4911, "namespaceURI", name_get<NAMESPACE_URI>, false, true, FVM_XML_NAMESPACE_VERSION},
    {4912, "getNamespaceForPrefix", namespace_get<false>, false, false, FVM_XML_NAMESPACE_VERSION},
    {4913, "getPrefixForNamespace", namespace_get<true>, false, false, FVM_XML_NAMESPACE_VERSION},
    {4914, "appendChild", add_child<false>, false, false, 0},
    {4915, "insertBefore", add_child<true>, false, false, 0},
    {4916, "removeNode", detach, false, false, 0},
    {4917, "hasChildNodes", has_children, false, false, 0},
    {4918, "cloneNode", clone, false, false, 0},
    {4919, "toString", to_string, false, false, 0},
    {4920, "parseXML", parse_xml, true, false, 0},
    {4921, "createElement", create<FVM_XML_ELEMENT>, true, false, 0},
    {4922, "createTextNode", create<FVM_XML_TEXT>, true, false, 0},
    {4923, "nodeName", label_get<false>, false, true, 0},
    {4924, "nodeValue", label_get<true>, false, true, 0},
    {4925, 0, label_set, false, false, 0}};
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result fvm_xml_stage(FVM_Context *context, fvm_xml::Properties &globals)
{
    FVM_Object *prototypes[2] = {0, 0};
    FVM_Object *base = edge(globals["Object"].object, "prototype");
    FVM_Object *function = edge(globals["Function"].object, "prototype");
    const char *const classes[] = {"XMLNode", "XML"};
    for (unsigned int i = 0; i < 2; ++i)
    {
        FVM_Object *klass = 0;
        FVM_Result result = fvm_object_create(context, &klass);
        if (result == FVM_OK)
        {
            result = fvm_object_create(context, prototypes + i);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *prototype = prototypes[i];
        klass->prototype = function;
        prototype->prototype = i ? prototypes[0] : base;
        klass->properties["prototype"] = object(prototype);
        klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
        prototype->properties["constructor"] = object(klass);
        prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
        if (i)
        {
            klass->properties["$nodePrototype"] = object(prototypes[0]);
            klass->attributes["$nodePrototype"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        }
        FVM_NativeEntry entry;
        entry.callback = bindings[i].callback;
        entry.root = klass;
        entry.userdata = klass;
        klass->constructable = klass->invocable = entry;
        globals[classes[i]] = object(klass);
    }
    for (size_t i = 2; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        const Binding &binding = bindings[i];
        if (!binding.name)
        {
            continue;
        }
        FVM_Object *prototype = prototypes[binding.document ? 1 : 0];
        unsigned int flags = FVM_PROPERTY_BUILTIN_FLAGS | binding.version;
        if (binding.accessor)
        {
            prototype->accessors[binding.name].getter = binding.callback;
            flags |= FVM_PROPERTY_READ_ONLY;
        }
        else
        {
            prototype->methods[binding.name].callback = binding.callback;
        }
        prototype->attributes[binding.name] = flags;
    }
    const char *const labels[] = {"nodeName", "nodeValue"};
    for (size_t i = 0; i < sizeof(labels) / sizeof(labels[0]); ++i)
    {
        prototypes[0]->accessors[labels[i]].setter = label_set;
        prototypes[0]->attributes[labels[i]] = FVM_PROPERTY_BUILTIN_FLAGS;
    }
    FVM_Value flag;
    fvm_value_boolean(&flag, 0);
    prototypes[1]->properties["ignoreWhite"] = flag;
    prototypes[1]->properties["status"] = number(0);
    fvm_data::bind(prototypes[1], true);
    return FVM_OK;
}


/* EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
unsigned long fvm_xml_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].callback == callback)
        {
            return bindings[i].id;
        }
    }
    return 0;
}


/* EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_NativeFunction fvm_xml_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].id == id)
        {
            return bindings[i].callback;
        }
    }
    return 0;
}
