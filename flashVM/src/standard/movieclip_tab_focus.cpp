/* Copyright (c) 2026 bhgv
 * EN: Share the authored tab order with AVM1 tabIndex and the native focus root.
 * RU: Связь авторского порядка Tab, свойства AVM1 tabIndex и нативного фокуса.
 */
#include "movieclip_tab_focus.hpp"
#include "movieclip_button.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "text_edit.hpp"
#include "../avm2/graphics.hpp"
#include "../avm2/input_events.hpp"
#include "../core/numeric_constants.h"
#include "../swf/format_constants.h"
#include "flashvm/input.h"
#include "flashvm/keyboard.h"

namespace
{
using namespace fvm_movieclip_storage;


/* EN: A ranked focus candidate from the retained display-list snapshot.
 * RU: Кандидат на фокус с позицией из удерживаемого снимка сцены. */
struct Candidate
{
    FVM_Object *clip; /* [GC:] Borrowed scene node held by the input dispatcher. */
    double index;     /* Explicit nonnegative tabIndex, or -1 for automatic order. */
    double x;         /* World-space horizontal position for automatic order. */
    double y;         /* World-space vertical position for automatic order. */
    size_t order;     /* Stable display-list order when two keys compare equal. */
};


/* EN: Read flag from object with ordinary Boolean coercion, using fallback if absent.
 * RU: Получить логическое свойство flag объекта object с fallback для undefined. */
FVM_Result read_flag(FVM_Context *context, FVM_Object *object, const char *flag, bool fallback, bool &value)
{
    FVM_Value raw, logical;
    FVM_Result result = fvm_object_get(context, object, flag, &raw);
    if (result != FVM_OK || raw.type == FVM_VALUE_UNDEFINED)
    {
        value = fallback;
        return result;
    }
    result = fvm_exec_to_boolean(context, &raw, &logical);
    value = result == FVM_OK && logical.boolean;
    return result;
}


/* [GC:] EN: Check clip and its ancestors for visibility and tabChildren exclusions.
 * RU: Проверить видимость clip и предков, а также ограничения tabChildren. */
FVM_Result visible(FVM_Context *context, FVM_Object *clip, FVM_ExecutionWorkScope &work, bool &show)
{
    bool removed = false;
    FVM_Result result = fvm_movieclip_scene_removed(context, clip, &removed);
    show = false;
    if (result != FVM_OK || removed)
    {
        return result;
    }
    for (FVM_Object *node = clip; node; node = parent(node))
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        bool allowed = false;
        result = read_flag(context, node, "_visible", true, allowed);
        if (result != FVM_OK || !allowed)
        {
            return result;
        }
        if (node != clip)
        {
            result = read_flag(context, node, "tabChildren", true, allowed);
            if (result != FVM_OK || !allowed)
            {
                return result;
            }
        }
    }
    show = true;
    return FVM_OK;
}


/* [GC:] EN: Read one candidate's explicit index, availability and automatic position.
 * RU: Прочитать индекс Tab, доступность и положение одного кандидата. */
FVM_Result inspect(FVM_Context *context, Candidate &candidate, FVM_ExecutionWorkScope &work, bool &accepted)
{
    FVM_Object *clip = candidate.clip;
    FVM_Object *field = fvm_movieclip_text_field(clip);
    FVM_Object *target = field ? field : clip;
    FVM_Value index;
    FVM_Result result = fvm_object_get(context, target, "tabIndex", &index);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool interactive = context->avm2_domains && fvm_avm2::display_matches(clip, fvm_avm2::InteractiveObjectType);
    const double limit = interactive ? FVM_INT32_MAX_NUMBER : FVM_SWF_TAB_INDEX_MAX;
    if (index.type == FVM_VALUE_NUMBER && index.number >= 0 &&
        index.number <= limit && index.number == std::floor(index.number))
    {
        candidate.index = index.number;
    }
    const bool button = fvm_movieclip_is_button(clip);
    result = read_flag(context, target, "tabEnabled",
        button || fvm_textfield_is_input(field) || candidate.index >= 0, accepted);
    if (result == FVM_OK && accepted && (button ||
        (interactive && fvm_avm2::display_matches(clip, fvm_avm2::MovieClipType))))
    {
        result = read_flag(context, target, "enabled", true, accepted);
    }
    if (result == FVM_OK && accepted && field)
    {
        result = read_flag(context, target, "_visible", true, accepted);
    }
    if (result != FVM_OK || !accepted)
    {
        return result;
    }
    result = visible(context, clip, work, accepted);
    if (result != FVM_OK || !accepted || candidate.index >= 0)
    {
        return result;
    }
    FVM_Affine matrix;
    result = fvm_movieclip_world_matrix(context, clip, matrix);
    if (result == FVM_OK)
    {
        candidate.x = matrix.x0;
        candidate.y = matrix.y0;
    }
    return result;
}


/* EN: Compare two accepted candidates by index or position, with a stable tie break.
 * RU: Сравнить кандидатов по индексу или положению с устойчивым порядком при равенстве. */
bool precedes(const Candidate &left, const Candidate &right)
{
    if (left.index != right.index)
    {
        return left.index < right.index;
    }
    if (left.y != right.y)
    {
        return left.y < right.y;
    }
    if (left.x != right.x)
    {
        return left.x < right.x;
    }
    return left.order < right.order;
}
}


/* [GC:] EN/RU: See movieclip_tab_focus.hpp. / См. movieclip_tab_focus.hpp. */
FVM_Result fvm_movieclip_apply_tab_index(FVM_Object *clip, const FVM_Value &value)
{
    FVM_Object *data = 0;
    FVM_Result result = state(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *field = fvm_movieclip_text_field(clip);
    FVM_Object *target = field ? field : clip;
    if (value.type == FVM_VALUE_UNDEFINED)
    {
        const Properties::const_iterator old = data->properties.find("swf_tab_index");
        const Properties::const_iterator current = target->properties.find("tabIndex");
        if (old != data->properties.end() && current != target->properties.end() &&
            current->second.type == FVM_VALUE_NUMBER && current->second.number == old->second.number)
        {
            target->properties.erase("tabIndex");
        }
        data->properties.erase("swf_tab_index");
        return FVM_OK;
    }
    if (value.type != FVM_VALUE_NUMBER || !(value.number >= 0 && value.number <= FVM_SWF_TAB_INDEX_MAX) ||
        value.number != std::floor(value.number))
    {
        return FVM_INVALID_ARGUMENT;
    }
    data->properties["swf_tab_index"] = value;
    target->properties["tabIndex"] = value;
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_tab_focus.hpp. / См. movieclip_tab_focus.hpp. */
FVM_Result fvm_movieclip_tab_focus(FVM_Context *context, const fvm_detail::vector<FVM_Object *> &scene,
    FVM_ExecutionWorkScope &work)
{
    fvm_detail::vector<Candidate> candidates;
    bool custom = false;
    for (size_t i = 0; i < scene.size(); ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        Candidate candidate = {scene[i], -1, 0, 0, i};
        bool accepted = false;
        result = inspect(context, candidate, work, accepted);
        if (result != FVM_OK)
        {
            return result;
        }
        if (accepted)
        {
            custom = custom || candidate.index >= 0;
            candidates.push_back(candidate);
        }
    }
    FVM_Object *focus = 0;
    const FVM_Result status = fvm_input_get_keyboard_focus(context, &focus);
    if (status != FVM_OK)
    {
        return status;
    }
    const Candidate *current = 0, *first = 0, *next = 0;
    const bool reverse = context->keyboard.down[FVM_KEY_SHIFT] != 0;
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        if (candidates[i].clip == focus && (!custom || candidates[i].index >= 0))
        {
            current = &candidates[i];
            break;
        }
    }
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        const Candidate &candidate = candidates[i];
        if (custom && candidate.index < 0)
        {
            continue;
        }
        if (!first || (reverse ? precedes(*first, candidate) : precedes(candidate, *first)))
        {
            first = &candidate;
        }
        if (current && (reverse ? precedes(candidate, *current) : precedes(*current, candidate)) &&
            (!next || (reverse ? precedes(*next, candidate) : precedes(candidate, *next))))
        {
            next = &candidate;
        }
    }
    const Candidate *selected = next ? next : first;
    if (!selected)
    {
        return FVM_OK;
    }
    bool allowed;
    const FVM_Result result = fvm_avm2::allow_tab_focus(context, focus, selected->clip, work, allowed);
    return result == FVM_OK && allowed ? fvm_selection_focus_clip(context, selected->clip) : result;
}
