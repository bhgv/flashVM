/* Copyright (c) 2026 bhgv
 * [GC:] EN: Validate a styled text group before flattening its logical text.
 * RU: Проверить группу перед получением её логического текста.
 */
#include "fte_layout_source.h"
#include "fte_layout_runs.hpp"
#include <cstring>
#include "fte_unicode_boundaries.hpp"
#include "fte_line_style.hpp"
#include "content_group.hpp"
#include "core_members.hpp"
#include "../core/execution_work_scope.hpp"
#include <new>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;
#define FVM_FTE_MAX_CONTENT_NODES 4096U /* Bound traversal / Лимит обхода. */


/* EN: Cursor for an iterative DFS; content remains rooted by the caller.
 * RU: Курсор итеративного DFS; содержимое удерживает вызывающий. */
struct Cursor
{
    FVM_Object *node;   /* Borrowed group or leaf / Заимствованная группа или лист. */
    size_t index;       /* Next child / Следующий ребёнок. */
    bool entered;       /* Node already validated / Узел уже проверен. */
};


/* EN: No inline mirror or nonhorizontal rotation is supported by this profile.
 * RU: В этом профиле не допускаются зеркало и негоризонтальный поворот. */
bool flat(const FVM_Object &node)
{
    const FVM_Value rotation = content_slot(node, Rotation);
    return (core_name(rotation, "auto") || core_name(rotation, "rotate0")) &&
        content_slot(node, Mirror).type == FVM_VALUE_NULL;
}


/* EN: Match the common shaping policy. Faces and paints may vary per run.
 * RU: Проверить общую политику шейпинга. Шрифты и краски могут различаться. */
bool compatible(const FTELineStyle &a, const FTELineStyle &b)
{
    return a.flags == b.flags &&
        std::strcmp(a.language, b.language) == 0;
}


/* EN: Equal requests may shape across a content edge without an artificial
 * font switch. RU: Равные запросы формируются через край листа без смены шрифта. */
bool same_face(const FVM_FTEFaceRequest &a, const FVM_FTEFaceRequest &b)
{
    const size_t size = fvm_value_string_size(&a.family);
    return a.variant == b.variant && a.embedded == b.embedded && a.pixels == b.pixels &&
        size == fvm_value_string_size(&b.family) &&
        (!size || std::memcmp(a.family.string, b.family.string, size) == 0);
}


/* [GC:] EN: Check nodes, aggregate bytes and styles before allocating text.
 * Nonempty leaves contribute runs. Merge adjacent equal face and paint requests.
 * RU: Проверить узлы, сумму байтов и стили до выделения текста.
 * Непустые листья вносят участки; соседние равные шрифты и краски сливаются. */
FVM_Result validate(FVM_Context *context, FVM_Object *root, FVM_Object *&representative,
    fvm_detail::vector<FVM_FTELayoutRun> &runs)
{
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<Cursor> stack;
    const Cursor first = {root, 0, false};
    stack.push_back(first);
    size_t nodes = 0;
    size_t bytes = 0;
    size_t units = 0;
    while (!stack.empty())
    {
        Cursor &cursor = stack.back();
        FVM_Object *node = cursor.node;
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (!cursor.entered)
        {
            cursor.entered = true;
            if (++nodes > FVM_FTE_MAX_CONTENT_NODES)
            {
                return FVM_UNSUPPORTED;
            }
            if (!node || node->owner != context || !flat(*node))
            {
                return FVM_UNSUPPORTED;
            }
            const GlobalNative id = library_value_id(context, object(node));
            if (id == NativeTextElement)
            {
                const FVM_Value text = content_slot(*node, Raw);
                if (text.type != FVM_VALUE_NULL && text.type != FVM_VALUE_STRING)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                const size_t count = fvm_value_string_size(&text);
                if (count > FVM_FTE_BOUNDARY_MAX_BYTES - bytes)
                {
                    return FVM_UNSUPPORTED;
                }
                bytes += count;
                if (count)
                {
                    FTELineStyle admitted;
                    status = fte_line_style(context, *node, admitted);
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                    if (!runs.empty() && !compatible(runs.front().style, admitted))
                    {
                        return FVM_UNSUPPORTED;
                    }
                    size_t length = 0;
                    status = fvm_value_get_utf16(&text, 0, 0, &length);
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                    units += length;
                    if (!representative)
                    {
                        representative = node;
                    }
                    if (!runs.empty() && same_face(runs.back().style.face, admitted.face) &&
                        runs.back().style.color == admitted.color && runs.back().style.alpha == admitted.alpha)
                    {
                        runs.back().last = units;
                    }
                    else
                    {
                        if (runs.size() >= FVM_FTE_MAX_FACE_RUNS)
                        {
                            return FVM_UNSUPPORTED;
                        }
                        const FVM_FTELayoutRun run = {units, admitted};
                        runs.push_back(run);
                    }
                }
                stack.pop_back();
                continue;
            }
            if (id != NativeGroupElement || content_slot(*node, Format).type != FVM_VALUE_NULL)
            {
                return FVM_UNSUPPORTED;
            }
        }
        const VectorValue *children = group_children(*node);
        if (!children || cursor.index == children->elements.size())
        {
            stack.pop_back();
        }
        else
        {
            FVM_Object *child = children->elements[cursor.index++].object;
            if (!child || content_parent(*child) != node || stack.size() >= FVM_FTE_MAX_CONTENT_NODES)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const Cursor next = {child, 0, false};
            stack.push_back(next);
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: Contract in fte_layout_runs.hpp. / Контракт в fte_layout_runs.hpp. */
FVM_Result fvm_fte_group_layout_runs(FVM_Context *context, FVM_Object *content,
    FVM_Value &raw, FVM_Object *&leaf, fvm_detail::vector<FVM_FTELayoutRun> &runs)
{
    if (!context || !content || content->owner != context ||
        library_value_id(context, object(content)) != NativeGroupElement)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *representative = 0;
    fvm_detail::vector<FVM_FTELayoutRun> staged;
    FVM_Result status = validate(context, content, representative, staged);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value text;
    status = fvm_fte_group_text(context, content, 0, &text);
    if (status == FVM_OK)
    {
        raw = text;
        leaf = representative;
        runs.swap(staged);
    }
    return status;
}


/* [GC:] EN/RU: Contract in fte_layout_source.h. / Контракт в fte_layout_source.h. */
extern "C" FVM_Result fvm_fte_layout_source(FVM_Context *context, FVM_Object *content,
    FVM_Value *raw, FVM_Object **leaf)
try
{
    if (!context || !content || content->owner != context || !raw || !leaf)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const GlobalNative id = library_value_id(context, object(content));
    if (id == NativeTextElement)
    {
        const FVM_Value text = content_slot(*content, Raw);
        *raw = text;
        *leaf = text.type == FVM_VALUE_STRING && fvm_value_string_size(&text) ? content : 0;
        return FVM_OK;
    }
    if (id != NativeGroupElement)
    {
        return FVM_UNSUPPORTED;
    }
    fvm_detail::vector<FVM_FTELayoutRun> runs;
    return fvm_fte_group_layout_runs(context, content, *raw, *leaf, runs);
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
catch (...)
{
    return FVM_ERROR;
}
