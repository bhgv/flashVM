/* Copyright (c) 2026 bhgv
 * EN: Resolve and retain owner-thread movie levels independently of the level-zero display list.
 * RU: Разрешать и удерживать уровни сцены независимо от списка отображения нулевого уровня.
 */
#include "movieclip_levels.hpp"
#include "movieclip_storage.hpp"
#include "movieclip_content.hpp"
#include "../avm2/stage.hpp"
#include "../core/native_call_guard.hpp"
#include "../swf/format_constants.h"
#include "flashvm/movieclip.h"
#include <algorithm>
#include <new>

namespace fvm_movieclip_levels
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Borrow the top native ancestor of the active SWF after a bounded parent walk.
 * RU: Заимствовать верхнего нативного предка текущего SWF после ограниченного обхода. */
static FVM_Object *caller_root(FVM_Context *context)
{
    FVM_Object *clip = context->avm1_base_clip;
    for (unsigned int depth = 0; clip && depth < FVM_MOVIECLIP_QUERY_MAX_DEPTH; ++depth)
    {
        FVM_Object *data = 0;
        if (state(clip, data) != FVM_OK)
        {
            return 0;
        }
        FVM_Object *ancestor = parent(clip);
        if (!ancestor)
        {
            return clip;
        }
        clip = ancestor;
    }
    return 0;
}


/* EN/RU: See movieclip_levels.hpp. / См. movieclip_levels.hpp. */
bool name(const char *text, size_t size, bool sensitive, unsigned long &level)
{
    const char prefix[] = "_level";
    const size_t prefix_size = sizeof(prefix) - 1;
    if (size <= prefix_size || (text[prefix_size] == '0' && size != prefix_size + 1))
    {
        return false;
    }
    for (size_t i = 0; i < prefix_size; ++i)
    {
        const char original = text[i];
        const char ch = !sensitive && original >= 'A' && original <= 'Z' ?
            static_cast<char>(original - 'A' + 'a') : original;
        if (ch != prefix[i])
        {
            return false;
        }
    }
    unsigned long number = 0;
    for (size_t i = prefix_size; i < size; ++i)
    {
        const char ch = text[i];
        if (ch < '0' || ch > '9' || number > (FVM_AVM1_MOVIE_LEVEL_MAX - (ch - '0')) / 10)
        {
            return false;
        }
        number = number * 10 + (ch - '0');
    }
    level = number;
    return true;
}


/* [GC:] EN/RU: See movieclip_levels.hpp. / См. movieclip_levels.hpp. */
FVM_Object *lookup(FVM_Context *context, unsigned long level)
{
    if (!context->swf_levels)
    {
        return level ? 0 : context->swf_root;
    }
    const Slots &roots = context->swf_levels->indexed;
    const Slots::const_iterator entry = roots.find(level);
    return entry == roots.end() ? 0 : entry->second.object;
}


/* [GC:] EN/RU: See movieclip_levels.hpp. / См. movieclip_levels.hpp. */
FVM_Object *published(FVM_Context *context, unsigned long level)
{
    FVM_Object *clip = lookup(context, level);
    FVM_Object *data = 0;
    if (state(clip, data) != FVM_OK)
    {
        return 0;
    }
    const Properties::const_iterator visible = data->properties.find(FVM_MOVIECLIP_LEVEL_VISIBLE_KEY);
    return (visible != data->properties.end() && visible->second.number) ||
        data->properties.find(FVM_MOVIECLIP_CONTENT_RECORD_NAME) != data->properties.end() ? clip : 0;
}


/* [GC:] EN/RU: See movieclip_levels.hpp. / См. movieclip_levels.hpp. */
FVM_Result reserve(FVM_Context *context, unsigned long level, FVM_Object *&clip, bool &created)
{
    created = false;
    clip = lookup(context, level);
    if (clip)
    {
        return FVM_OK;
    }
    if (!level)
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *registry = context->swf_levels;
        FVM_Result result = FVM_OK;
        if (!registry)
        {
            FVM_Object *root = context->swf_root ? context->swf_root : caller_root(context);
            if (!root)
            {
                return FVM_NOT_FOUND;
            }
            result = fvm_object_create(context, &registry);
            if (result == FVM_OK)
            {
                registry->indexed[0] = object(root);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (registry->indexed.size() >= FVM_MOVIECLIP_ADVANCE_MAX_CHILDREN)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Object *next = 0, *data = 0;
        result = fvm_movieclip_create(context, "", 1, &next);
        if (result == FVM_OK)
        {
            result = state(next, data);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        data->properties[FVM_MOVIECLIP_LEVEL_KEY] = number(level);
        data->properties[FVM_MOVIECLIP_LEVEL_VISIBLE_KEY] = number(0);
        data->properties["playing"] = number(FVM_MOVIECLIP_PLAYBACK_STOPPED);
        registry->indexed[level] = object(next);
        context->swf_levels = registry;
        clip = next;
        created = true;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See movieclip_levels.hpp. / См. movieclip_levels.hpp. */
void forget(FVM_Context *context, unsigned long level, FVM_Object *clip)
{
    if (level && lookup(context, level) == clip)
    {
        context->swf_levels->indexed.erase(level);
    }
}


/* [GC:] EN/RU: See movieclip_levels.hpp. / См. movieclip_levels.hpp. */
void snapshot(FVM_Context *context, FVM_Object *root, fvm_detail::vector<FVM_Object *> &out)
{
    if (!context->swf_levels || root != lookup(context, 0))
    {
        return;
    }
    const Slots &roots = context->swf_levels->indexed;
    fvm_detail::vector<unsigned long> order;
    for (Slots::const_iterator entry = roots.begin(); entry != roots.end(); ++entry)
    {
        if (entry->first)
        {
            order.push_back(entry->first);
        }
    }
    std::sort(order.begin(), order.end());
    for (size_t i = 0; i < order.size(); ++i)
    {
        FVM_Object *clip = published(context, order[i]);
        if (clip)
        {
            out.push_back(clip);
        }
    }
}
}


/* [GC:] EN/RU: See flashvm/avm1_movie_loader.h. / См. flashvm/avm1_movie_loader.h. */
extern "C" FVM_Result fvm_avm1_movie_level_action(FVM_Context *context, const FVM_Value *selector,
    int create, FVM_AVM1MovieLevelAction action, void *userdata, int *matched)
{
    using namespace fvm_movieclip_levels;
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !matched || !action || fvm_validate_value(context, selector) != FVM_OK ||
        selector->type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long level = 0;
    const bool sensitive = !context->swf_loaded || context->swf_info.version >= FVM_SWF_VERSION_7;
    *matched = name(selector->string, fvm_string_size(*selector), sensitive, level);
    if (!*matched)
    {
        return FVM_OK;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *clip = lookup(context, level);
        if (!level && !clip)
        {
            clip = caller_root(context);
        }
        bool created = false;
        if (level && create && !clip)
        {
            const FVM_Result result = reserve(context, level, clip, created);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (!clip)
        {
            return FVM_NOT_FOUND;
        }
        const FVM_Result result = action(context, clip, level, userdata);
        if (created && result != FVM_OK)
        {
            forget(context, level, clip);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/movieclip.h. / См. flashvm/movieclip.h. */
extern "C" FVM_Result fvm_movieclip_stage_attached(FVM_Context *context, FVM_Object *clip,
                                                   FVM_Object *root, int *out)
{
    FVM_Object *scene = context ? fvm_avm2::presented_scene(context, root) : root;
    FVM_Result result = fvm_movieclip_attached_to(context, clip, scene, out);
    if (result != FVM_OK || *out || !context->swf_levels || root != fvm_movieclip_levels::lookup(context, 0))
    {
        return result;
    }
    try
    {
        const fvm_movieclip_storage::Slots &roots = context->swf_levels->indexed;
        for (fvm_movieclip_storage::Slots::const_iterator entry = roots.begin(); entry != roots.end(); ++entry)
        {
            if (!entry->first)
            {
                continue;
            }
            result = fvm_movieclip_attached_to(context, clip, entry->second.object, out);
            if (result != FVM_OK || *out)
            {
                return result;
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
