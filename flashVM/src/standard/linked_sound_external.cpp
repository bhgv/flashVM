/* Copyright (c) 2026 bhgv
 * [GC:] EN: Own decoded file Sound sources and complete loads on the owner.
 * RU: Владеть декодированными источниками Sound и завершать загрузки у владельца.
 */
#include "linked_sound_external.hpp"
#include "linked_sound.hpp"
#include "linked_sound_completion.hpp"
#include "data/data_internal.hpp"
#include "flashvm/avm1_data.h"
#include "../core/optional_method.hpp"
#include "../avm2/library_sound_id3.hpp"
#include "../swf/external_sound_pcm.hpp"
#include "../swf/sound_constants.h"
#include <cmath>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;
using namespace fvm_linked_sound;

const char autoplay_key[] = "soundAutoplay"; /* Private per-request playback mode. */
const char progressive_key[] = "soundProgressive"; /* GET accepted with streaming enabled. */
const char failed_key[] = "soundDecodeFailed";  /* A progressive request stopped decoding before EOF. */
const double milliseconds_per_second = 1000.0; /* Sound time getters return milliseconds. */


/* [GC:] EN: Retain independently owned PCM and its accounted context bytes.
 * RU: Хранить собственные PCM и относящиеся к ним учтённые байты контекста. */
struct Source
{
    FVM_ExternalSoundPCM pcm;        /* PCM owned by the Sound, retained for later manual starts. */
    FVM_ExternalSoundStream *stream; /* Owned reservoir and encoded input while loading. */
    FVM_Context *owner;              /* [GC:] Borrowed until release during context destruction. */
    size_t bytes;                    /* Aggregate budget charge including this object. */
    size_t submitted;                /* Interleaved sample values already transferred to the mixer. */
    size_t received;                 /* Raw incremental bytes received for this GET. */
    bool complete;                   /* The entire validated source can be started manually. */
    bool playing;                    /* The native mixer has an open progressive voice. */


    /* [GC:] EN: Initialize an empty source for owner and its reserved object bytes.
     * RU: Подготовить пустой источник с владельцем и учётом памяти самого объекта. */
    explicit Source(FVM_Context *context)
        : stream(0), owner(context), bytes(sizeof(Source)), submitted(0), received(0),
          complete(false), playing(false)
    {
        pcm.rate = pcm.channels = 0;
    }


    /* EN: Delete any incremental framing state. / RU: Удалить состояние потокового разбора. */
    ~Source()
    {
        delete stream;
    }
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


/* [GC:] EN: Release any external source owned by the Sound. The caller cancels an open voice first.
 * RU: Освободить внешний источник Sound. Открытый голос сначала отменяет вызывающая сторона. */
void discard(FVM_Object *self)
{
    if (source_of(self))
    {
        release_source(self->resource);
        self->resource = 0;
        self->release_resource = 0;
    }
}


/* EN: Return the aggregate budget for retained external sound on context.
 * RU: Вернуть общий лимит сохранённого внешнего звука в context. */
size_t source_limit(FVM_Context *context)
{
    const size_t configured = context->runtime->config.memory_limit_bytes;
    return !configured || configured > FVM_SWF_DEFAULT_LIMIT ? FVM_SWF_DEFAULT_LIMIT : configured;
}


/* [GC:] EN: Install an empty independent source if target can own it and the
 * context budget admits its fixed storage.
 * RU: Установить пустой независимый источник, если target может им владеть
 * и бюджет контекста допускает его постоянный объём. */
Source *new_source(FVM_Context *context, FVM_Object *target)
{
    const size_t limit = source_limit(context);
    if (target->resource || target->release_resource ||
        context->external_sound_bytes > limit || sizeof(Source) > limit - context->external_sound_bytes)
    {
        return 0;
    }
    Source *source = new (std::nothrow) Source(context);
    if (source)
    {
        context->external_sound_bytes += source->bytes;
        target->resource = source;
        target->release_resource = release_source;
    }
    return source;
}


/* EN: Return data and decoder budget for source, excluding this fixed record.
 * RU: Вернуть лимит данных и декодера для source без памяти самого объекта. */
size_t source_available(const Source &source)
{
    return source_limit(source.owner) - (source.owner->external_sound_bytes - source.bytes) - sizeof(Source);
}


/* EN: Update the aggregate budget to reflect one source's actual dynamic reserves.
 * RU: Обновить общий учёт по фактической ёмкости буферов одного источника. */
void charge(Source &source, size_t dynamic)
{
    source.owner->external_sound_bytes -= source.bytes;
    source.bytes = sizeof(Source) + dynamic;
    source.owner->external_sound_bytes += source.bytes;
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


/* EN: Inspect a private data flag without creating a property.
 * RU: Прочитать частный признак данных без создания свойства. */
bool enabled(const FVM_Object &data, const char *name)
{
    const Properties::const_iterator value = data.properties.find(name);
    return value != data.properties.end() && value->second.type == FVM_VALUE_BOOLEAN && value->second.boolean;
}


#include "linked_sound_progress.inc"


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
    if (!argc || !state || context->movieclip_sound_busy)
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
    if (data->properties.find(progressive_key) == data->properties.end())
    {
        fvm_value_boolean(&data->properties[progressive_key], 0);
    }
    if (data->properties.find(failed_key) == data->properties.end())
    {
        fvm_value_boolean(&data->properties[failed_key], 0);
    }
    FVM_Value accepted;
    result = fvm_data::request(context, self, url, &accepted, 0,
        autoplay.boolean ? FVM_AVM1_DATA_STREAM_BODY : 0U);
    if (result != FVM_OK || !accepted.boolean)
    {
        return result != FVM_OK ? result : loaded(context, self, false);
    }
    if (source_of(self))
    {
        result = stop_source(context, state);
        discard(self);
    }
    data->properties[autoplay_key] = autoplay;
    data->properties[progressive_key] = autoplay;
    fvm_value_boolean(&data->properties[failed_key], 0);
    state->indexed[SOURCE] = object(0);
    state->indexed[SOURCE_FRAMES] = object(0);
    state->indexed[SOURCE_LIBRARY] = object(0);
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


/* EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
bool external_loading(FVM_Context *context, FVM_Object *self)
{
    FVM_Object *data = fvm_data::state(context, self);
    FVM_Value serial;
    return data && field(data, "serial", serial) == FVM_OK && serial.type == FVM_VALUE_NUMBER && serial.number != 0;
}


/* [GC:] EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
void detach_external(FVM_Context *context, FVM_Object *self)
{
    FVM_Object *data = fvm_data::state(context, self);
    if (data)
    {
        data->properties["serial"] = number(0);
    }
    const Source *source = source_of(self);
    if (source && source->playing)
    {
        stop_source(context, sound_state(self));
    }
    discard(self);
}


/* [GC:] EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
bool stop_external(FVM_Context *context, FVM_Object *self)
{
    Source *source = source_of(self);
    if (source)
    {
        source->playing = false;
    }
    FVM_Object *data = fvm_data::state(context, self);
    if (!data)
    {
        return source != 0;
    }
    const Properties::const_iterator serial = data->properties.find("serial");
    if (serial == data->properties.end() || serial->second.type != FVM_VALUE_NUMBER || !serial->second.number)
    {
        return source != 0;
    }
    fvm_value_boolean(&data->properties[autoplay_key], 0);
    return true;
}


/* EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
bool external_pcm(FVM_Object *self, FVM_ScriptSoundRequest &request)
{
    const Source *source = source_of(self);
    if (source && source->complete)
    {
        request.pcm = source->pcm.samples.begin();
        request.pcm_frames = source->pcm.samples.size() / source->pcm.channels;
        request.pcm_rate = source->pcm.rate;
        request.pcm_channels = source->pcm.channels;
    }
    return source && source->complete;
}


/* EN/RU: See linked_sound_external.hpp. / См. linked_sound_external.hpp. */
bool external_playing(FVM_Object *self)
{
    const Source *source = source_of(self);
    return source && source->playing;
}
}


/* [GC:] EN/RU: See linked_sound.hpp. / См. linked_sound.hpp. */
FVM_Result fvm_external_sound_chunk(FVM_Context *context, FVM_Object *self, const void *bytes, size_t size)
{
    FVM_Object *state = sound_state(self);
    FVM_Object *data = fvm_data::state(context, self);
    if (!state || !data || !enabled(*data, progressive_key))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Source *source = 0;
    if (!enabled(*data, failed_key))
    {
        source = source_of(self);
        if (!source)
        {
            source = new_source(context, self);
        }
    }
    if (!source)
    {
        FVM_Value &received = data->properties["received"];
        received = number(received.number + size);
        fvm_value_boolean(&data->properties[failed_key], 1);
        return FVM_OK;
    }
    if (size > (size_t)-1 - source->received)
    {
        return FVM_INVALID_ARGUMENT;
    }
    source->received += size;
    data->properties["received"] = number(source->received);
    const FVM_Result result = decode_chunk(*source, bytes, size, false);
    if (result == FVM_OK)
    {
        const FVM_Result sent = submit(*source, self, state, data, false);
        return sent == FVM_OK ? FVM_OK : cancel_output(*source, state, data);
    }
    fvm_value_boolean(&data->properties[failed_key], 1);
    const FVM_Result stopped = source->playing ? stop_source(context, state) : FVM_OK;
    discard(self);
    return stopped;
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
    Source *source = source_of(self);
    if (success)
    {
        data->properties["total"] = number(size);
    }
    if (!success || enabled(*data, failed_key))
    {
        const FVM_Result stopped = source && source->playing ? stop_source(context, state) : FVM_OK;
        discard(self);
        if (stopped != FVM_OK)
        {
            return stopped;
        }
        return loaded(context, self, false);
    }
    const bool incremental = source != 0;
    if (!source)
    {
        source = new_source(context, self);
    }
    if (!source)
    {
        return loaded(context, self, false);
    }
    const FVM_Result result = incremental ? decode_chunk(*source, bytes, size, true) :
        fvm_external_sound_decode(context, bytes, size, source_available(*source), source->pcm);
    if (result != FVM_OK)
    {
        const FVM_Result stopped = source->playing ? stop_source(context, state) : FVM_OK;
        discard(self);
        return stopped == FVM_OK ? loaded(context, self, false) : stopped;
    }

    if (!incremental)
    {
        charge(*source, source->pcm.samples.size() * sizeof(short));
    }
    source->complete = true;
    fvm_value_boolean(&self->properties["loaded"], 1);
    state->indexed[SOURCE] = object(context->swf_root);
    const double seconds = static_cast<double>(source->pcm.samples.size() / source->pcm.channels) / source->pcm.rate;
    state->indexed[DURATION] = number(std::floor(seconds * milliseconds_per_second + 0.5));

    const FVM_Result started = submit(*source, self, state, data, true);
    if (started != FVM_OK)
    {
        cancel_output(*source, state, data);
        return started;
    }
    const FVM_Result tags = fvm_avm2::prepare_sound_id3(*self, bytes, size);
    return tags == FVM_OK ? loaded(context, self, true) : tags;
}
