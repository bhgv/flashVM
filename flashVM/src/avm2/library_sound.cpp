/* Copyright (c) 2026 bhgv
 * [GC:] EN: Adapt streamed Sound sources and independent SoundChannel voices to Player 9.
 * RU: Подключить источники Sound и независимые голоса SoundChannel к API Player 9.
 */
#include "movie_security.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "library_sound_id3.hpp"
#include "library_sound_extract.hpp"
#include "library_sound_dynamic.hpp"
#include "service_events.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "url_request.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/linked_sound_completion.hpp"
#include "../standard/linked_sound_external.hpp"
#include "../standard/linked_sound_state.hpp"
#include "flashvm/function.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const int NoOpenSoundStream = 2029; /* Sound.close requires an active load. */


/* EN: Borrow the shared native Sound backing object.
 * RU: Заимствовать общий нативный объект Sound. */
FVM_Object *backing(const FVM_Value &value)
{
    return load_object(value.object, LibraryFirst);
}


/* [GC:] EN: Install the host's legacy Sound storage without exposing its methods to AS3.
 * RU: Установить общее хранилище Sound без публикации методов AVM1 для AS3. */
FVM_Result initialize_sound(FVM_Context *context, FVM_Object &outer)
{
    FVM_Object *klass = 0;
    FVM_Object *value = 0;
    FVM_Result result = private_object(context->global, "Sound", klass);
    if (result == FVM_OK)
    {
        result = fvm_function_construct(context, klass, 0, 0, &value);
    }
    if (result == FVM_OK)
    {
        outer.indexed[LibraryFirst] = object(value);
    }
    return result;
}


/* [GC:] EN: Notify a still-owned Sound or SoundChannel through the regular listener table.
 * RU: Уведомить удерживаемый Sound или SoundChannel через штатную таблицу подписок. */
template <bool channel>
FVM_Result sound_event(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args, FVM_Value *out, void *owner)
{
    fvm_value_undefined(out);
    FVM_ExecutionWorkScope work(context);
    const LoaderEvent event = channel ? SoundComplete :
        count && args[0].type == FVM_VALUE_BOOLEAN && args[0].boolean ? LoadComplete : LoadError;
    FVM_Object *target = static_cast<FVM_Object *>(owner);
    if (!channel && load_slot(target, LibraryThird).boolean)
    {
        target->indexed[LibraryFourth] = number(event);
        return FVM_OK;
    }
    if (!channel && event == LoadComplete)
    {
        FVM_Object *metadata = load_object(target, LibraryFifth);
        if (metadata)
        {
            FVM_ObjectRootScope retained(context, metadata);
            const FVM_Result result = service_event(*target, NativeEvent, "id3");
            if (result != FVM_OK || load_object(target, LibraryFifth) != metadata)
            {
                return result;
            }
        }
    }
    return loader_dispatch(target, event, 0, event == LoadError ? "Cannot load sound" : 0, work);
}


/* [GC:] EN: Read a coerced transform volume and pan from the managed SoundTransform.
 * RU: Прочитать громкость и панораму из управляемого SoundTransform. */
FVM_Result mix_transform(FVM_Context *context, FVM_Object &channel, const FVM_Value &value)
{
    if (record_value_id(context, value) != NativeSoundTransform)
    {
        return raise_error(context, NativeTypeError, "Expected SoundTransform", FVM_AVM2_COERCION_ERROR);
    }
    FVM_Value key, volume, pan, ignored;
    fvm_value_string(&key, "volume");
    FVM_Result result = read_record(context, value, key, volume);
    if (result == FVM_OK)
    {
        fvm_value_string(&key, "pan");
        result = read_record(context, value, key, pan);
    }
    FVM_Object *voice = load_object(&channel, LibraryFirst);
    if (result == FVM_OK)
    {
        volume.number *= 100;
        result = fvm_linked_sound::set_volume(context, voice, 1, &volume, &ignored, 0);
    }
    if (result == FVM_OK)
    {
        pan.number *= 100;
        result = fvm_linked_sound::set_pan(context, voice, 1, &pan, &ignored, 0);
    }
    if (result == FVM_OK)
    {
        result = clone_record(*value.object, 0, channel.indexed[LibrarySecond]);
    }
    return result;
}
}


/* [GC:] EN: Read current media properties from the underlying owner service.
 * RU: Прочитать свойства медиа из используемой службы владельца. */
FVM_Result read_sound_service(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
                              const FVM_Value &name, FVM_Value &out)
{
    FVM_Object *voice = backing(receiver);
    if (id == NativeSound)
    {
        if (core_name(name, "id3"))
        {
            return read_sound_id3(*voice, load_slot(receiver.object, LibraryFifth), out);
        }
        if (core_name(name, "isBuffering"))
        {
            fvm_value_boolean(&out, fvm_linked_sound::external_loading(context, voice));
            return FVM_OK;
        }
        if (core_name(name, "url"))
        {
            out = load_slot(receiver.object, LibrarySecond);
            return FVM_OK;
        }
        if (core_name(name, "length"))
        {
            const FVM_Result result = fvm_object_get(context, voice, "duration", &out);
            if (result == FVM_OK && out.type == FVM_VALUE_UNDEFINED)
            {
                out = number(0);
            }
            return result;
        }
        if (core_name(name, "bytesLoaded") || core_name(name, "bytesTotal"))
        {
            return fvm_object_call(context, voice, core_name(name, "bytesLoaded") ?
                "getBytesLoaded" : "getBytesTotal", 0, 0, &out);
        }
    }
    else if (id == NativeSoundChannel)
    {
        if (core_name(name, "soundTransform"))
        {
            return clone_record(*load_object(receiver.object, LibrarySecond), 0, out);
        }
        const bool left = core_name(name, "leftPeak"), right = core_name(name, "rightPeak");
        if (left || right || core_name(name, "position"))
        {
            FVM_ScriptSoundRequest request = {};
            request.operation = left || right ? FVM_SCRIPT_SOUND_LEVELS : FVM_SCRIPT_SOUND_POSITION;
            request.instance = static_cast<unsigned long>(
                load_slot(fvm_linked_sound::sound_state(voice), fvm_linked_sound::INSTANCE).number);
            if (!request.instance)
            {
                out = number(0);
                return FVM_OK;
            }
            const FVM_Result result = fvm_linked_sound_deliver(context, 0, request);
            if (result == FVM_OK || ((left || right) && result == FVM_UNSUPPORTED))
            {
                out = number(left ? request.left_peak : right ? request.right_peak : request.seconds * 1000);
                return FVM_OK;
            }
            return result;
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN: Write the selected channel transform through the mixer.
 * RU: Записать преобразование выбранного канала через микшер. */
FVM_Result write_sound_service(FVM_Context *context, const FVM_Value &receiver, GlobalNative id, const FVM_Value &name,
                               const FVM_Value &value)
{
    return id == NativeSoundChannel && core_name(name, "soundTransform") ?
        mix_transform(context, *receiver.object, value) : FVM_NOT_FOUND;
}


/* EN: Match supported methods of Sound and SoundChannel.
 * RU: Распознать поддерживаемые методы Sound и SoundChannel. */
size_t sound_service_arity(FVM_Context *context, GlobalNative id, const FVM_Value &name)
{
    if (id == NativeSound && sound_extract_member(name))
    {
        return sound_extract_supported(context) ? 2 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeSound && (core_name(name, "load") || core_name(name, "play") || core_name(name, "close")))
    {
        return core_name(name, "load") ? 1 : 0;
    }
    return id == NativeSoundChannel && core_name(name, "stop") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Create an empty Sound and optionally queue the URL through the host data service.
 * RU: Создать пустой Sound и при наличии URL поставить запрос службе данных хоста. */
FVM_Result ServiceOperation::construct_sound(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > 2)
    {
        return raise_error(context, NativeArgumentError, "Invalid Sound constructor arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Result result = new_library_value(context, id, out);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Value receiver = out;
    FVM_ObjectRootScope root(context, receiver.object);
    result = initialize_sound(context, *receiver.object);
    if (result == FVM_OK)
    {
        bind_sound_id3(*backing(receiver), *receiver.object);
        result = fvm_object_define_method_rooted(context, backing(receiver), "onLoad", sound_event<false>,
                                                 receiver.object, receiver.object);
    }
    receiver.object->indexed[LibrarySecond] = object(0);
    if (result == FVM_OK && count && args[0].type != FVM_VALUE_NULL)
    {
        FVM_Value name, ignored;
        fvm_value_string(&name, "load");
        result = call_sound(receiver, id, name, count, args, ignored);
    }
    return result;
}


/* [GC:] EN: Queue a source load, start an independent PCM voice, or stop its playback ticket.
 * RU: Поставить загрузку в очередь, запустить отдельный голос PCM или остановить его по идентификатору. */
FVM_Result ServiceOperation::call_sound(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name,
                                       size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    FVM_Object *native = backing(receiver);
    fvm_value_undefined(&out);
    if (id == NativeSound && sound_extract_member(name))
    {
        return call_sound_extract(receiver, count, args, out);
    }
    if (id == NativeSound && core_name(name, "close") && !count)
    {
        if (!fvm_linked_sound::external_loading(context, native))
        {
            return raise_error(context, NativeIOError, "Sound has no open stream", NoOpenSoundStream);
        }
        fvm_linked_sound::detach_external(context, native);
        return FVM_OK;
    }
    if (id == NativeSoundChannel && core_name(name, "stop") && !count)
    {
        cancel_dynamic_sound(*receiver.object);
        FVM_ScriptSoundRequest request = {};
        request.operation = FVM_SCRIPT_SOUND_STOP;
        request.instance = static_cast<unsigned long>(load_slot(fvm_linked_sound::sound_state(native), fvm_linked_sound::INSTANCE).number);
        return fvm_linked_sound_deliver(context, 0, request);
    }
    if (id == NativeSound && core_name(name, "load") && count >= 1 && count <= 2)
    {
        if (!loader_instance(context, URLRequestType, args[0]))
        {
            return raise_error(context, NativeTypeError, "Expected URLRequest", FVM_AVM2_COERCION_ERROR);
        }
        FVM_Value url;
        FVM_Result result = url_request_vfs_path(*args[0].object, url);
        if (result == FVM_OK)
        {
            result = check_movie_url(context, url);
        }
        if (result == FVM_OK)
        {
            result = reset_sound_id3(*native, frame_.script_.root);
        }
        if (result == FVM_OK)
        {
            receiver.object->indexed[LibrarySecond] = url;
            receiver.object->indexed[LibraryFifth] = object(0);
            receiver.object->indexed[LibrarySixth] = number(0);
            fvm_value_boolean(&receiver.object->indexed[LibraryThird], 1);
            receiver.object->indexed[LibraryFourth] = number(LoadUnknown);
            result = fvm_linked_sound::load_external(context, native, 1, &url, &out, 0);
            fvm_value_boolean(&receiver.object->indexed[LibraryThird], 0);
            const LoaderEvent event = static_cast<LoaderEvent>(load_slot(receiver.object, LibraryFourth).number);
            if (result == FVM_OK && event != LoadUnknown)
            {
                result = loader_dispatch(receiver.object, event, 0, event == LoadError ? "Cannot load sound" : 0,
                                         frame_.script_.work, frame_.available_, frame_.depth_ + 1);
            }
        }
        return result;
    }
    if (id != NativeSound || !core_name(name, "play") || count > 3)
    {
        return FVM_NOT_FOUND;
    }
    FVM_ScriptSoundRequest request = {};
    out = object(0);
    bool dynamic = false;
    FVM_Result result = FVM_OK;
    if (!context->script_sound_callback)
    {
        return FVM_OK;
    }
    if (!fvm_linked_sound::external_pcm(native, request))
    {
        result = dynamic_sound_available(context, *receiver.object, dynamic);
        if (result != FVM_OK || !dynamic)
        {
            return result;
        }
    }
    FVM_Value start = count ? args[0] : number(0);
    FVM_Value repeat = count > 1 ? args[1] : number(0);
    result = frame_.coerce_operand(start, NumberType, FVM_AVM2_NO_CLASS);
    if (result == FVM_OK)
    {
        result = frame_.coerce_operand(repeat, IntType, FVM_AVM2_NO_CLASS);
    }
    if (result == FVM_OK)
    {
        result = new_library_value(context, NativeSoundChannel, out);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object &channel = *out.object;
    FVM_ObjectRootScope root(context, &channel);
    result = initialize_sound(context, channel);
    FVM_Value transform;
    if (result == FVM_OK)
    {
        result = construct_record(context, NativeSoundTransform, 0, 0, transform);
    }
    if (result == FVM_OK)
    {
        channel.indexed[LibrarySecond] = transform;
        if (count > 2 && args[2].type != FVM_VALUE_NULL)
        {
            result = mix_transform(context, channel, args[2]);
        }
    }
    FVM_Object *voice = load_object(&channel, LibraryFirst);
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(context, voice, "onSoundComplete", sound_event<true>, &channel, &channel);
    }
    if (result == FVM_OK && dynamic)
    {
        return queue_dynamic_sound(context, *receiver.object, channel, out);
    }
    if (result == FVM_OK && !fvm_linked_sound::external_pcm(native, request))
    {
        out = object(0);
        return FVM_OK;
    }
    if (result == FVM_OK)
    {
        FVM_Object *state = fvm_linked_sound::sound_state(voice);
        request.instance = static_cast<unsigned long>(load_slot(state, fvm_linked_sound::INSTANCE).number);
        request.operation = FVM_SCRIPT_SOUND_START;
        request.plays = repeat.number < 0 ? 1U : repeat.number >= FVM_SCRIPT_SOUND_MAX_PLAYS ?
            FVM_SCRIPT_SOUND_MAX_PLAYS : static_cast<unsigned int>(repeat.number) + 1U;
        request.seconds = start.number > 0 ? start.number / 1000 : 0;
        fvm_linked_sound::copy_transform(state, request);
        result = fvm_linked_sound_start(context, voice, 0, request);
    }
    return result;
}
}
