/* Copyright (c) 2026 bhgv
 * [GC:] EN: Own decoded file Sound sources and complete loads on the owner.
 * RU: Владеть декодированными источниками Sound и завершать загрузки у владельца.
 */
#include "linked_sound_external.hpp"
#include "linked_sound.hpp"
#include "linked_sound_completion.hpp"
#include "data/data_internal.hpp"
#include "../core/optional_method.hpp"
#include "../swf/external_sound_pcm.hpp"
#include "../swf/sound_constants.h"
#include <cmath>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;
using namespace fvm_linked_sound;

const char autoplay_key[] = "soundAutoplay"; /* Private per-request playback mode. */
const double milliseconds_per_second = 1000.0; /* Sound time getters return milliseconds. */


/* [GC:] EN: Retain independently owned PCM and its accounted context bytes.
 * RU: Хранить собственные PCM и относящиеся к ним учтённые байты контекста. */
struct Source
{
    FVM_ExternalSoundPCM pcm; /* Complete decoded source owned through Sound. */
    FVM_Context *owner;       /* [GC:] Borrowed until object release during context destruction. */
    size_t bytes;             /* Aggregate budget charge including this object. */
};


/* [GC:] EN: Release one native Source and its context charge.
 * RU: Освободить нативный Source и его учтённые байты контекста. */
void release_source(void *ptr)
{
    Source *source = static_cast<Source *>(ptr);
    source->owner->external_sound_bytes -= source->bytes;
    delete source;
}


/* [GC:] EN: Borrow the installed file source, recognizing only our disposer.
 * RU: Заимствовать файловый источник только с нашим обработчиком освобождения. */
Source *source_of(FVM_Object *self)
{
    return self && self->release_resource == release_source ? static_cast<Source *>(self->resource) : 0;
}


/* [GC:] EN: Report the completed load to the current script onLoad handler.
 * RU: Сообщить о результате текущему обработчику onLoad из скрипта. */
FVM_Result loaded(FVM_Context *context, FVM_Object *self, bool accepted)
{
    FVM_Value result;
    fvm_value_boolean(&result, accepted);
    return fvm_object_call_optional_args(context, self, "onLoad", 1, &result);
}


/* [GC:] EN: Stop the current external voice by Sound instance identity.
 * RU: Остановить текущий внешний голос по идентификатору экземпляра Sound. */
FVM_Result stop_source(FVM_Context *context, FVM_Object *state)
{
    FVM_ScriptSoundRequest request = {};
    request.operation = FVM_SCRIPT_SOUND_STOP;
    request.instance = static_cast<unsigned long>(state->indexed[INSTANCE].number);
    return fvm_linked_sound_deliver(context, 0, request);
}


/* [GC:] EN: Return one of the Sound receiver's byte counts, defaulting to zero.
 * RU: Вернуть запрошенный счётчик байтов Sound, по умолчанию ноль. */
FVM_Result read_bytes(FVM_Context *context, FVM_Object *self, const char *name, FVM_Value *out)
{
    if (sound_state(self))
    {
        *out = number(0);
        const FVM_Object *data = fvm_data::state(context, self);
        if (data)
        {
            Properties::const_iterator value = data->properties.find(name);
            if (value != data->properties.end() && value->second.type == FVM_VALUE_NUMBER)
            {
                *out = value->second;
            }
        }
    }
    return FVM_OK;
}
}

namespace fvm_linked_sound
{


/* [GC:] EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
FVM_Result load_external(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    FVM_Object *state = sound_state(self);
    if (!argc || !state)
    {
        return FVM_OK;
    }
    FVM_Value url;
    FVM_Result result = fvm_exec_to_string(context, argv, &url);
    FVM_Value autoplay;
    fvm_value_boolean(&autoplay, 0);
    if (result == FVM_OK && argc > 1)
    {
        result = fvm_exec_to_boolean(context, argv + 1, &autoplay);
    }
    if (result != FVM_OK)
    {
        return result;
    }

    FVM_Object *data = fvm_data::state(context, self);
    if (!data)
    {
        result = fvm_data::initialize(context, self);
        if (result != FVM_OK)
        {
            return result;
        }
        data = fvm_data::state(context, self);
    }
    if (data->properties.find(autoplay_key) == data->properties.end())
    {
        data->properties[autoplay_key] = autoplay;
    }
    FVM_Value accepted;
    result = fvm_data::request(context, self, url, &accepted);
    if (result != FVM_OK || !accepted.boolean)
    {
        return result != FVM_OK ? result : loaded(context, self, false);
    }
    if (source_of(self))
    {
        result = stop_source(context, state);
        release_source(self->resource);
        self->resource = 0;
        self->release_resource = 0;
    }
    data->properties[autoplay_key] = autoplay;
    state->indexed[SOURCE] = object(0);
    state->indexed[SOUND_ID] = number(0);
    fvm_value_undefined(&state->indexed[DURATION]);
    return result;
}


/* [GC:] EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
FVM_Result loaded_bytes(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out,
    void *)
{
    return read_bytes(context, self, "received", out);
}


/* [GC:] EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
FVM_Result total_bytes(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return read_bytes(context, self, "total", out);
}


/* [GC:] EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
void detach_external(FVM_Context *context, FVM_Object *self)
{
    FVM_Object *data = fvm_data::state(context, self);
    if (data)
    {
        data->properties["serial"] = number(0);
    }
    if (source_of(self))
    {
        release_source(self->resource);
        self->resource = 0;
        self->release_resource = 0;
    }
}


/* [GC:] EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
bool stop_external(FVM_Context *context, FVM_Object *self)
{
    if (source_of(self))
    {
        return true;
    }
    FVM_Object *data = fvm_data::state(context, self);
    if (!data)
    {
        return false;
    }
    const Properties::const_iterator serial = data->properties.find("serial");
    if (serial == data->properties.end() || serial->second.type != FVM_VALUE_NUMBER || !serial->second.number)
    {
        return false;
    }
    fvm_value_boolean(&data->properties[autoplay_key], 0);
    return true;
}


/* EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
bool external_pcm(FVM_Object *self, FVM_ScriptSoundRequest &request)
{
    const Source *source = source_of(self);
    if (source)
    {
        request.pcm = source->pcm.samples.begin();
        request.pcm_frames = source->pcm.samples.size() / source->pcm.channels;
        request.pcm_rate = source->pcm.rate;
        request.pcm_channels = source->pcm.channels;
    }
    return source != 0;
}
}


/* [GC:] EN/RU: See linked_sound.hpp. / См. linked_sound.hpp. */
FVM_Result fvm_external_sound_received(FVM_Context *context, FVM_Object *self, const void *bytes, size_t size,
    bool success)
{
    FVM_Object *state = sound_state(self);
    FVM_Object *data = fvm_data::state(context, self);
    if (!state || !data)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!success || self->resource || self->release_resource)
    {
        return loaded(context, self, false);
    }
    data->properties["total"] = number(size);
    const size_t configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = !configured || configured > FVM_SWF_DEFAULT_LIMIT ? FVM_SWF_DEFAULT_LIMIT : configured;
    if (context->external_sound_bytes > limit || sizeof(Source) > limit - context->external_sound_bytes)
    {
        return loaded(context, self, false);
    }
    Source *source = new (std::nothrow) Source;
    if (!source)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = fvm_external_sound_decode(context, bytes, size,
        limit - context->external_sound_bytes - sizeof(Source), source->pcm);
    if (result != FVM_OK)
    {
        delete source;
        return loaded(context, self, false);
    }

    source->owner = context;
    source->bytes = sizeof(Source) + source->pcm.samples.size() * sizeof(short);
    context->external_sound_bytes += source->bytes;
    self->resource = source;
    self->release_resource = release_source;
    fvm_value_boolean(&self->properties["loaded"], 1);
    state->indexed[SOURCE] = object(context->swf_root);
    const double seconds = static_cast<double>(source->pcm.samples.size() / source->pcm.channels) / source->pcm.rate;
    state->indexed[DURATION] = number(std::floor(seconds * milliseconds_per_second + 0.5));

    FVM_Result started = FVM_OK;
    const FVM_Value autoplay = data->properties[autoplay_key];
    if (autoplay.type == FVM_VALUE_BOOLEAN && autoplay.boolean)
    {
        FVM_ScriptSoundRequest request = {};
        request.operation = FVM_SCRIPT_SOUND_START;
        request.instance = static_cast<unsigned long>(state->indexed[INSTANCE].number);
        request.plays = 1;
        external_pcm(self, request);
        copy_transform(state, request);
        started = fvm_linked_sound_start(context, self, context->swf_root, request);
    }
    return started == FVM_OK ? loaded(context, self, true) : started;
}
