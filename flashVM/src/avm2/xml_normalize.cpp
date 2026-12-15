/* Copyright (c) 2026 bhgv
 * [GC:] EN: Join adjacent E4X text nodes and publish normalized subtrees together.
 * RU: Объединять соседние текстовые узлы E4X и публиковать изменения поддерева вместе.
 */
#include "xml_edit.hpp"
#include "xml_value.hpp"
#include "../core/native_call_guard.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using fvm_xml::Slots;
using fvm_xml::object;
typedef fvm_detail::vector<char> Text; /* Temporary UTF-8 bytes within the XML output limit. */


/* [GC:] EN: Own a candidate child list and any cached childNodes view.
 * RU: Владеть подготовленным списком детей и возможным видом childNodes. */
struct ChildrenEdit
{
    FVM_Object *node;                /* Original owner node, rooted during normalization. */
    FVM_Object *data;                /* Its private state record. */
    fvm_xml::ChildArrayUpdate view; /* Prepared array update. */
    Slots children;                 /* New ordered child slots. */


    /* EN: Initialize an unused staging slot. / RU: Инициализировать свободную запись. */
    ChildrenEdit() : node(0), data(0), view(0, Slots())
    {
    }


    /* EN: Prepare the child list and its existing view without modifying the tree.
     * RU: Подготовить новый список и существующий вид без изменения дерева. */
    ChildrenEdit(FVM_Object *owner, FVM_Object *state, Slots &replacement)
        : node(owner), data(state), view(state, replacement)
    {
        children.swap(replacement);
    }
};

typedef fvm_detail::map<size_t, FVM_Value> TextEdits;  /* [GC:] Pending managed values indexed by node state identity. */
typedef fvm_detail::vector<ChildrenEdit> ChildrenEdits; /* Pending tree edges. */
typedef fvm_detail::map<size_t, FVM_Object *> Removed; /* [GC:] Selected text nodes whose parent edges must be removed. */


/* EN: Recognize the XML whitespace removed by element normalization.
 * RU: Распознать XML-пробелы, удаляемые нормализацией элемента. */
bool nonspace(const FVM_Value &value)
{
    const size_t size = fvm_value_string_size(&value);
    for (size_t i = 0; i < size; ++i)
    {
        const char ch = value.string[i];
        if (ch != ' ' && ch != '\r' && ch != '\n' && ch != '\t')
        {
            return true;
        }
    }
    return false;
}


/* EN: Borrow the tree node of an entry, decoding XML wrappers for a selection.
 * RU: Заимствовать узел записи, распаковав XML для выборки. */
FVM_Object *entry_node(const FVM_Value &item, bool selection)
{
    return selection ? xml_node(*item.object) : item.object;
}


/* [GC:] EN: Read the current candidate text from an earlier edit or from the original node state.
 * RU: Прочитать подготовленный текст из более ранней правки или из исходного узла. */
FVM_Value candidate(FVM_Object *data, const TextEdits &edits)
{
    const TextEdits::const_iterator prior = edits.find(reinterpret_cast<size_t>(data));
    return prior != edits.end() ? prior->second : fvm_xml::label(data);
}


/* [GC:] EN: Stage the run at first, retaining its original first entry and tracking removed list items.
 * RU: Подготовить фрагмент с first, сохранив первую исходную запись и отметив удаляемые записи списка. */
FVM_Result text_run(FVM_Context *context, const Slots &children, size_t &first,
                    Slots &replacement, TextEdits &edits, FVM_ExecutionWorkScope &work, Removed *removed = 0)
{
    const size_t start = first;
    const FVM_Value kept = children.find(first)->second;
    bool content = false;
    size_t bytes = 0;
    while (first < children.size())
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *node = entry_node(children.find(first)->second, removed != 0);
        FVM_Object *data = fvm_xml::state(context, node);
        if (!data || fvm_xml::kind(data) != FVM_XML_TEXT)
        {
            break;
        }
        const FVM_Value label = candidate(data, edits);
        const size_t size = fvm_value_string_size(&label);
        if (size > FVM_XML_MAX_BYTES - bytes)
        {
            return FVM_OUT_OF_MEMORY;
        }
        bytes += size;
        content = content || (removed ? size != 0 : nonspace(label));
        ++first;
    }
    if (removed)
    {
        for (size_t i = start + (content ? 1 : 0); i < first; ++i)
        {
            FVM_Object *node = entry_node(children.find(i)->second, true);
            (*removed)[reinterpret_cast<size_t>(node)] = node;
        }
    }
    if (!content)
    {
        return FVM_OK;
    }
    if (first - start > 1)
    {
        Text text(bytes);
        size_t used = 0;
        for (size_t i = start; i < first; ++i)
        {
            FVM_Object *node = entry_node(children.find(i)->second, removed != 0);
            const FVM_Value label = candidate(fvm_xml::state(context, node), edits);
            const size_t size = fvm_value_string_size(&label);
            if (size)
            {
                std::memcpy(text.begin() + used, label.string, size);
                used += size;
            }
        }
        FVM_Value edit;
        FVM_Result result = fvm_value_string_bytes(&edit, text.begin(), used);
        result = fvm_native_result(context, result, &edit);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *data = fvm_xml::state(context, entry_node(kept, removed != 0));
        edits[reinterpret_cast<size_t>(data)] = edit;
    }
    return xml_push_child(replacement, kept);
}


/* [GC:] EN: Stage the original child order with explicitly removed text nodes omitted.
 * RU: Подготовить прежний порядок детей, исключив явно удаляемые текстовые узлы. */
FVM_Result filter_removed(FVM_Object *data, const Removed &removed, Slots &filtered, FVM_ExecutionWorkScope &work)
{
    for (Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result == FVM_OK && removed.find(reinterpret_cast<size_t>(i->second.object)) == removed.end())
        {
            result = xml_push_child(filtered, i->second);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Stage each reachable element's child order without allocating during commit.
 * RU: Подготовить порядок детей достижимых элементов без выделений при публикации. */
FVM_Result stage(FVM_Object *node, FVM_ExecutionWorkScope &work, unsigned int depth,
                 TextEdits &texts, ChildrenEdits &children, fvm_detail::map<size_t, bool> &seen,
                 const Removed &removed)
{
    if (!node)
    {
        return FVM_OK;
    }
    FVM_Object *data = fvm_xml::state(node->owner, node);
    if (fvm_xml::kind(data) != FVM_XML_ELEMENT || seen.find(reinterpret_cast<size_t>(node)) != seen.end())
    {
        return FVM_OK;
    }
    if (depth > FVM_XML_MAX_DEPTH)
    {
        return FVM_UNSUPPORTED;
    }
    seen[reinterpret_cast<size_t>(node)] = true;
    Slots filtered;
    if (!removed.empty())
    {
        const FVM_Result result = filter_removed(data, removed, filtered, work);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const Slots &original = removed.empty() ? data->indexed : filtered;
    Slots replacement;
    size_t index = 0;
    while (index < original.size())
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_Value child = original.find(index)->second;
        if (fvm_xml::kind(fvm_xml::state(node->owner, child.object)) == FVM_XML_TEXT)
        {
            result = text_run(node->owner, original, index, replacement, texts, work);
        }
        else
        {
            result = stage(child.object, work, depth + 1, texts, children, seen, removed);
            if (result == FVM_OK)
            {
                result = xml_push_child(replacement, child);
            }
            ++index;
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (replacement.size() != data->indexed.size())
    {
        children.push_back(ChildrenEdit(node, data, replacement));
    }
    return FVM_OK;
}


/* [GC:] EN: Merge text in list order and stage all entries removed from a rooted selection.
 * RU: Объединить текст по порядку списка и подготовить записи, удаляемые из удерживаемой выборки. */
FVM_Result stage_selection(FVM_Object &value, Slots &replacement, TextEdits &texts,
                           Removed &removed, FVM_ExecutionWorkScope &work)
{
    size_t index = 0;
    while (index < value.indexed.size())
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_Value &item = value.indexed.find(index)->second;
        FVM_Object *data = fvm_xml::state(value.owner, entry_node(item, true));
        if (data && fvm_xml::kind(data) == FVM_XML_TEXT)
        {
            result = text_run(value.owner, value.indexed, index, replacement, texts, work, &removed);
        }
        else
        {
            result = xml_push_child(replacement, item);
            ++index;
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Prepare parent edits for removed text whose parent was outside normalized descendants.
 * RU: Подготовить правки родителей удалённого текста вне нормализуемых потомков. */
FVM_Result stage_external_parents(const Removed &removed, ChildrenEdits &children,
                                  fvm_detail::map<size_t, bool> &seen, FVM_ExecutionWorkScope &work)
{
    for (Removed::const_iterator i = removed.begin(); i != removed.end(); ++i)
    {
        FVM_Object *node = i->second;
        FVM_Context *context = node->owner;
        FVM_Object *parent = fvm_xml::edge(fvm_xml::state(context, node), "parent");
        const size_t key = reinterpret_cast<size_t>(parent);
        if (parent && seen.find(key) == seen.end())
        {
            seen[key] = true;
            FVM_Object *data = fvm_xml::state(context, parent);
            Slots filtered;
            const FVM_Result result = filter_removed(data, removed, filtered, work);
            if (result != FVM_OK)
            {
                return result;
            }
            children.push_back(ChildrenEdit(parent, data, filtered));
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_normalize(FVM_Object &value, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_NativeCallGuard guard(value.owner);
    TextEdits texts;
    ChildrenEdits children;
    fvm_detail::map<size_t, bool> seen;
    const bool list = value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
    Slots replacement;
    Removed removed;
    if (list)
    {
        const FVM_Result result = stage_selection(value, replacement, texts, removed, work);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const size_t count = list ? replacement.size() : 1;
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result budget = work.step();
        if (budget != FVM_OK)
        {
            return budget;
        }
        FVM_Object &item = list ? *replacement.find(i)->second.object : value;
        const FVM_Result result = stage(xml_node(item), work, 0, texts, children, seen, removed);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Result external = stage_external_parents(removed, children, seen, work);
    if (external != FVM_OK)
    {
        return external;
    }
    for (TextEdits::const_iterator i = texts.begin(); i != texts.end(); ++i)
    {
        fvm_xml::Properties &fields = reinterpret_cast<FVM_Object *>(i->first)->properties;
        fields.find("label")->second = i->second;
        fields.erase(FVM_XML_CDATA_MARK);
    }
    for (size_t i = 0; i < children.size(); ++i)
    {
        ChildrenEdit &edit = children[i];
        xml_publish_children(*edit.node, *edit.data, edit.children, edit.view);
    }
    if (list)
    {
        value.indexed.swap(replacement);
    }
    out = object(&value);
    return FVM_OK;
}
}
