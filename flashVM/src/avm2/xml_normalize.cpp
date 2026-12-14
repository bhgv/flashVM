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


/* [GC:] EN: Keep the first text node's identity and stage only its replacement bytes.
 * RU: Сохранить идентичность первого текстового узла и подготовить новые байты. */
struct TextEdit
{
    FVM_Object *data; /* State kept alive by the caller's original tree. */
    FVM_Value value;  /* Managed text retained by the native-call guard. */
};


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

typedef fvm_detail::vector<TextEdit> TextEdits;         /* Pending node values. */
typedef fvm_detail::vector<ChildrenEdit> ChildrenEdits; /* Pending tree edges. */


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


/* [GC:] EN: Stage the text run starting at first and advance to the next non-text child.
 * RU: Подготовить текстовый фрагмент с first и перейти к следующему нетекстовому узлу. */
FVM_Result text_run(FVM_Context *context, const Slots &children, size_t &first,
                    Slots &replacement, TextEdits &edits, FVM_ExecutionWorkScope &work)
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
        FVM_Object *data = fvm_xml::state(context, children.find(first)->second.object);
        if (fvm_xml::kind(data) != FVM_XML_TEXT)
        {
            break;
        }
        const FVM_Value label = fvm_xml::label(data);
        const size_t size = fvm_value_string_size(&label);
        if (size > FVM_XML_MAX_BYTES - bytes)
        {
            return FVM_OUT_OF_MEMORY;
        }
        bytes += size;
        content = content || nonspace(label);
        ++first;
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
            const FVM_Value label = fvm_xml::label(fvm_xml::state(context, children.find(i)->second.object));
            const size_t size = fvm_value_string_size(&label);
            if (size)
            {
                std::memcpy(text.begin() + used, label.string, size);
                used += size;
            }
        }
        TextEdit edit;
        edit.data = fvm_xml::state(context, kept.object);
        FVM_Result result = fvm_value_string_bytes(&edit.value, text.begin(), used);
        result = fvm_native_result(context, result, &edit.value);
        if (result != FVM_OK)
        {
            return result;
        }
        edits.push_back(edit);
    }
    return xml_push_child(replacement, kept);
}


/* [GC:] EN: Stage each reachable element's child order without allocating during commit.
 * RU: Подготовить порядок детей достижимых элементов без выделений при публикации. */
FVM_Result stage(FVM_Object *node, FVM_ExecutionWorkScope &work, unsigned int depth,
                 TextEdits &texts, ChildrenEdits &children, fvm_detail::map<size_t, bool> &seen)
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
    const Slots &original = data->indexed;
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
            result = stage(child.object, work, depth + 1, texts, children, seen);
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
    if (replacement.size() != original.size())
    {
        children.push_back(ChildrenEdit(node, data, replacement));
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
    const size_t count = list ? value.indexed.size() : 1;
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result budget = work.step();
        if (budget != FVM_OK)
        {
            return budget;
        }
        FVM_Object &item = list ? *value.indexed.find(i)->second.object : value;
        const FVM_Result result = stage(xml_node(item), work, 0, texts, children, seen);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    for (size_t i = 0; i < texts.size(); ++i)
    {
        texts[i].data->properties.find("label")->second = texts[i].value;
    }
    for (size_t i = 0; i < children.size(); ++i)
    {
        ChildrenEdit &edit = children[i];
        xml_publish_children(*edit.node, *edit.data, edit.children, edit.view);
    }
    out = object(&value);
    return FVM_OK;
}
}
