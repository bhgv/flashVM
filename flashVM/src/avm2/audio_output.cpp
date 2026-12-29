/* Copyright (c) 2026 bhgv
 * [GC:] EN: FP27 output selection and hotplug snapshots for the owning thread.
 * RU: Выбор аудиовыхода FP27 и снимки подключений для потока владельца.
 */
#include "audio_output.hpp"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "loader_state.hpp"
#include "library_values.hpp"
#include "service_events.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/utf8.h"
#include <cstring>
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const int GestureRequired = 2176; /* Native interaction required / Нужен ввод пользователя. */
const int InvalidSlot = 2006; /* Invalid index / Неверный индекс. */
const int NativeOnly = 2012; /* Singleton getter required / Доступ через геттер. */


/* EN: Block changes during host approval and event delivery, including unwinding.
 * RU: Блокировать изменения при согласовании и рассылке, включая раскрутку стека. */
struct OutputGuard
{
    bool &busy; /* Borrowed reentry flag / Заимствованный флаг занятости. */


    /* EN: Enter change. RU: Начать изменение. */
    explicit OutputGuard(FVM_Context *context) : busy(context->audio_output_busy)
    {
        busy = true;
    }


    /* EN: Release flag. RU: Освободить флаг. */
    ~OutputGuard()
    {
        busy = false;
    }
};


/* [GC:] EN: Dispatch only after the new state is visible. No eager singleton.
 * RU: Отправлять после публикации состояния. Не создавать диспетчер заранее. */
FVM_Result changed(FVM_Context *context, const char *reason)
{
    if (!context->audio_manager)
    {
        return FVM_OK;
    }
    FVM_Value text;
    const FVM_Result result = fvm_value_string(&text, reason);
    return result == FVM_OK ? service_event(*context->audio_manager, NativeAudioOutputChangeEvent,
        "audioOutputChange", &text) : result;
}


/* [GC:] EN: Stage a private copy and compare the ordered list before publication.
 * RU: Подготовить закрытую копию и сравнить порядок имён до публикации. */
FVM_Result configure(FVM_Context *context, unsigned int count, const char *const *names,
    int selected, FVM_AudioOutputSelect select_device, void *userdata)
{
    OutputGuard guard(context);
    bool different = count != context->audio_count || selected != context->audio_selected;
    for (unsigned int i = 0; i < count; ++i)
    {
        const char *label = names[i];
        size_t length = 0;
        while (label && length <= FVM_AUDIO_OUTPUT_NAME_BYTES && label[length])
        {
            ++length;
        }
        if (!length || length > FVM_AUDIO_OUTPUT_NAME_BYTES || fvm_utf8_validate(label, length, 0) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!different)
        {
            const FVM_Value old = load_slot(context->audio_names, i);
            different = fvm_value_string_size(&old) != length || std::memcmp(old.string, label, length) != 0;
        }
    }
    if (!different)
    {
        context->audio_select = select_device;
        context->audio_userdata = userdata;
        return FVM_OK;
    }
    FVM_Object *snapshot = 0;
    if (count)
    {
        const FVM_Result result = fvm_object_create(context, &snapshot);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_ObjectRootScope root(context, snapshot);
    for (unsigned int i = 0; i < count; ++i)
    {
        const char *label = names[i];
        FVM_Value value;
        const FVM_Result copied = fvm_native_result(context, fvm_value_string(&value, label), &value);
        if (copied != FVM_OK)
        {
            return copied;
        }
        snapshot->indexed[i] = value;
    }
    context->audio_names = snapshot;
    context->audio_count = count;
    context->audio_selected = selected;
    context->audio_select = select_device;
    context->audio_userdata = userdata;
    return changed(context, "deviceChange");
}


/* [GC:] EN: Refuse older callers even if they borrow a newer class or object.
 * RU: Запретить вызов старому коду даже через заимствованный класс или объект. */
FVM_Result hidden(FVM_Context *context)
{
    return raise_error(context, NativeReferenceError, "Audio output requires FP27", FVM_AVM2_SEALED_READ_ERROR);
}
}


/* EN/RU: See audio_output.hpp / См. audio_output.hpp. */
bool audio_output_class(GlobalNative id)
{
    return id == NativeAudioDeviceManager || id == NativeAudioOutputChangeReason;
}


/* EN/RU: See audio_output.hpp / См. audio_output.hpp. */
bool audio_output_member(GlobalNative id, bool instance, const FVM_Value &name)
{
    if (id == NativeAudioOutputChangeReason)
    {
        return !instance && (core_name(name, "DEVICE_CHANGE") || core_name(name, "USER_SELECTION"));
    }
    return id == NativeAudioDeviceManager && (instance ?
        core_name(name, "deviceNames") || core_name(name, "selectedDeviceIndex") :
        core_name(name, "isSupported") || core_name(name, "audioDeviceManager"));
}


/* EN/RU: See audio_output.hpp / См. audio_output.hpp. */
bool audio_output_admitted(FVM_Context *context)
{
    return caller_api_at_least(context, FVM_AVM2_API_FP27);
}


/* [GC:] EN/RU: See audio_output.hpp / См. audio_output.hpp. */
FVM_Result construct_audio_output(FVM_Context *context, GlobalNative id, size_t count, FVM_Value &out)
{
    if (!audio_output_admitted(context))
    {
        return hidden(context);
    }
    if (id == NativeAudioDeviceManager || count)
    {
        return raise_error(context, NativeArgumentError, "Use AudioDeviceManager.audioDeviceManager",
            count ? FVM_AVM2_ARGUMENT_COUNT_ERROR : NativeOnly);
    }
    return new_library_value(context, id, out);
}


/* [GC:] EN/RU: See audio_output.hpp / См. audio_output.hpp. */
FVM_Result read_audio_output(FVM_Context *context, const FVM_Value &, GlobalNative id,
    bool instance, const FVM_Value &name, FVM_Value &out)
{
    if (!audio_output_admitted(context))
    {
        return hidden(context);
    }
    if (id == NativeAudioOutputChangeReason)
    {
        return fvm_value_string(&out, core_name(name, "DEVICE_CHANGE") ? "deviceChange" : "userSelection");
    }
    if (!instance)
    {
        if (core_name(name, "isSupported"))
        {
            fvm_value_boolean(&out, context->audio_select != 0);
            return FVM_OK;
        }
        if (!context->audio_manager)
        {
            const FVM_Result result = new_library_value(context, id, out);
            if (result != FVM_OK)
            {
                return result;
            }
            context->audio_manager = out.object;
        }
        out = object(context->audio_manager);
        return FVM_OK;
    }
    if (core_name(name, "selectedDeviceIndex"))
    {
        out = number(context->audio_selected);
        return FVM_OK;
    }
    FVM_Object *array = 0;
    const FVM_Result result = fvm_array_create_like(context, 0, context->audio_count, &array, true);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope root(context, array);
        for (unsigned int i = 0; i < context->audio_count; ++i)
        {
            array->indexed[i] = load_slot(context->audio_names, i);
        }
        out = object(array);
    }
    return result;
}


/* [GC:] EN/RU: See audio_output.hpp / См. audio_output.hpp. */
FVM_Result write_audio_output(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
    bool instance, const FVM_Value &name, const FVM_Value &value)
{
    if (!audio_output_admitted(context))
    {
        return hidden(context);
    }
    if (!instance || id != NativeAudioDeviceManager || !core_name(name, "selectedDeviceIndex"))
    {
        return raise_error(context, NativeReferenceError, "Read-only audio output property", FVM_AVM2_READ_ONLY_ERROR);
    }
    if (!context->player9_input_gesture || !context->audio_select || context->audio_output_busy ||
        context->audio_busy || receiver.object != context->audio_manager)
    {
        return raise_error(context, NativeIllegalOperationError, "Audio selection requires native input", GestureRequired);
    }
    OutputGuard guard(context);
    FVM_Value index = value;
    const FVM_Result result = coerce(context, index, IntType);
    if (result != FVM_OK)
    {
        return result;
    }
    if (index.number < 0 || index.number >= context->audio_count)
    {
        return raise_error(context, NativeRangeError, "Audio output index out of range", InvalidSlot);
    }
    const int slot = static_cast<int>(index.number);
    if (slot == context->audio_selected)
    {
        return FVM_OK;
    }
    if (context->audio_select(context->audio_userdata, static_cast<unsigned int>(slot)) != FVM_OK)
    {
        return raise_error(context, NativeIllegalOperationError, "Audio output switch declined", GestureRequired);
    }
    context->audio_selected = slot;
    return changed(context, "userSelection");
}
}


/* [GC:] EN/RU: See flashvm/audio_output.h / См. flashvm/audio_output.h. */
extern "C" FVM_Result fvm_audio_output_configure(FVM_Context *context, unsigned int count,
    const char *const *names, int selected, FVM_AudioOutputSelect select_device, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        context->avm2_running || context->avm2_loading || context->audio_busy || context->audio_output_busy ||
        count > FVM_AUDIO_OUTPUT_MAX_DEVICES || (count ? !names || selected < 0 ||
            static_cast<unsigned int>(selected) >= count : selected != -1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        return fvm_avm2::configure(context, count, names, selected, select_device, userdata);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
