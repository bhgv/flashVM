/* Copyright (c) 2026 bhgv
 * [GC:] EN: Inspect and update E4X namespace declarations without changing existing expanded names.
 * RU: Читать и изменять объявления пространств E4X с сохранением полных имён.
 */
#include "xml_value.hpp"
#include "xml_namespace_edit.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_compare.hpp"
#include "../standard/base_state.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstring>

#define FVM_E4X_XMLNS_KEY "xmlns" /* Lexical spelling for the default binding. */
#define FVM_E4X_XMLNS_PREFIX "xmlns:" /* Start of a prefixed binding. */

namespace fvm_avm2
{
namespace
{
typedef fvm_xml::Properties Properties; /* Staged lexical attribute maps. */
typedef fvm_detail::string Text;        /* Owned prefix or lexical key. */
/* [GC:] EN: One declaration slated for deletion from a rooted tree.
 * RU: Одно объявление, подготовленное к удалению из удерживаемого дерева. */
struct Removal
{
    FVM_Object *attributes; /* Borrowed lexical map owner. */
    Text key;               /* Owned name of the declaration to erase. */
};

typedef fvm_detail::vector<Removal> Changes; /* Entries retained by the original tree. */


/* EN: Return the declared prefix from a binding key.
 * RU: Прочитать префикс из ключа объявления. */
Text binding_prefix(const Text &key)
{
    const size_t width = sizeof(FVM_E4X_XMLNS_PREFIX) - 1;
    return key.size() > width ? Text(key.c_str() + width, key.size() - width) : Text();
}


/* [GC:] EN: Return declared or inherited namespaces as a fresh Array from the rooted node.
 * RU: Вернуть собственные или унаследованные пространства удерживаемого узла в новом Array. */
FVM_Result namespace_array(FVM_Context *context, FVM_Object *node, bool inherited,
                           FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_NativeCallGuard guard(context);
    Properties bindings, parent_bindings;
    if (node)
    {
        FVM_Result result = fvm_xml::namespace_bindings(node, inherited, bindings, work, true);
        if (result == FVM_OK && !inherited)
        {
            FVM_Object *parent = fvm_xml::edge(fvm_xml::state(context, node), "parent");
            result = fvm_xml::namespace_bindings(parent, true, parent_bindings, work, true);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, 0, &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, array);
    unsigned long length = 0;
    for (Properties::const_iterator i = bindings.begin(); i != bindings.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Properties::const_iterator parent = parent_bindings.find(i->first);
        if (parent != parent_bindings.end() && fvm_values_strict_equal(i->second, parent->second))
        {
            continue;
        }
        const Text spelling = binding_prefix(i->first);
        FVM_Value prefix, item;
        result = fvm_value_string_bytes(&prefix, spelling.c_str(), spelling.size());
        if (result == FVM_OK)
        {
            result = xml_namespace_value(context, i->second, prefix, item);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        array->indexed[length++] = item;
    }
    if (inherited && !length)
    {
        const FVM_Value empty = empty_xml_uri();
        FVM_Value item;
        result = xml_namespace_value(context, empty, empty, item);
        if (result != FVM_OK)
        {
            return result;
        }
        array->indexed[length++] = item;
    }
    fvm_value_number(&array->resource_result, length);
    out = fvm_xml::object(array);
    return FVM_OK;
}


/* [GC:] EN: Stage removal of unused matching bindings in the rooted subtree.
 * RU: Подготовить удаление неиспользуемых подходящих объявлений в удерживаемом поддереве. */
FVM_Result stage_removal(FVM_Object &node, const FVM_Value &uri, const FVM_Value &prefix,
                         unsigned int depth, FVM_ExecutionWorkScope &work, Changes &changes)
{
    if (depth > FVM_XML_MAX_DEPTH)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result result = work.step();
    FVM_Object *data = fvm_xml::state(node.owner, &node);
    if (result != FVM_OK || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        return result;
    }
    FVM_Object *attributes = fvm_xml::edge(&node, "attributes");
    for (Properties::const_iterator i = attributes->properties.begin(); i != attributes->properties.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (!xml_namespace_declaration(i->first.c_str(), i->first.size()) || !fvm_values_strict_equal(i->second, uri))
        {
            continue;
        }
        const Text spelling = binding_prefix(i->first);
        if (prefix.type == FVM_VALUE_STRING &&
            (spelling.size() != fvm_value_string_size(&prefix) ||
             std::memcmp(spelling.c_str(), prefix.string, spelling.size())))
        {
            continue;
        }
        bool used = false;
        result = xml_namespace_used(node, i->first, spelling, true, 0, work, used);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!used)
        {
            const Removal change = {attributes, i->first};
            changes.push_back(change);
        }
    }
    for (fvm_xml::Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
    {
        result = stage_removal(*i->second.object, uri, prefix, depth + 1, work, changes);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::namespace_call(FVM_Object &value, const FVM_Value &name, size_t count,
                                        const FVM_Value *args, FVM_Value &out)
{
    const bool add = core_name(name, "addNamespace");
    const bool remove = core_name(name, "removeNamespace");
    const bool scope = core_name(name, "inScopeNamespaces");
    const bool own = core_name(name, "namespaceDeclarations");
    if (!add && !remove && !scope && !own)
    {
        return FVM_NOT_FOUND;
    }
    if (count != static_cast<size_t>(add || remove))
    {
        return raise_error(value.owner, NativeArgumentError, "Wrong number of XML namespace arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool list = value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
    if (list && value.indexed.size() != 1)
    {
        return raise_error(value.owner, NativeTypeError, "XML namespace method requires one item",
                           FVM_AVM2_XML_SINGLE_ITEM_ERROR);
    }
    FVM_Object &item = list ? *value.indexed.begin()->second.object : value;
    FVM_Object *node = xml_node(item);
    const bool element = node && fvm_xml::kind(fvm_xml::state(value.owner, node)) == FVM_XML_ELEMENT;
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    if (scope || own)
    {
        return namespace_array(value.owner, element ? node : 0, scope, work, out);
    }
    out = fvm_xml::object(&item);
    if (!element)
    {
        return FVM_OK;
    }
    FVM_NativeCallGuard guard(value.owner);
    FVM_Value space = args[0];
    if (library_value_id(value.owner, space) != NativeNamespace)
    {
        const FVM_Result result = LibraryOperation(frame_).construct(NativeNamespace, 1, args, space);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_ObjectRootScope root(value.owner, space.object);
    const FVM_Value uri = load_slot(space.object, LibraryFirst);
    const FVM_Value prefix = load_slot(space.object, LibrarySecond);
    if (add)
    {
        return xml_add_namespace(*node, uri, prefix, work);
    }
    Changes changes;
    const FVM_Result result = stage_removal(*node, uri, prefix, 0, work, changes);
    if (result == FVM_OK)
    {
        for (Changes::iterator i = changes.begin(); i != changes.end(); ++i)
        {
            i->attributes->properties.erase(i->key);
            i->attributes->attributes.erase(i->key);
        }
    }
    return result;
}
}
