/* Copyright (c) 2026 bhgv
 * [GC:] EN: Request bounded AS3 sample blocks at owner-thread safe points and
 * submit copied S16 data through existing progressive native voices.
 * RU: Запрашивать ограниченные блоки AS3 в безопасных точках потока VM,
 * передавать копию S16 через существующие потоковые нативные голоса.
 */
#include "library_sound_dynamic.hpp"
#include "library_sound_extract.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "service_events.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/linked_sound_completion.hpp"
#include "../standard/linked_sound_state.hpp"
#include "flashvm/sound_sample_data.h"
#include <new>
#include <algorithm>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const unsigned int ObjectEncoding = 3; /* EN/RU: AMF3 for fresh event data / AMF3 для данных события. */
const double MaxPosition = 9007199254740991.0; /* EN/RU: Last exact integer in Number / Последнее точное целое Number. */


/* EN: Read the stable native instance for channel's backing voice.
 * RU: Прочитать постоянный идентификатор нативного голоса channel. */
unsigned long instance(FVM_Object &channel)
{
    return static_cast<unsigned long>(load_slot(fvm_linked_sound::sound_state(
        load_object(&channel, LibraryFirst)), fvm_linked_sound::INSTANCE).number);
}


/* [GC:] EN: Cancel a live native voice after a failed producer; preserve the
 * original error and never dispatch a natural completion for this cancellation.
 * RU: Остановить нативный голос после сбоя производителя, сохранить исходную
 * ошибку и не доставлять естественное завершение при отмене. */
FVM_Result fail(FVM_Context *context, FVM_Object &channel, bool first, FVM_Result error)
{
    cancel_dynamic_sound(channel);
    if (!first)
    {
        FVM_ScriptSoundRequest request = {};
        request.operation = FVM_SCRIPT_SOUND_STOP;
        request.instance = instance(channel);
        fvm_linked_sound_deliver(context, 0, request);
    }
    return error;
}


/* [GC:] EN: Dispatch one requested block if the source queue has reached its
 * low watermark. First is true before native START. state tells the owner
 * completion list whether to refill, drain, cancel or complete an empty start.
 * RU: Доставить один запрос блока при достижении нижней границы очереди.
 * First истинен до START. State сообщает списку завершений о продолжении,
 * ожидании доигрывания, отмене или пустом естественном завершении. */
FVM_Result produce(FVM_Context *context, FVM_Object *channel, bool first, FVM_LinkedSoundProduction &state)
{
    state = FVM_SOUND_PRODUCER_CANCEL;
    FVM_Object *sound = load_object(channel, LibraryThird);
    if (!sound || !context->script_sound_progressive)
    {
        return FVM_OK;
    }
    if (load_slot(sound, LibrarySecond).type != FVM_VALUE_NULL)
    {
        return fail(context, *channel, first, FVM_OK);
    }
    const double position = load_slot(channel, LibraryFourth).number;
    FVM_ScriptSoundRequest request = {};
    request.instance = instance(*channel);
    if (!first)
    {
        request.operation = FVM_SCRIPT_SOUND_POSITION;
        const FVM_Result observed = fvm_linked_sound_deliver(context, 0, request);
        if (observed != FVM_OK)
        {
            return fail(context, *channel, false, observed);
        }
        if (!(request.seconds >= 0))
        {
            return fail(context, *channel, false, FVM_INVALID_ARGUMENT);
        }
        if (position - request.seconds * FVM_SOUND_EXTRACT_RATE > FVM_SOUND_SAMPLE_DATA_MIN_FRAMES)
        {
            state = FVM_SOUND_PRODUCER_KEEP;
            return FVM_OK;
        }
    }
    FVM_ExecutionWorkScope work(context);
    FVM_ObjectRootScope retained(context, sound);
    FVM_Value data;
    FVM_Result result = new_byte_array(context, ObjectEncoding, data);
    if (result != FVM_OK)
    {
        return fail(context, *channel, first, result);
    }
    FVM_ObjectRootScope data_root(context, data.object);
    const FVM_Value offset = number(position);
    FVM_Value final_data = data;
    const FVM_ScriptSoundCallback provider = context->script_sound_callback;
    void *userdata = context->script_sound_userdata;
    result = service_event(*sound, NativeSampleDataEvent, "sampleData", &offset, &data, &final_data);
    if (result != FVM_OK)
    {
        return fail(context, *channel, first, result);
    }
    if (load_object(channel, LibraryThird) != sound ||
        !context->script_sound_progressive || context->script_sound_callback != provider ||
        context->script_sound_userdata != userdata ||
        !fvm_linked_sound_producer_active(context, request.instance))
    {
        cancel_dynamic_sound(*channel);
        return FVM_OK;
    }
    if (load_slot(sound, LibrarySecond).type != FVM_VALUE_NULL)
    {
        return fail(context, *channel, first, FVM_OK);
    }
    FVM_ObjectRootScope final_root(context, final_data.type == FVM_VALUE_OBJECT ? final_data.object : 0);
    const ByteArray *bytes = byte_array(context, final_data);
    const bool little = bytes && bytes->little;
    Bytes snapshot;
    if (bytes)
    {
        ByteArrayReadAccess access(*bytes);
        const size_t size = std::min(bytes->read_end, access.data().size());
        const size_t cap = FVM_SOUND_SAMPLE_DATA_MAX_FRAMES * FVM_SOUND_EXTRACT_FRAME_BYTES;
        result = size > cap ? FVM_INVALID_ARGUMENT :
            snapshot_byte_range(access, work, 0, size, std::min(cap, byte_array_limit(context)), snapshot);
    }
    if (result != FVM_OK)
    {
        return fail(context, *channel, first, result);
    }
    size_t frames = 0;
    int stream_open = 0;
    result = fvm_sound_sample_data_pcm(snapshot.begin(), snapshot.size(), little, 0, 0, &frames, &stream_open);
    if (result != FVM_OK || position > MaxPosition - frames)
    {
        return fail(context, *channel, first, result == FVM_OK ? FVM_OUT_OF_MEMORY : result);
    }
    if (first && !frames)
    {
        cancel_dynamic_sound(*channel);
        state = FVM_SOUND_PRODUCER_EMPTY;
        return FVM_OK;
    }
    /* EN: Bound both block allocation and conversion; no borrowed VM bytes
     * cross the synchronous host call. The native voice owns its PCM copy.
     * RU: Ограничить выделение и преобразование блока; байты VM не передаются
     * хосту за время вызова. Нативный голос получает копию PCM. */
    result = charge_byte_array(work, frames * FVM_SOUND_EXTRACT_FRAME_BYTES);
    if (result != FVM_OK)
    {
        return fail(context, *channel, first, result);
    }
    fvm_detail::vector<short> pcm;
    try
    {
        pcm.resize(frames * FVM_SOUND_EXTRACT_CHANNELS);
    }
    catch (const std::bad_alloc &)
    {
        return fail(context, *channel, first, FVM_OUT_OF_MEMORY);
    }
    result = fvm_sound_sample_data_pcm(snapshot.begin(), snapshot.size(), little,
        pcm.empty() ? 0 : pcm.begin(), pcm.size(), &frames, &stream_open);
    if (result != FVM_OK)
    {
        return fail(context, *channel, first, result);
    }
    request = FVM_ScriptSoundRequest();
    request.operation = first ? FVM_SCRIPT_SOUND_START : FVM_SCRIPT_SOUND_APPEND;
    request.instance = instance(*channel);
    request.plays = 1;
    request.pcm = pcm.empty() ? 0 : pcm.begin();
    request.pcm_frames = frames;
    request.pcm_rate = FVM_SOUND_EXTRACT_RATE;
    request.pcm_channels = FVM_SOUND_EXTRACT_CHANNELS;
    request.stream_open = stream_open;
    request.compact_pcm = 1;
    if (first)
    {
        FVM_Object *voice = load_object(channel, LibraryFirst);
        fvm_linked_sound::copy_transform(fvm_linked_sound::sound_state(voice), request);
        result = fvm_linked_sound_start(context, voice, 0, request);
        if (result == FVM_OK && request.outcome != FVM_SCRIPT_SOUND_PENDING)
        {
            cancel_dynamic_sound(*channel);
            return FVM_OK;
        }
    }
    else
    {
        result = fvm_linked_sound_deliver(context, 0, request);
    }
    if (result != FVM_OK)
    {
        return fail(context, *channel, first, result);
    }
    channel->indexed[LibraryFourth] = number(position + frames);
    if (stream_open)
    {
        state = FVM_SOUND_PRODUCER_KEEP;
    }
    else
    {
        cancel_dynamic_sound(*channel);
        state = FVM_SOUND_PRODUCER_DRAIN;
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See library_sound_dynamic.hpp. / См. library_sound_dynamic.hpp. */
FVM_Result dynamic_sound_available(FVM_Context *context, FVM_Object &sound, bool &available)
{
    available = false;
    if (!sound_extract_supported(context) || !context->script_sound_progressive ||
        load_slot(&sound, LibrarySecond).type != FVM_VALUE_NULL)
    {
        return FVM_OK;
    }
    FVM_Object *listeners = 0;
    const FVM_Result result = event_table(sound, false, listeners);
    FVM_Value name;
    fvm_value_string(&name, "sampleData");
    available = result == FVM_OK && has_listener(listeners, name);
    return result;
}


/* [GC:] EN/RU: See library_sound_dynamic.hpp. / См. library_sound_dynamic.hpp. */
FVM_Result queue_dynamic_sound(FVM_Context *context, FVM_Object &sound, FVM_Object &channel, FVM_Value &out)
{
    bool available = false;
    FVM_Result result = dynamic_sound_available(context, sound, available);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!available)
    {
        out = object(0);
        return FVM_OK;
    }
    channel.indexed[LibraryThird] = object(&sound);
    channel.indexed[LibraryFourth] = number(0);
    result = fvm_linked_sound_queue_producer(context, load_object(&channel, LibraryFirst),
        instance(channel), &channel, produce);
    if (result != FVM_OK)
    {
        cancel_dynamic_sound(channel);
    }
    return result;
}


/* [GC:] EN/RU: See library_sound_dynamic.hpp. / См. library_sound_dynamic.hpp. */
void cancel_dynamic_sound(FVM_Object &channel)
{
    channel.indexed[LibraryThird] = object(0);
}
}
