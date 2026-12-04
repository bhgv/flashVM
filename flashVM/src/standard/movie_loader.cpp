/* Copyright (c) 2026 bhgv
 * EN: MovieClipLoader ActionScript class, progress snapshots and owner-thread events.
 * RU: Класс MovieClipLoader, снимки прогресса и события в потоке-владельце.
 */
#include "movie_loader.hpp"
#include "data/data_internal.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_state.hpp"
#include "movieclip_levels.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/optional_method.hpp"
#include "flashvm/broadcaster.h"
#include "flashvm/property.h"
#include <cstring>
#include <cmath>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;

const char loader_marker[] = "$movieClipLoader"; /* Own marker distinguishing an initialized loader. */
const char progress_key[] = "movieLoaderProgress"; /* Native state edge, independent of script properties. */
const fvm_detail::string init_key("movieLoaderInit"); /* Loader retained through the first frame. */


/* EN: Check the owner lifecycle before accessing a loader binding.
 * RU: Проверить состояние владельца до обращения к привязке загрузки. */
bool usable(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing;
}


/* [GC:] EN: Recognize an initialized same-context MovieClipLoader receiver.
 * RU: Определить созданный MovieClipLoader в том же контексте. */
bool usable_loader(FVM_Context *context, FVM_Object *loader)
{
    return usable(context) && loader && loader->owner == context &&
        loader->properties.find(loader_marker) != loader->properties.end();
}


/* [GC:] EN: Decode the loaded resource's URL variables before notifying onLoadComplete.
 * RU: Установить переменные из URL загруженного ресурса перед onLoadComplete. */
FVM_Result apply_query(FVM_Context *context, FVM_Object *target, FVM_Object *data)
{
    const Properties::const_iterator source = data->properties.find("source_base");
    if (source == data->properties.end() || source->second.type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    const char *url = source->second.string;
    const size_t size = fvm_string_size(source->second);
    const char *fragment = static_cast<const char *>(std::memchr(url, '#', size));
    const char *end = fragment ? fragment : url + size;
    const char *query = static_cast<const char *>(std::memchr(url, '?', (size_t)(end - url)));
    if (!query || ++query == end)
    {
        return FVM_OK;
    }
    return fvm_data::decode_form(context, target, query, (size_t)(end - query));
}


/* [GC:] EN: Resolve the target from value, reserving a numbered root only for a load.
 * RU: Разрешить цель из value, резервируя нумерованный корень только для загрузки. */
FVM_Result clip_target(FVM_Context *context, const FVM_Value &value, FVM_Object *&out,
    bool load, unsigned long &level, bool &created)
{
    FVM_Value target = value;
    FVM_Result result = FVM_OK;
    const bool numbered = value.type == FVM_VALUE_NUMBER ||
        (value.type == FVM_VALUE_STRING && fvm_movieclip_levels::name(value.string, fvm_string_size(value), true, level));
    if (value.type == FVM_VALUE_NUMBER)
    {
        if (!(value.number >= 0 && value.number <= FVM_AVM1_MOVIE_LEVEL_MAX) ||
            value.number != std::floor(value.number))
        {
            return FVM_NOT_FOUND;
        }
        level = static_cast<unsigned long>(value.number);
    }
    if (numbered && level)
    {
        if (load)
        {
            return fvm_movieclip_levels::reserve(context, level, out, created);
        }
        out = fvm_movieclip_levels::lookup(context, level);
        return out ? FVM_OK : FVM_NOT_FOUND;
    }
    if (numbered)
    {
        FVM_Object *root = fvm_movieclip_levels::lookup(context, 0);
        if (root)
        {
            target = object(root);
        }
        else
        {
            result = fvm_get_global(context, "_root", &target);
        }
    }
    else if (value.type == FVM_VALUE_STRING)
    {
        result = fvm_exec_scope_target(context, 0, context->avm1_target_clip, context->avm1_base_clip, &value, &target);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *data = 0;
    if (target.type != FVM_VALUE_OBJECT || state(target.object, data) != FVM_OK || data->owner != context ||
        fvm_movieclip_is_class_prototype(target.object))
    {
        return FVM_NOT_FOUND;
    }
    out = target.object;
    return FVM_OK;
}


/* [GC:] EN: Queue loadClip(url, target) or unloadClip(target) against the captured clip identity.
 * RU: Поставить в очередь loadClip(url, target) или unloadClip(target) для найденного клипа. */
template <bool unload>
FVM_Result request(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
    if (!usable_loader(context, self) || !context->avm1_movies.request || argc < (unload ? 1U : 2U))
    {
        return FVM_OK;
    }
    FVM_Value text;
    const char *url = 0;
    size_t size = 0;
    FVM_Result result = FVM_OK;
    if (!unload)
    {
        result = fvm_exec_to_string(context, argv, &text);
        if (result != FVM_OK)
        {
            return result;
        }
        url = text.string;
        size = fvm_string_size(text);
        if (!size || std::memchr(url, 0, size))
        {
            return FVM_OK;
        }
    }
    FVM_Object *target = 0;
    unsigned long level = 0;
    bool created = false;
    result = clip_target(context, argv[unload ? 0 : 1], target, !unload, level, created);
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED ? FVM_OK : result;
    }
    /* A named level address uses level navigation without MovieClipLoader events.
     * Строковый адрес уровня использует навигацию без событий MovieClipLoader. */
    FVM_Object *observer = !unload && level && argv[1].type == FVM_VALUE_STRING ? 0 : self;
    result = context->avm1_movies.request(context, observer, target, url, size, context->avm1_movies.userdata);
    if (result != FVM_OK && created)
    {
        fvm_movieclip_levels::forget(context, level, target);
    }
    if (result == FVM_OUT_OF_MEMORY)
    {
        return result;
    }
    fvm_value_boolean(out, result == FVM_OK);
    return FVM_OK;
}


/* [GC:] EN: Return an independent progress object for a valid target clip.
 * RU: Вернуть отдельный снимок прогресса для допустимого клипа. */
FVM_Result progress(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    if (!usable_loader(context, self) || !argc)
    {
        return FVM_OK;
    }
    FVM_Object *clip = 0, *data = 0, *counts = 0;
    unsigned long level = 0;
    bool created = false;
    FVM_Result result = clip_target(context, argv[0], clip, false, level, created);
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    result = state(clip, data);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value loaded = number(0), total = number(0);
    if (private_object(data, progress_key, counts) == FVM_OK && counts && counts->owner == context)
    {
        field(counts, "bytesLoaded", loaded);
        field(counts, "bytesTotal", total);
    }
    else
    {
        FVM_MovieClipContentInfo info;
        result = fvm_movieclip_content_info_init(&info);
        if (result == FVM_OK)
        {
            result = fvm_movieclip_get_content_info(context, clip, &info);
        }
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (result == FVM_OK)
        {
            loaded = total = number((double)info.encoded_bytes);
        }
    }
    FVM_Object *snapshot = 0;
    result = fvm_object_create(context, &snapshot);
    if (result == FVM_OK)
    {
        snapshot->prototype = context->object_builtin_prototype;
        snapshot->properties["bytesLoaded"] = loaded;
        snapshot->properties["bytesTotal"] = total;
        *out = object(snapshot);
    }
    return result;
}


/* [GC:] EN: Allocate one loader and seed its private broadcaster with the receiver itself.
 * RU: Создать загрузчик и зарегистрировать сам объект в его списке слушателей. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *data)
{
    FVM_Object *instance = 0, *prototype = 0;
    FVM_Result result = private_object(static_cast<FVM_Object *>(data), "prototype", prototype);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &instance);
    }
    if (result == FVM_OK)
    {
        instance->prototype = prototype;
        result = fvm_broadcaster_initialize(context, instance);
    }
    if (result == FVM_OK)
    {
        FVM_Value receiver = object(instance);
        result = fvm_object_call_optional_args(context, instance, "addListener", 1, &receiver);
        if (result == FVM_OK)
        {
            instance->properties[loader_marker] = number(1);
            instance->attributes[loader_marker] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
            *out = receiver;
        }
    }
    return result;
}


/* [GC:] EN: Dispatch a specific event with its target and optional values from extra.
 * RU: Доставить событие с целевым клипом и дополнительными значениями из extra. */
FVM_Result notify(FVM_Context *context, FVM_Object *loader, FVM_Object *clip, const char *method,
    unsigned int length, const FVM_Value *extra)
{
    FVM_Value values[4];
    FVM_Result result = fvm_value_string(values, method);
    if (result != FVM_OK)
    {
        return result;
    }
    values[1] = object(clip);
    for (unsigned int i = 0; i < length; ++i)
    {
        values[2 + i] = extra[i];
    }
    return fvm_object_call_optional_args(context, loader, "broadcastMessage", length + 2, values);
}


/* EN: Link one stable callback ID to its prototype method.
 * RU: Связать стабильный ID обработчика с методом прототипа. */
struct Binding
{
    unsigned long id;            /* ID in the portable object graph. */
    const char *name;            /* Prototype member or null for the constructor. */
    FVM_NativeFunction callback; /* C-native implementation. */
};

const Binding bindings[] = { /* Append-only MovieClipLoader callback IDs. */
    {4980, 0, construct},
    {4981, "loadClip", request<false>},
    {4982, "unloadClip", request<true>},
    {4983, "getProgress", progress}};
}


/* [GC:] EN/RU: See movie_loader.hpp. / См. movie_loader.hpp. */
FVM_Result fvm_movie_loader_stage(FVM_Context *context, Properties &globals)
{
    FVM_Object *klass = 0, *prototype = 0;
    FVM_Result result = fvm_object_create(context, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    result = private_object(globals["Function"].object, "prototype", klass->prototype);
    if (result == FVM_OK)
    {
        result = private_object(globals["Object"].object, "prototype", prototype->prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    prototype->properties["constructor"] = object(klass);
    prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    klass->properties["prototype"] = object(prototype);
    klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
    FVM_NativeEntry entry;
    entry.callback = construct;
    entry.root = klass;
    entry.userdata = klass;
    klass->constructable = klass->invocable = entry;
    for (size_t i = 1; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        prototype->methods[bindings[i].name].callback = bindings[i].callback;
        prototype->attributes[bindings[i].name] = FVM_PROPERTY_BUILTIN_FLAGS;
    }
    globals["MovieClipLoader"] = object(klass);
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_movie_loader.h. / См. flashvm/avm1_movie_loader.h. */
extern "C" FVM_Result fvm_avm1_set_movie_request(FVM_Context *context, FVM_AVM1MovieRequest callback, void *userdata)
{
    if (!usable(context) || (!callback && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm1_movies.request = callback;
    context->avm1_movies.userdata = userdata;
    return FVM_OK;
}


/* [GC:] EN/RU: See flashvm/avm1_movie_loader.h. / См. flashvm/avm1_movie_loader.h. */
extern "C" FVM_Result fvm_avm1_movie_load_event(FVM_Context *context, FVM_Object *loader, FVM_Object *target,
    unsigned int phase, size_t received, size_t total, const char *error, unsigned int http_status)
{
    FVM_Object *data = 0;
    if (!usable(context) || (loader && !usable_loader(context, loader)) ||
        state(target, data) != FVM_OK || data->owner != context ||
        phase > FVM_AVM1_MOVIE_LOAD_ERROR || (phase == FVM_AVM1_MOVIE_LOAD_ERROR && !error) ||
        received > FVM_MOVIECLIP_CONTENT_MAX_BYTES || total > FVM_MOVIECLIP_CONTENT_MAX_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        if (!loader)
        {
            return phase == FVM_AVM1_MOVIE_LOAD_COMPLETE &&
                data->properties.find(FVM_MOVIECLIP_LEVEL_KEY) != data->properties.end() ?
                apply_query(context, target, data) : FVM_INVALID_ARGUMENT;
        }
        FVM_Object *counts = 0;
        if (private_object(data, progress_key, counts) != FVM_OK || !counts)
        {
            FVM_Result result = fvm_object_create(context, &counts);
            if (result != FVM_OK)
            {
                return result;
            }
            data->properties[progress_key] = object(counts);
        }
        counts->properties["bytesLoaded"] = number((double)received);
        counts->properties["bytesTotal"] = number((double)total);
        FVM_Value values[2];
        const unsigned int status_args = context->swf_loaded && context->swf_info.version < 8 ? 0 : 1;
        switch (phase)
        {
        case FVM_AVM1_MOVIE_LOAD_START:
        {
            const Properties::iterator level = data->properties.find(FVM_MOVIECLIP_LEVEL_VISIBLE_KEY);
            if (level != data->properties.end())
            {
                level->second = number(1);
            }
            data->properties.erase(init_key);
            return notify(context, loader, target, "onLoadStart", 0, 0);
        }
        case FVM_AVM1_MOVIE_LOAD_PROGRESS:
            values[0] = number((double)received);
            values[1] = number((double)total);
            return notify(context, loader, target, "onLoadProgress", 2, values);
        case FVM_AVM1_MOVIE_LOAD_COMPLETE:
        {
            const FVM_Result result = apply_query(context, target, data);
            if (result != FVM_OK)
            {
                return result;
            }
            data->properties[init_key] = object(loader);
            values[0] = number(http_status);
            return notify(context, loader, target, "onLoadComplete", status_args, values);
        }
        default:
            data->properties.erase(init_key);
            const FVM_Result result = fvm_value_string(values, error);
            values[1] = number(http_status);
            return result == FVM_OK ? notify(context, loader, target, "onLoadError", 1 + status_args, values) : result;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See movie_loader.hpp. / См. movie_loader.hpp. */
FVM_Result fvm_movie_loader_init_frame(FVM_Context *context, FVM_Object *target, FVM_Object *original)
{
    const Properties::iterator entry = original->properties.find(init_key);
    if (entry == original->properties.end())
    {
        return FVM_OK;
    }
    FVM_Object *loader = entry->second.type == FVM_VALUE_OBJECT ? entry->second.object : 0;
    FVM_ObjectRootScope root(context, loader);
    original->properties.erase(init_key);
    FVM_Object *current = 0;
    bool removed = false;
    FVM_Result result = state(target, current);
    if (result == FVM_OK && current == original && usable_loader(context, loader))
    {
        result = fvm_movieclip_scene_removed(context, target, &removed);
        if (result == FVM_OK && !removed)
        {
            result = notify(context, loader, target, "onLoadInit", 0, 0);
        }
    }
    return result;
}


/* EN/RU: See movie_loader.hpp. / См. movie_loader.hpp. */
unsigned long fvm_movie_loader_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].callback == callback)
        {
            return bindings[i].id;
        }
    }
    return 0;
}


/* EN/RU: See movie_loader.hpp. / См. movie_loader.hpp. */
FVM_NativeFunction fvm_movie_loader_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].id == id)
        {
            return bindings[i].callback;
        }
    }
    return 0;
}
