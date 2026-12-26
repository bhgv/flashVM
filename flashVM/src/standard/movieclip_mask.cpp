/* Copyright (c) 2026 bhgv
 * EN: Link ordinary MovieClips as masks using collector-visible instance state.
 * RU: Связь обычных MovieClip как масок через видимое сборщику состояние.
 */
#include "movieclip_mask.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/execution.h"

namespace
{
using namespace fvm_movieclip_storage;

const fvm_detail::string source_key("script_mask");     /* Private edge from target to mask. */
const fvm_detail::string target_key("script_mask_for"); /* Reciprocal edge from mask to target. */


/* [GC:] EN: Borrow an edge from native data, without script getters or detachment checks.
 * RU: Прочитать ссылку из data без геттеров скрипта и проверки отсоединения. */
FVM_Object *link(FVM_Object *data, const fvm_detail::string &key)
{
    const Properties::const_iterator value = data->properties.find(key);
    return value != data->properties.end() && value->second.type == FVM_VALUE_OBJECT ? value->second.object : 0;
}


/* [GC:] EN: Reject a source containing clip or a cycle along active mask edges.
 * RU: Отклонить source, содержащий clip, или цикл ссылок между масками. */
bool can_mask(FVM_Object *clip, FVM_Object *source, const fvm_detail::string &key)
{
    unsigned int length = 0;
    for (FVM_Object *node = source; node; node = link(node->resource_result.object, key))
    {
        FVM_Object *data = 0;
        if (++length > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH || node == clip || node->owner != clip->owner ||
            state(node, data) != FVM_OK)
        {
            return false;
        }
    }
    length = 0;
    for (FVM_Object *node = parent(clip); node; node = parent(node))
    {
        if (++length > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH || node == source)
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Remove a reciprocal edge only when it still refers to expected.
 * RU: Удалить обратную ссылку, если она по-прежнему указывает на expected. */
void unlink(FVM_Object *clip, const fvm_detail::string &key, FVM_Object *expected)
{
    FVM_Object *data = 0;
    if (state(clip, data) == FVM_OK && link(data, key) == expected)
    {
        data->properties.erase(key);
    }
}
}


/* [GC:] EN/RU: See movieclip_mask.hpp. / См. movieclip_mask.hpp. */
FVM_Result fvm_movieclip_set_mask(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    FVM_Object *target_data = 0;
    if (state(clip, target_data) != FVM_OK || fvm_movieclip_is_class_prototype(clip))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    if (!count)
    {
        return FVM_OK;
    }

    const fvm_detail::string &from = source_key;
    const fvm_detail::string &to = target_key;
    FVM_Object *previous = link(target_data, from);
    if (args->type == FVM_VALUE_NULL || args->type == FVM_VALUE_UNDEFINED)
    {
        unlink(previous, to, clip);
        target_data->properties.erase(from);
        context->stage_update_pending = true;
        return FVM_OK;
    }
    FVM_Value resolved = *args;
    if (args->type == FVM_VALUE_STRING)
    {
        const FVM_Result result = fvm_exec_resolve_clip(context, clip, args, 0, &resolved);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Object *source = resolved.type == FVM_VALUE_OBJECT ? resolved.object : 0;
    FVM_Object *source_data = 0;
    if (!source || source->owner != context || source == previous || state(source, source_data) != FVM_OK ||
        fvm_movieclip_is_class_prototype(source) || !can_mask(clip, source, from))
    {
        return FVM_OK;
    }
    bool removed = false;
    FVM_Result status = fvm_movieclip_scene_removed(context, source, &removed);
    if (status != FVM_OK || removed)
    {
        return status;
    }
    /* [GC:] Allocate both replacements before unlinking the previous partners. */
    Properties next_target = target_data->properties;
    Properties next_source = source_data->properties;
    next_target[from] = object(source);
    next_source[to] = object(clip);
    unlink(previous, to, clip);
    unlink(link(source_data, to), from, source);
    target_data->properties.swap(next_target);
    source_data->properties.swap(next_source);
    context->stage_update_pending = true;
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_mask.hpp. / См. movieclip_mask.hpp. */
FVM_Result fvm_movieclip_mask_link(FVM_Context *context, FVM_Object *clip, bool reverse, FVM_Object *&other,
    FVM_Object *root, bool *inside_root)
{
    other = 0;
    if (inside_root)
    {
        *inside_root = false;
    }
    FVM_Object *data = 0;
    if (state(clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_detail::string &key = reverse ? target_key : source_key;
    FVM_Object *candidate = link(data, key);
    if (!candidate)
    {
        return FVM_OK;
    }
    FVM_Object *candidate_data = 0;
    const fvm_detail::string &reciprocal = reverse ? source_key : target_key;
    if (candidate == clip || candidate->owner != context || state(candidate, candidate_data) != FVM_OK ||
        link(candidate_data, reciprocal) != clip)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool removed = false;
    FVM_Result status = fvm_movieclip_scene_removed_until(context, candidate, root, &removed);
    const bool contained = root && status == FVM_OK;
    if (root && status == FVM_NOT_FOUND)
    {
        status = fvm_movieclip_scene_removed(context, candidate, &removed);
    }
    if (status == FVM_OK && !removed)
    {
        other = candidate;
        if (inside_root)
        {
            *inside_root = contained;
        }
    }
    return status;
}


/* [GC:] EN/RU: See movieclip_mask.hpp. / См. movieclip_mask.hpp. */
FVM_Result fvm_movieclip_script_mask_hit(FVM_Context *context, FVM_Object *clip, double x, double y, bool &inside, bool spatial)
{
    inside = false;
    FVM_Object *partner = 0;
    FVM_Result status = fvm_movieclip_mask_link(context, clip, true, partner);
    if (status != FVM_OK || partner)
    {
        return status;
    }
    status = fvm_movieclip_mask_link(context, clip, false, partner);
    if (status == FVM_OK && partner)
    {
        return fvm_movieclip_mask_outline_hit(context, partner, x, y, inside, spatial);
    }
    inside = status == FVM_OK;
    return status;
}


/* [GC:] EN/RU: See movieclip_mask.hpp. / См. movieclip_mask.hpp. */
void fvm_movieclip_forget_mask(FVM_Object *clip)
{
    FVM_Object *data = 0;
    if (state(clip, data) == FVM_OK)
    {
        unlink(link(data, source_key), target_key, clip);
        unlink(link(data, target_key), source_key, clip);
        data->properties.erase(source_key);
        data->properties.erase(target_key);
    }
}
