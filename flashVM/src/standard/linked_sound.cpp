/* Copyright (c) 2026 bhgv
 * EN: Resolve AVM1 Sound bindings and dispatch numeric linked-audio controls on the owner.
 * RU: Находить связи AVM1 Sound и выполнять числовые команды звука у владельца.
 */
#include "linked_sound.hpp"
#include "movieclip_storage.hpp"
#include "movieclip_sound_constants.h"
#include "../core/property_lookup.hpp"
#include "../core/resource_kinds.h"
#include "../swf/sound_constants.h"
#include "flashvm/swf_sound.h"
#include "flashvm/standard.h"
#include <cmath>
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;

const double milliseconds_per_second = 1000.0; /* Sound time getters return milliseconds. */
const unsigned long max_identity = 0xffffffffUL; /* Stable exact decimal identity range. */

/* Keep internal data separate from user Sound properties. */
enum Slot
{
    TARGET,    /* Optional destination MovieClip. */
    SOURCE,    /* Root defining the attached sound. */
    SOUND_ID,  /* Validated DefineSound identity. */
    INSTANCE,  /* Unique numeric identity for host controls. */
    DURATION,  /* Duration in milliseconds. */
    VOLUME,    /* Volume percentage. */
    PAN        /* Stereo balance percentage. */
};


/* [GC:] EN: Borrow the state of a real Sound. / RU: Заимствовать состояние нативного Sound. */
FVM_Object *sound_state(FVM_Object *receiver)
{
    return receiver && receiver->resource_kind == FVM_RESOURCE_LINKED_SOUND
        ? receiver->resource_result.object : 0;
}


/* [GC:] EN: Read a fixed own object edge by bytes without allocating.
 * RU: Прочитать собственную ссылку по байтам имени без выделения памяти. */
FVM_Object *own_edge(FVM_Object *object, const char *name)
{
    const size_t size = std::strlen(name);
    for (Properties::const_iterator i = object->properties.begin(); i != object->properties.end(); ++i)
    {
        if (i->first.size() == size && !std::memcmp(i->first.data(), name, size))
        {
            return i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        }
    }
    return 0;
}


/* [GC:] EN: Borrow the selected source's library without allocating a name key.
 * RU: Заимствовать библиотеку выбранного источника без выделения ключа имени. */
FVM_Object *clip_library(FVM_Object *clip)
{
    FVM_Object *data = 0;
    return state(clip, data) == FVM_OK ? own_edge(data, "library") : 0;
}


/* [GC:] EN: Validate a canonical source before resolving an audio identity.
 * RU: Проверить канонический источник до разрешения идентификатора звука. */
bool matches_source(FVM_Context *context, FVM_Object *root)
{
    FVM_Object *data = 0, *frames = 0;
    FVM_Value source;
    if (!root || root->owner != context || state(root, data) != FVM_OK ||
        private_object(data, "frames", frames) != FVM_OK || field(frames, "sound_source", source) != FVM_OK ||
        source.type != FVM_VALUE_STRING || !source.string ||
        fvm_string_size(source) % FVM_MOVIECLIP_SOUND_HEX_PER_BYTE ||
        fvm_string_size(source) / FVM_MOVIECLIP_SOUND_HEX_PER_BYTE != context->swf_bytes.size())
    {
        return false;
    }
    const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < context->swf_bytes.size(); ++i)
    {
        const unsigned char byte = context->swf_bytes[i];
        if (source.string[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE] != digits[byte >> FVM_MOVIECLIP_SOUND_NIBBLE_SHIFT] ||
            source.string[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE + 1] != digits[byte & FVM_MOVIECLIP_SOUND_NIBBLE_MASK])
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Look up a linkage in the constructor target's or calling clip's library.
 * RU: Найти имя связи в библиотеке цели конструктора или вызывающего клипа. */
FVM_Result find_linkage(FVM_Context *context, FVM_Object *data, const FVM_Value &name, FVM_Object *&root,
    unsigned int &id)
{
    FVM_Value converted;
    FVM_Result result = fvm_exec_to_string(context, &name, &converted);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *clip = data->indexed[TARGET].object;
    if (!clip)
    {
        clip = context->avm1_base_clip ? context->avm1_base_clip : context->swf_root;
    }
    if (!clip && context->swf_loaded)
    {
        result = fvm_swf_root(context, &clip);
        if (result != FVM_OK)
        {
            return result == FVM_UNSUPPORTED ? FVM_NOT_FOUND : result;
        }
    }
    FVM_Object *library = clip_library(clip), *exports = 0;
    if (!library || private_object(library, "sound_exports", exports) != FVM_OK ||
        private_object(library, "root", root) != FVM_OK)
    {
        return FVM_NOT_FOUND;
    }
    const fvm_detail::string key(converted.string, fvm_string_size(converted));
    Properties::const_iterator found = exports->properties.find(key);
    if (found == exports->properties.end())
    {
        for (found = exports->properties.begin(); found != exports->properties.end(); ++found)
        {
            if (fvm_avm1_folded_name_equal(found->first, key))
            {
                break;
            }
        }
    }
    if (found == exports->properties.end() || found->second.type != FVM_VALUE_NUMBER ||
        !(found->second.number >= 1 && found->second.number <= FVM_SWF_SOUND_ID_MAX) ||
        !matches_source(context, root))
    {
        return FVM_NOT_FOUND;
    }
    id = static_cast<unsigned int>(found->second.number);
    return FVM_OK;
}


/* [GC:] EN: Separate native requests from script reentry and canonical replacement.
 * RU: Отделить нативные запросы от повторного входа скрипта и замены источника. */
class Delivery
{
    FVM_Context *context_; /* Owner with busy flag set for this call. */

  public:
    /* Enter one non-reentrant host audio request. */
    explicit Delivery(FVM_Context *context) : context_(context) { context->movieclip_sound_busy = true; }
    /* Restore canonical access at every exit. */
    ~Delivery() { context_->movieclip_sound_busy = false; }
};


/* [GC:] EN: Send a copied request to the owner-side audio provider if installed.
 * RU: Передать копию запроса звуковому поставщику владельца, если он установлен. */
FVM_Result deliver(FVM_Context *context, FVM_Object *root, FVM_ScriptSoundRequest &request)
{
    if (!context->script_sound_callback || context->movieclip_sound_busy)
    {
        return FVM_OK;
    }
    Delivery active(context);
    return context->script_sound_callback(context, root, &request, context->script_sound_userdata);
}


/* [GC:] EN: Create one Sound with private native identity and traced clip edges.
 * RU: Создать Sound с нативным идентификатором и отслеживаемыми ссылками на клипы. */
FVM_Result construct(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *klass)
{
    if (context->script_sound_sequence == max_identity)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Value instance;
    FVM_Result result = fvm_connections::construct(context, self, argc, argv, &instance, klass);
    FVM_Object *data = 0;
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &data);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *clip = argc && argv->type == FVM_VALUE_OBJECT &&
        argv->object->resource_kind == FVM_RESOURCE_MOVIECLIP ? argv->object : 0;
    data->indexed[TARGET] = object(clip);
    data->indexed[SOURCE] = object(0);
    data->indexed[SOUND_ID] = number(0);
    data->indexed[INSTANCE] = number(++context->script_sound_sequence);
    fvm_value_undefined(&data->indexed[DURATION]);
    data->indexed[VOLUME] = number(FVM_SCRIPT_SOUND_GAIN_MAX);
    data->indexed[PAN] = number(0);
    instance.object->resource_kind = FVM_RESOURCE_LINKED_SOUND;
    instance.object->resource_result = object(data);
    instance.object->resource_result_valid = true;
    *out = instance;
    return FVM_OK;
}


/* [GC:] EN: Remember a validated linkage and duration, without starting playback.
 * RU: Запомнить проверенное имя связи и длительность без запуска звука. */
FVM_Result attach(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    FVM_Object *data = sound_state(self), *root = 0;
    unsigned int id = 0;
    if (!data || !argc)
    {
        return FVM_OK;
    }
    FVM_Result result = find_linkage(context, data, *argv, root, id);
    if (result == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    FVM_SWFSoundInfo info;
    info.struct_size = sizeof(info);
    if (result == FVM_OK)
    {
        result = fvm_swf_sound_info(context, id, &info);
    }
    if (result == FVM_OK)
    {
        data->indexed[SOURCE] = object(root);
        data->indexed[SOUND_ID] = number(id);
        const double seconds = static_cast<double>(info.sample_count) / info.sample_rate;
        data->indexed[DURATION] = number(std::floor(seconds * milliseconds_per_second + 0.5));
    }
    return result;
}


/* [GC:] EN: Start a linked voice with normalized offset and repetitions.
 * RU: Запустить связанный голос с нормализованным смещением и повторами. */
FVM_Result start(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    FVM_Object *data = sound_state(self);
    if (!data)
    {
        return FVM_OK;
    }
    double seconds = 0, plays = 1;
    FVM_Result result = argc ? fvm_value_to_number(context, argv, &seconds) : FVM_OK;
    if (result == FVM_OK && argc > 1)
    {
        result = fvm_value_to_number(context, argv + 1, &plays);
    }
    FVM_Object *root = data->indexed[SOURCE].object;
    if (result != FVM_OK || !root || !matches_source(context, root))
    {
        return result;
    }
    FVM_ScriptSoundRequest request = {FVM_SCRIPT_SOUND_START, static_cast<unsigned int>(data->indexed[SOUND_ID].number),
        static_cast<unsigned long>(data->indexed[INSTANCE].number),
        !(plays >= 1) ? 1U : plays > FVM_SCRIPT_SOUND_MAX_PLAYS ? FVM_SCRIPT_SOUND_MAX_PLAYS : static_cast<unsigned int>(plays),
        seconds >= 0 ? seconds : 0, static_cast<int>(data->indexed[VOLUME].number),
        static_cast<int>(data->indexed[PAN].number)};
    return deliver(context, root, request);
}


/* [GC:] EN: Stop all voices or all instances of a named linkage.
 * RU: Остановить все голоса или экземпляры звука с указанным именем. */
FVM_Result stop(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    FVM_Object *data = sound_state(self), *root = 0;
    unsigned int id = 0;
    if (!data)
    {
        return FVM_OK;
    }
    const FVM_Result result = argc ? find_linkage(context, data, *argv, root, id) : FVM_OK;
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    const unsigned long instance = data->indexed[TARGET].object
        ? static_cast<unsigned long>(data->indexed[INSTANCE].number) : 0;
    FVM_ScriptSoundRequest request = {FVM_SCRIPT_SOUND_STOP, id, instance, 0, 0, 0, 0};
    return deliver(context, root, request);
}


/* EN: Read one Sound number. / RU: Вернуть одно числовое свойство Sound. */
template <Slot slot>
FVM_Result get(FVM_Context *, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = sound_state(self);
    if (data)
    {
        *out = data->indexed[slot];
    }
    return FVM_OK;
}


/* [GC:] EN: Update the instance and any still active voices.
 * RU: Обновить экземпляр и его активные голоса. */
template <Slot slot>
FVM_Result set(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *)
{
    FVM_Object *data = sound_state(self);
    if (!data || !argc)
    {
        return FVM_OK;
    }
    double value = 0;
    const FVM_Result result = fvm_value_to_number(context, argv, &value);
    if (result != FVM_OK)
    {
        return result;
    }
    const int lower = slot == PAN ? -FVM_SCRIPT_SOUND_GAIN_MAX : 0;
    const int upper = FVM_SCRIPT_SOUND_GAIN_MAX;
    data->indexed[slot] = number(value != value ? 0 : value < lower ? lower : value > upper ? upper : static_cast<int>(value));
    FVM_ScriptSoundRequest request = {FVM_SCRIPT_SOUND_TRANSFORM, 0,
        static_cast<unsigned long>(data->indexed[INSTANCE].number), 0, 0,
        static_cast<int>(data->indexed[VOLUME].number), static_cast<int>(data->indexed[PAN].number)};
    return deliver(context, data->indexed[SOURCE].object, request);
}


/* EN: Read the producer's latest source-frame position in milliseconds.
 * RU: Прочитать текущую позицию исходного кадра микшера в миллисекундах. */
FVM_Result position(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = sound_state(self);
    if (!data || !data->indexed[SOURCE].object)
    {
        return FVM_OK;
    }
    FVM_ScriptSoundRequest request = {FVM_SCRIPT_SOUND_POSITION, 0,
        static_cast<unsigned long>(data->indexed[INSTANCE].number), 0, 0, 0, 0};
    const FVM_Result result = deliver(context, data->indexed[SOURCE].object, request);
    if (result == FVM_OK)
    {
        *out = number(std::floor(request.seconds * milliseconds_per_second));
    }
    return result;
}

const fvm_connections::Binding bindings[] = { /* Append-only graph IDs for the standard class/prototype. */
    {5072, 0, construct},
    {5073, "attachSound", attach},
    {5074, "start", start},
    {5075, "stop", stop},
    {5076, "getVolume", get<VOLUME>},
    {5077, "setVolume", set<VOLUME>},
    {5078, "getPan", get<PAN>},
    {5079, "setPan", set<PAN>},
    {5080, "duration", get<DURATION>},
    {5081, "position", position}};
const size_t duration_index = 8; /* First read-only time getter in the descriptor table. */
const size_t binding_count = sizeof(bindings) / sizeof(bindings[0]); /* Method and getter count plus constructor. */
}


/* [GC:] EN/RU: See linked_sound.hpp. / См. linked_sound.hpp. */
FVM_Result fvm_linked_sound_stage(FVM_Context *context, fvm_connections::Properties &globals)
{
    FVM_Object *klass = 0;
    const FVM_Result result = fvm_connections::stage(context, globals, "Sound", bindings, duration_index, false, &klass);
    if (result == FVM_OK)
    {
        FVM_Object *prototype = klass->properties["prototype"].object;
        for (size_t i = duration_index; i < binding_count; ++i)
        {
            FVM_AccessorEntry accessor;
            accessor.getter = bindings[i].callback;
            prototype->accessors[bindings[i].name] = accessor;
            prototype->attributes[bindings[i].name] =
                FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY | FVM_LINKED_SOUND_TIME_VERSION;
        }
    }
    return result;
}


/* EN/RU: See linked_sound.hpp. / См. linked_sound.hpp. */
unsigned long fvm_linked_sound_callback_id(FVM_NativeFunction function)
{
    for (size_t i = 0; i < binding_count; ++i)
    {
        if (bindings[i].callback == function)
        {
            return bindings[i].id;
        }
    }
    return 0;
}


/* EN/RU: See linked_sound.hpp. / См. linked_sound.hpp. */
FVM_NativeFunction fvm_linked_sound_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < binding_count; ++i)
    {
        if (bindings[i].id == id)
        {
            return bindings[i].callback;
        }
    }
    return 0;
}


/* [GC:] EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_script_sound_set_callback(FVM_Context *context, FVM_ScriptSoundCallback callback,
    void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        context->movieclip_sound_busy || (!callback && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->script_sound_callback = callback;
    context->script_sound_userdata = userdata;
    return FVM_OK;
}


/* [GC:] EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" int fvm_script_sound_has_exports(const FVM_Object *root)
{
    FVM_Object *library = clip_library(const_cast<FVM_Object *>(root));
    FVM_Object *exports = library ? own_edge(library, "sound_exports") : 0;
    return exports && !exports->properties.empty();
}
