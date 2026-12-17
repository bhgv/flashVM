/* Copyright (c) 2026 bhgv
 * EN: Expose stereo routing, volume and balance on a linked Sound.
 * RU: Предоставлять матрицу стерео, громкость и баланс связанного звука.
 */
#include "linked_sound_state.hpp"
#include "linked_sound_completion.hpp"
#include "../core/native_call_guard.hpp"
#include "../swf/sound_source.hpp"
#include "../core/resource_kinds.h"
#include "movieclip_constants.h"
#include "../swf/sound_constants.h"
#include "flashvm/standard.h"
#include <cfloat>
#include <cstring>
#include <new>

namespace fvm_linked_sound
{
namespace
{
using fvm_movieclip_storage::number;
using fvm_movieclip_storage::object;

const char *const profile_key = "sound_profile"; /* Managed clip-wide volume and routing. */
const char *const names[] = {"ll", "lr", "rl", "rr"}; /* Stored AS2 names in native matrix order. */


/* EN: Convert a percentage to an exact bounded native integer.
 * RU: Преобразовать процент в точное целое с ограничением диапазона. */
int percentage(double value, int lower)
{
    return value != value ? 0 : value < lower ? lower : value > FVM_SCRIPT_SOUND_GAIN_MAX ?
        FVM_SCRIPT_SOUND_GAIN_MAX : static_cast<int>(value);
}


/* [GC:] EN: Borrow the optional stored profile of clip without calling script.
 * RU: Получить сохранённую матрицу клипа без вызова сценария. */
FVM_Object *clip_profile(FVM_Object *clip)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *data = 0, *profile = 0;
    return state(clip, data) == FVM_OK && private_object(data, profile_key, profile) == FVM_OK ? profile : 0;
}


/* [GC:] EN: Select the live transform shared by every Sound targeting the same clip.
 * RU: Выбрать актуальную матрицу, общую для Sound с одним клипом назначения. */
FVM_Object *transform_state(FVM_Object *data)
{
    FVM_Object *profile = clip_profile(data->indexed[TARGET].object);
    return profile ? profile : data;
}


/* [GC:] EN: Prepare the writable transform for data and publish a new shared profile if needed.
 * RU: Подготовить изменяемую матрицу data и при необходимости сохранить общий профиль. */
FVM_Result edit_profile(FVM_Context *context, FVM_Object *data, FVM_Object *&profile)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *clip = data->indexed[TARGET].object;
    if (!clip)
    {
        profile = data;
        return FVM_OK;
    }
    FVM_Object *target = 0;
    if (clip->owner != context || state(clip, target) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    profile = clip_profile(clip);
    if (profile)
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_object_create(context, &profile);
    if (result != FVM_OK)
    {
        return result;
    }
    profile->indexed[VOLUME] = data->indexed[VOLUME];
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        const unsigned int key = MATRIX + i;
        profile->indexed[key] = data->indexed[key];
    }
    target->properties[profile_key] = object(profile);
    return FVM_OK;
}


/* [GC:] EN: Return a stable numeric clip token that is never serialized or reused.
 * RU: Получить числовой номер клипа без сериализации и повторного использования. */
FVM_Result scope(FVM_Context *context, FVM_Object *clip, FVM_ScriptSoundRequest &request)
{
    if (!clip)
    {
        request.scope = 0;
        return FVM_OK;
    }
    if (clip->owner != context || clip->resource_kind != FVM_RESOURCE_MOVIECLIP)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!clip->sound_scope)
    {
        if (context->script_sound_sequence == FVM_SCRIPT_SOUND_MAX_TICKET)
        {
            return FVM_OUT_OF_MEMORY;
        }
        clip->sound_scope = ++context->script_sound_sequence;
    }
    request.scope = clip->sound_scope;
    return FVM_OK;
}


/* EN: Copy routing into an owner-thread request. / RU: Скопировать матрицу в запрос владельца. */
void read_transform(FVM_Object *profile, FVM_ScriptSoundRequest &request)
{
    request.volume = static_cast<int>(profile->indexed[VOLUME].number);
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        request.transform[i] = static_cast<int>(profile->indexed[MATRIX + i].number);
    }
}

const unsigned long ExactActive = SOURCE_LIBRARY + 1; /* Select unrounded AS3 profile values. */
const unsigned long ExactVolume = ExactActive + 1;     /* Volume followed by LL, LR, RL, RR. */


/* [GC:] EN: Test whether this is an unmodified AS3 profile.
 * RU: Проверить, действует ли исходный точный профиль AS3. */
bool exact_profile(FVM_Object *profile)
{
    const fvm_movieclip_storage::Slots::const_iterator mark = profile->indexed.find(ExactActive);
    return mark != profile->indexed.end() && mark->second.number == 1;
}

#include "linked_sound_routing.inc"


/* [GC:] EN: Publish a Sound update atomically for the affected native clip
 * scopes, or deliver a single unscoped instance update.
 * RU: Передать изменение Sound атомарно для затронутых клипов либо обновить
 * отдельный экземпляр без привязки к клипу. */
FVM_Result update(FVM_Context *context, FVM_Object *data)
{
    FVM_ScriptSoundRequest request = {};
    request.operation = FVM_SCRIPT_SOUND_TRANSFORM;
    request.instance = static_cast<unsigned long>(data->indexed[INSTANCE].number);
    copy_transform(data, request);
    const FVM_Result result = copy_scope(context, data, request);
    if (result != FVM_OK || !context->script_sound_callback || context->movieclip_sound_busy)
    {
        return result;
    }
    FVM_Object *clip = data->indexed[TARGET].object;
    if (!clip)
    {
        return fvm_linked_sound_deliver(context, data->indexed[SOURCE].object, request);
    }
    try
    {
        effective_routing(clip, request);
        fvm_detail::vector<FVM_ScriptSoundRouting> updates;
        append_routing(clip, request.effective_gains, 1, updates);
        request.routing = updates.begin();
        request.routing_count = updates.size();
        return fvm_linked_sound_deliver(context, data->indexed[SOURCE].object, request);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Publish next's converted scalar format and restore the old one if
 * the owner cannot prepare or deliver the update.
 * RU: Сохранить преобразованный формат next и вернуть прежние значения при
 * ошибке подготовки или передачи изменений. */
FVM_Result apply_profile(FVM_Context *context, FVM_Object *data, const FVM_ScriptSoundRequest &next)
{
    FVM_Object *profile = 0;
    const FVM_Result edited = edit_profile(context, data, profile);
    if (edited != FVM_OK)
    {
        return edited;
    }
    FVM_ScriptSoundRequest before = {};
    read_transform(profile, before);
    profile->indexed[VOLUME] = number(next.volume);
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        profile->indexed[MATRIX + i] = number(next.transform[i]);
    }
    const bool precise = exact_profile(profile);
    if (precise)
    {
        profile->indexed[ExactActive] = number(0);
    }
    const FVM_Result result = update(context, data);
    if (result != FVM_OK)
    {
        if (precise)
        {
            profile->indexed[ExactActive] = number(1);
        }
        profile->indexed[VOLUME] = number(before.volume);
        for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
        {
            profile->indexed[MATRIX + i] = number(before.transform[i]);
        }
    }
    return result;
}
}

#include "clip_sound_transform.inc"


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Object *sound_state(FVM_Object *self)
{
    return self && self->resource_kind == FVM_RESOURCE_LINKED_SOUND ? self->resource_result.object : 0;
}


/* EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
void copy_transform(FVM_Object *data, FVM_ScriptSoundRequest &request)
{
    read_transform(transform_state(data), request);
}


/* EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result copy_scope(FVM_Context *context, FVM_Object *data, FVM_ScriptSoundRequest &request)
{
    return scope(context, data ? data->indexed[TARGET].object : 0, request);
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
void copy_routing(FVM_Object *data, FVM_ScriptSoundRequest &request)
{
    if (FVM_Object *clip = data->indexed[TARGET].object)
    {
        effective_routing(clip, request);
    }
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result copy_dictionary(FVM_Context *context, FVM_Object *library, FVM_ScriptSoundRequest &request)
{
    if (!library || library->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!library->sound_scope)
    {
        if (context->script_sound_sequence == FVM_SCRIPT_SOUND_MAX_TICKET)
        {
            return FVM_OUT_OF_MEMORY;
        }
        library->sound_scope = ++context->script_sound_sequence;
    }
    request.source = library->sound_scope;
    return FVM_OK;
}


/* [GC:] EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Object *fvm_clip_sound_root(FVM_Object *clip)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *root = clip;
    for (unsigned int depth = 0; root && depth < FVM_MOVIECLIP_ROOT_MAX_ANCESTORS; ++depth)
    {
        FVM_Object *owner = parent(root);
        if (!owner || owner->owner != root->owner)
        {
            return root;
        }
        root = owner;
    }
    return clip;
}


/* EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_clip_sound_profile(FVM_Context *context, FVM_Object *clip, FVM_ScriptSoundRequest *out)
{
    const FVM_SWFSoundSource *source = context->swf_sound_source;
    if (source && source->button && clip == source->root)
    {
        clip = source->button;
    }
    const FVM_Result result = scope(context, clip, *out);
    if (result != FVM_OK)
    {
        return result;
    }
    if (source && source->bytes != &context->swf_bytes)
    {
        using namespace fvm_movieclip_storage;
        FVM_Object *data = 0, *library = 0;
        if (state(clip, data) != FVM_OK || private_object(data, "library", library) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result dictionary = fvm_linked_sound::copy_dictionary(context, library, *out);
        if (dictionary != FVM_OK)
        {
            return dictionary;
        }
    }
    FVM_Object *profile = clip_profile(clip);
    if (profile)
    {
        read_transform(profile, *out);
    }
    else
    {
        out->volume = FVM_SCRIPT_SOUND_GAIN_MAX;
        out->transform[FVM_SCRIPT_SOUND_LL] = out->transform[FVM_SCRIPT_SOUND_RR] = FVM_SCRIPT_SOUND_GAIN_MAX;
        out->transform[FVM_SCRIPT_SOUND_LR] = out->transform[FVM_SCRIPT_SOUND_RL] = 0;
    }
    effective_routing(clip, *out);
    return FVM_OK;
}


/* EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result get_pan(FVM_Context *, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = sound_state(self);
    if (data)
    {
        FVM_Object *profile = transform_state(data);
        const double left = profile->indexed[MATRIX + FVM_SCRIPT_SOUND_LL].number;
        const double right = profile->indexed[MATRIX + FVM_SCRIPT_SOUND_RR].number;
        const int limit = FVM_SCRIPT_SOUND_GAIN_MAX;
        *out = number(left != limit ? limit - left : right - limit);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result set_pan(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *)
{
    FVM_Object *data = sound_state(self);
    if (!data)
    {
        return FVM_OK;
    }
    double value = 0;
    const FVM_Result result = argc ? fvm_value_to_number(context, argv, &value) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    const int limit = FVM_SCRIPT_SOUND_GAIN_MAX;
    const int pan = percentage(value, -limit);
    FVM_ScriptSoundRequest request = {};
    request.volume = static_cast<int>(transform_state(data)->indexed[VOLUME].number);
    request.transform[FVM_SCRIPT_SOUND_LL] = pan > 0 ? limit - pan : limit;
    request.transform[FVM_SCRIPT_SOUND_RR] = pan < 0 ? limit + pan : limit;
    return apply_profile(context, data, request);
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result set_volume(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *)
{
    FVM_Object *data = sound_state(self);
    if (!data)
    {
        return FVM_OK;
    }
    double value = 0;
    const FVM_Result result = argc ? fvm_value_to_number(context, argv, &value) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ScriptSoundRequest request = {};
    copy_transform(data, request);
    request.volume = percentage(value, 0);
    return apply_profile(context, data, request);
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result get_transform(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = sound_state(self);
    if (!data)
    {
        return FVM_OK;
    }
    FVM_Object *copy = 0;
    const FVM_Result result = fvm_object_create(context, &copy);
    if (result == FVM_OK)
    {
        copy->prototype = context->object_builtin_prototype;
        FVM_Object *profile = transform_state(data);
        for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
        {
            copy->properties[names[i]] = profile->indexed[MATRIX + i];
        }
        *out = object(copy);
    }
    return result;
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result set_transform(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *)
{
    FVM_Object *data = sound_state(self);
    if (!data || !argc || argv->type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_ScriptSoundRequest request = {};
    copy_transform(data, request);
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        int present = 0;
        FVM_Result result = fvm_object_has_own(context, argv->object, names[i], &present);
        if (result == FVM_OK && present)
        {
            FVM_Value property;
            result = fvm_object_get(context, argv->object, names[i], &property);
            if (result == FVM_OK)
            {
                double scalar = 0;
                result = fvm_value_to_number(context, &property, &scalar);
                request.transform[i] = percentage(scalar, 0);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return apply_profile(context, data, request);
}
}
