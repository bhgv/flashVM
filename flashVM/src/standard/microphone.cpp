/* Copyright (c) 2026 bhgv
 * EN: Expose one host-authorized Microphone and forward timed PCM on the VM owner.
 * RU: Предоставить один разрешённый хостом Microphone и передавать PCM у владельца VM.
 */
#include "microphone.hpp"
#include "capture_origin.hpp"
#include "microphone_echo.h"
#include "microphone_spectral.hpp"
#include "linked_sound_completion.hpp"
#include <cfloat>
#include <climits>
#include "base_state.hpp"
#include "connection/rtmp_session.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/optional_method.hpp"
#include "../avm2/library_services.hpp"
#include "../avm2/service_events.hpp"
#include "../multimedia/common/session.hpp"
#include "flashvm/avm1_microphone.h"
#include "flashvm/execution.h"
#include "flashvm/gc.h"
#include "flashvm/utf8.h"
#include <cmath>
#include <cstring>
#include <limits>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;

const char prototype_key[] = "$microphonePrototype"; /* Traced by the native MovieClip prototype. */
const unsigned long callback_base = 5448UL; /* Stable first Microphone callback ID. */
const double unit_gain = 50;        /* Flash gain value preserving the captured signal amplitude. */
const double max_level = 100;       /* Full-scale level and highest accepted gain. */
const double default_silence = 10;  /* Initial onActivity threshold. */
const double default_timeout = 2000; /* Default quiet time in milliseconds. */
const double max_timeout = 2147483647.0; /* Largest signed AVM1 millisecond timeout. */
const int s16_min = -32768;          /* Most negative signed 16-bit PCM sample. */
const int s16_max = 32767;           /* Most positive signed 16-bit PCM sample. */
const double milliseconds = 1000;   /* Milliseconds per second. */


/* EN: Own per-device controls and activity on the VM owner.
 * RU: Владеть параметрами устройства и состоянием активности в потоке VM. */
struct State
{
    fvm_detail::string url; /* Empty for legacy grants / Пустой для прежних разрешений. */
    unsigned int hz; /* Requested PCM sample rate, in Hz. */
    double gain;    /* Script gain between 0 and 100. */
    double level;   /* Most recent adjusted input peak, or -1 before capture. */
    double silence; /* Activity threshold on the 0–100 scale. */
    double timeout; /* Quiet time required to end activity, in milliseconds. */
    double last_loud; /* Monotonic end time of the latest active block, in milliseconds. */
    double profile[1 + FVM_SCRIPT_SOUND_MATRIX_SIZE]; /* Volume, LL, LR, RL, RR for local monitoring. */
    unsigned long voice; /* Active local mixer identity, zero when inactive. */
    double echo_gain; /* Current smoothed capture gain from the suppressor. */
    FVM_MicrophoneSpectral *spectral; /* Optional owner FFT filter / Фильтр FFT владельца. */
    bool echo;        /* Script requests playback echo suppression. */
    bool monitor;        /* Request capture independently of RTMP publication. */
    bool muted;       /* Capture currently has no native samples. */
    bool active;      /* Last reported onActivity state. */
    unsigned int enhanced_modes; /* Initialized adapter modes / Режимы адаптера. */
    unsigned long enhanced_ticket; /* Latest request or 0 / Последний запрос. */
    bool enhanced_pending; /* Waiting for owner take / Ожидает владельца. */
    FVM_MicrophoneEnhancedOptions enhanced_effective; /* Confirmed settings / Подтверждённые. */
    FVM_MicrophoneEnhancedOptions enhanced_requested; /* Requested settings / Запрошенные. */


    /* EN: Prepare inactive capture at the default supported rate.
     * RU: Подготовить отключённый захват с частотой по умолчанию. */
    State() : hz(FVM_AVM1_MICROPHONE_DEFAULT_HZ), gain(unit_gain), level(-1), silence(default_silence),
        timeout(default_timeout), last_loud(0), voice(0), echo_gain(1), spectral(0), echo(false), monitor(false), muted(true), active(false),
        enhanced_modes(0), enhanced_ticket(0), enhanced_pending(false), enhanced_effective(), enhanced_requested()
    {
        fvm_avm1_microphone_enhanced_init(&enhanced_effective);
        fvm_avm1_microphone_enhanced_init(&enhanced_requested);
        profile[0] = 1;
        profile[1 + FVM_SCRIPT_SOUND_LL] = 1;
        profile[1 + FVM_SCRIPT_SOUND_LR] = 0;
        profile[1 + FVM_SCRIPT_SOUND_RL] = 0;
        profile[1 + FVM_SCRIPT_SOUND_RR] = 1;
    }


    /* EN: Free optional FFT storage. / RU: Освободить память FFT. */
    ~State() { delete spectral; }
};


/* EN: Destroy the private controls with the owning Microphone object.
 * RU: Удалить параметры вместе с объектом Microphone. */
void release(void *payload)
{
    delete static_cast<State *>(payload);
}


/* EN: Borrow native controls only for a valid receiver from this context.
 * RU: Заимствовать параметры только для действующего объекта этого контекста. */
State *state(FVM_Context *context, FVM_Object *object)
{
    return object && object->owner == context && object->resource_kind == FVM_RESOURCE_AVM1_MICROPHONE &&
        object->release_resource == release ? static_cast<State *>(object->resource) : 0;
}


/* EN: Admit device updates at an owner safe point, outside script and collection.
 * RU: Допустить обновление устройства в безопасной точке вне сценария и сборки. */
bool available(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing &&
        !context->gc_native_depth && !context->script_depth && !context->avm1_execution_depth;
}


/* [GC:] EN: Borrow the installed prototype independently of the script global.
 * RU: Заимствовать установленный прототип независимо от глобальной переменной. */
FVM_Object *prototype(FVM_Context *context)
{
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator constructor =
        context->constructors.find("MovieClip");
    FVM_Object *movieclip = 0, *microphone = 0;
    if (constructor != context->constructors.end() &&
        private_object(constructor->second.root, "prototype", movieclip) == FVM_OK)
    {
        private_object(movieclip, prototype_key, microphone);
    }
    return microphone;
}


/* [GC:] EN: Construct and pin a native receiver with the already managed label.
 * RU: Создать и закрепить нативный объект с управляемой строкой имени. */
FVM_Result create(FVM_Context *context, FVM_Object *base, const FVM_Value &name, FVM_Object **out)
{
    FVM_Object *microphone = 0;
    FVM_Result result = fvm_object_create(context, &microphone);
    if (result != FVM_OK)
    {
        return result;
    }
    State *payload = new (std::nothrow) State();
    if (!payload)
    {
        return FVM_OUT_OF_MEMORY;
    }
    microphone->prototype = base;
    microphone->resource_kind = FVM_RESOURCE_AVM1_MICROPHONE;
    microphone->resource = payload;
    microphone->release_resource = release;
    microphone->resource_result = name;
    microphone->resource_result_valid = true;
    result = fvm_gc_pin(context, microphone);
    if (result == FVM_OK)
    {
        *out = microphone;
    }
    return result;
}


/* [GC:] EN: Return the registered microphone when the omitted or numeric index is zero.
 * RU: Вернуть зарегистрированный микрофон при отсутствии индекса или индексе ноль. */
FVM_Result get(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    *out = object(0);
    FVM_Value index = number(0);
    const FVM_Result result = count && args[0].type != FVM_VALUE_UNDEFINED ?
        fvm_exec_to_number(context, 1, args, &index) : FVM_OK;
    if (result == FVM_OK && index.number == 0)
    {
        if (fvm_capture::microphone_allowed(context))
        {
            *out = object(context->avm1_microphone);
        }
    }
    return result;
}


/* [GC:] EN: Return a fresh Array of names for sources granted to this context.
 * RU: Вернуть новый Array с именами источников, разрешённых этому контексту. */
FVM_Result names(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *microphone = fvm_capture::microphone_allowed(context) ? context->avm1_microphone : 0;
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, microphone ? 1UL : 0UL, &array, true);
    if (result == FVM_OK && microphone)
    {
        result = fvm_array_store_own(context, array, 0, microphone->resource_result);
    }
    if (result == FVM_OK)
    {
        *out = object(array);
    }
    return result;
}


/* EN: Read the device label for a valid receiver. / RU: Прочитать имя действующего устройства. */
FVM_Result name(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (state(context, self))
    {
        *out = self->resource_result;
    }
    return FVM_OK;
}


/* EN: Return index zero for the one host source. / RU: Вернуть нулевой индекс источника. */
FVM_Result index(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (state(context, self))
    {
        fvm_value_number(out, 0);
    }
    return FVM_OK;
}


/* EN: Read one current numeric control in its documented units.
 * RU: Прочитать числовой параметр в документированных единицах. */
template <double State::*field>
FVM_Result control(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (State *source = state(context, self))
    {
        fvm_value_number(out, source->*field);
    }
    return FVM_OK;
}


/* EN: Return nominal capture rate in kHz. / RU: Вернуть номинальную частоту захвата в кГц. */
FVM_Result rate(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (State *source = state(context, self))
    {
        fvm_value_number(out, source->hz / static_cast<unsigned int>(milliseconds));
    }
    return FVM_OK;
}


/* EN: Return a current Boolean control or status. / RU: Прочитать логическое состояние. */
template <bool State::*field>
FVM_Result flag(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (State *source = state(context, self))
    {
        fvm_value_boolean(out, source->*field);
    }
    return FVM_OK;
}


/* [GC:] EN: Coerce and set a finite gain in the 0–100 range.
 * RU: Привести и задать усиление в пределах 0–100. */
FVM_Result set_gain(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    State *source = state(context, self);
    FVM_Value value;
    if (!source || !count)
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_exec_to_number(context, 1, args, &value);
    if (result == FVM_OK && value.number >= 0 && value.number <= max_level)
    {
        source->gain = std::floor(value.number);
    }
    return result;
}


}
#include "microphone_monitor.inc"
namespace
{


/* [GC:] EN: Select an FLV PCM rate; 8 kHz uses the next supported tier.
 * RU: Выбрать частоту PCM для FLV. Запрос 8 кГц выбирает следующую доступную ступень. */
FVM_Result set_rate(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    State *source = state(context, self);
    FVM_Value value;
    if (!source || !count)
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_exec_to_number(context, 1, args, &value);
    if (result == FVM_OK)
    {
        const double kHz = value.number;
        if (kHz == 5 || kHz == 8 || kHz == 11 || kHz == 22 || kHz == 44)
        {
            const unsigned int next = kHz == 5 ? FVM_AVM1_MICROPHONE_LOW_HZ : kHz == 22 ? FVM_AVM1_MICROPHONE_MEDIUM_HZ :
                kHz == 44 ? FVM_AVM1_MICROPHONE_HIGH_HZ : FVM_AVM1_MICROPHONE_DEFAULT_HZ;
            if (next != source->hz)
            {
                const FVM_Result stopped = stop_monitor(context, *source);
                if (stopped != FVM_OK)
                {
                    return stopped;
                }
                source->hz = next;
                if (source->spectral)
                {
                    source->spectral->configure(next);
                }
            }
        }
    }
    return result;
}


/* [GC:] EN: Configure the activity threshold and optional quiet-time duration atomically.
 * RU: Одновременно задать порог активности и необязательную длительность тишины. */
FVM_Result set_silence(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    State *source = state(context, self);
    FVM_Value level, timeout;
    if (!source || !count)
    {
        return FVM_OK;
    }
    FVM_Result result = fvm_exec_to_number(context, 1, args, &level);
    timeout = number(source->timeout);
    if (result == FVM_OK && count > 1 && args[1].type != FVM_VALUE_UNDEFINED)
    {
        result = fvm_exec_to_number(context, 1, args + 1, &timeout);
    }
    if (result == FVM_OK && level.number >= 0 && level.number <= max_level &&
        timeout.number >= 0 && timeout.number <= max_timeout)
    {
        source->silence = std::floor(level.number);
        source->timeout = std::floor(timeout.number);
    }
    return result;
}


/* [GC:] EN: Set the codec's suppression request and restore unity gain when disabled.
 * RU: Задать подавление эха и восстановить единичное усиление при отключении. */
FVM_Result set_echo(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args, FVM_Value *, void *)
{
    State *source = state(context, self);
    FVM_Value enabled;
    if (!source)
    {
        return FVM_OK;
    }
    const FVM_Result result = count ? fvm_exec_to_boolean(context, args, &enabled) : FVM_OK;
    if (result == FVM_OK)
    {
        source->echo = count && enabled.boolean;
        if (!source->echo)
        {
            source->echo_gain = 1;
        }
    }
    return result;
}


/* EN: Associate a prototype property with its stable callback and accessor kind.
 * RU: Связать свойство прототипа с постоянным обработчиком и видом доступа. */
struct Binding
{
    const char *name;           /* ActionScript property name. */
    FVM_NativeFunction invoke; /* Callback for the getter or method. */
    bool getter;                /* True for a read-only property. */
};

const Binding members[] = { /* Order determines graph IDs after the two static callbacks. */
    {"name", name, true}, {"index", index, true}, {"muted", flag<&State::muted>, true}, {"rate", rate, true},
    {"gain", control<&State::gain>, true}, {"activityLevel", control<&State::level>, true},
    {"silenceLevel", control<&State::silence>, true}, {"silenceTimeOut", control<&State::timeout>, true},
    {"setGain", set_gain, false}, {"setRate", set_rate, false}, {"setSilenceLevel", set_silence, false},
    {"useEchoSuppression", flag<&State::echo>, true}, {"setUseEchoSuppression", set_echo, false},
    {"setLoopBack", set_loopback, false}};
const size_t member_count = sizeof(members) / sizeof(*members); /* Number of instance callbacks. */


/* [GC:] EN: Update muted/activity before invoking the optional script observers.
 * RU: Обновить muted и активность перед вызовом необязательных обработчиков. */
FVM_Result notify(FVM_Context *context, FVM_Object *microphone, State &source, bool mute, bool active)
{
    const bool changed_mute = source.muted != mute, changed_activity = source.active != active;
    source.muted = mute;
    source.active = active;
    FVM_Result result = changed_mute ? fvm_net::status(context, microphone, mute ? "Microphone.Muted" :
        "Microphone.Unmuted", false) : FVM_OK;
    if (result == FVM_OK && changed_activity)
    {
        FVM_Value event;
        fvm_value_boolean(&event, active);
        result = fvm_avm2::service_value_id(context, microphone) == fvm_avm2::NativeMicrophone ?
            fvm_avm2::service_event(*microphone, fvm_avm2::NativeActivityEvent, "activity", &event) :
            fvm_object_call_optional_args(context, microphone, "onActivity", 1, &event);
    }
    return result;
}

/* EN: Do not suppress a second time after actual enhanced capture processing.
 * RU: Не подавлять эхо повторно после реальной enhanced-обработки захвата. */
bool legacy_echo_enabled(const State &source)
{
    return source.echo && (!source.enhanced_modes || source.enhanced_effective.mode == FVM_MIC_ENHANCED_OFF);
}


#include "microphone_gain.inc"
}

namespace fvm_microphone
{


/* EN/RU: See microphone.hpp. / См. microphone.hpp. */
bool is_source(FVM_Context *context, FVM_Object *object)
{
    return state(context, object) != 0;
}


/* [GC:] EN/RU: See microphone.hpp. / См. microphone.hpp. */
FVM_Result stage(FVM_Context *context, Properties &globals)
{
    FVM_Object *base = 0, *movieclip = 0, *klass = 0, *instance = 0;
    if (private_object(globals.find("Object")->second.object, "prototype", base) != FVM_OK ||
        private_object(globals.find("MovieClip")->second.object, "prototype", movieclip) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_object_create(context, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &instance);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const unsigned int flags = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    klass->prototype = instance->prototype = base;
    klass->properties["prototype"] = object(instance);
    klass->attributes["prototype"] = flags;
    klass->methods["get"].callback = get;
    klass->attributes["get"] = FVM_PROPERTY_BUILTIN_FLAGS;
    klass->accessors["names"].getter = names;
    klass->attributes["names"] = flags;
    for (size_t i = 0; i < member_count; ++i)
    {
        const Binding &member = members[i];
        if (member.getter)
        {
            instance->accessors[member.name].getter = member.invoke;
        }
        else
        {
            instance->methods[member.name].callback = member.invoke;
        }
        instance->attributes[member.name] = member.getter ? flags : FVM_PROPERTY_BUILTIN_FLAGS;
    }
    instance->properties["constructor"] = object(klass);
    instance->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    movieclip->properties[prototype_key] = object(instance);
    movieclip->attributes[prototype_key] = flags;
    globals["Microphone"] = object(klass);
    return FVM_OK;
}


#include "microphone_callback_ids.inc"

}


#include "microphone_enhanced.inc"
#include "microphone_pcm.inc"


/* [GC:] EN/RU: See capture_origin.hpp. / См. capture_origin.hpp. */
bool fvm_capture::microphone_allowed(FVM_Context *context)
{
    const State *source = context ? state(context, context->avm1_microphone) : 0;
    return source && allowed(context, source->url);
}
