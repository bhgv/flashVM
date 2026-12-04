/* Copyright (c) 2026 bhgv
 * EN: Expose placed video surfaces and their playback settings to AVM1.
 * RU: Размещённые видеоповерхности и настройки воспроизведения для AVM1.
 */
#include "video_class.hpp"
#include "camera.hpp"
#include "microphone.hpp"
#include "connection/net_stream.hpp"
#include "bitmap_state.hpp"
#include "movieclip_video.hpp"
#include "../swf/video.hpp"
#include "flashvm/execution.h"
#include "flashvm/property.h"

#define FVM_VIDEO_CALLBACK_BASE 5062UL /* Stable beginning of Video callback IDs in transferred graphs. */

namespace
{
using namespace fvm_movieclip_storage;

const char class_key[] = "$authoredVideoClass"; /* System Video class retained by MovieClip.prototype. */
const char ready_key[] = "$videoPrototypeReady"; /* Tracks one-time native property setup. */


/* [GC:] EN: Construct a plain script object on the current edition of the Video prototype.
 * RU: Создать обычный объект скрипта с текущим прототипом Video. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out,
    void *userdata)
{
    FVM_Object *prototype = 0, *instance = 0;
    private_object(static_cast<FVM_Object *>(userdata), "prototype", prototype);
    const FVM_Result result = fvm_object_create(context, &instance);
    if (result == FVM_OK)
    {
        instance->prototype = prototype;
        *out = object(instance);
    }
    return result;
}


/* [GC:] EN: Clear only the picture of a placed video clip.
 * RU: Очистить изображение размещённого видео. */
FVM_Result clear(FVM_Context *context, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    FVM_Object *data = 0, *symbol = 0;
    return fvm_movieclip_video_state(clip, data, symbol) ? fvm_movieclip_clear_video(context, data, symbol) : FVM_OK;
}


/* [GC:] EN: Report the last realized pixel extent; empty surfaces start at zero.
 * RU: Вернуть размеры последнего кадра в пикселях. Для пустого видео вернуть ноль. */
template <bool horizontal>
FVM_Result dimension(FVM_Context *, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = 0, *symbol = 0;
    if (fvm_movieclip_video_state(clip, data, symbol))
    {
        unsigned long value = 0;
        if (integer_field(data, horizontal ? "swf_video_width" : "swf_video_height", FVM_VIDEO_MAX_EXTENT, value) !=
            FVM_OK)
        {
            /* [GC:] Existing serialized pictures can predate the separate decoded extent. */
            FVM_Object *surface = 0;
            FVM_BitmapState *pixels = private_object(data, "swf_video_surface", surface) == FVM_OK ?
                fvm_bitmap_pixels(surface) : 0;
            if (pixels)
            {
                value = horizontal ? pixels->width : pixels->height;
            }
        }
        fvm_value_number(out, value);
    }
    return FVM_OK;
}


/* [GC:] EN: Read the per-instance override, or fall back to the authored setting.
 * RU: Прочитать настройку экземпляра или использовать значение из SWF. */
template <bool smoothing>
FVM_Result option(FVM_Context *, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = 0, *symbol = 0;
    if (fvm_movieclip_video_state(clip, data, symbol))
    {
        const char *name = smoothing ? "video_smoothing" : "video_deblocking";
        const unsigned int limit = smoothing ? 1U : FVM_VIDEO_DEBLOCKING_MAX;
        unsigned long value = 0;
        if (integer_field(data, name, limit, value) != FVM_OK &&
            integer_field(symbol, name, limit, value) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (smoothing)
        {
            fvm_value_boolean(out, value != 0);
        }
        else
        {
            fvm_value_number(out, value);
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Apply ActionScript coercion, then recheck the native receiver before writing.
 * RU: Преобразовать значение ActionScript и перепроверить получателя перед записью. */
template <bool smoothing>
FVM_Result set_option(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *values,
    FVM_Value *, void *)
{
    FVM_Object *data = 0, *symbol = 0;
    if (!count || !fvm_movieclip_video_state(clip, data, symbol))
    {
        return FVM_OK;
    }
    FVM_Value value;
    const FVM_Result result = smoothing ? fvm_exec_to_boolean(context, values, &value) :
        fvm_exec_to_number(context, 1, values, &value);
    if (result != FVM_OK || !fvm_movieclip_video_state(clip, data, symbol))
    {
        return result;
    }
    if (smoothing)
    {
        return fvm_movieclip_smooth_video(context, data, value.boolean != 0);
    }
    if (value.number >= 0 && value.number <= FVM_VIDEO_DEBLOCKING_MAX)
    {
        fvm_movieclip_deblock_video(clip, data, static_cast<unsigned int>(value.number));
    }
    return FVM_OK;
}


/* EN: One lazily installed AVM1 property. / RU: Одно отложенное свойство AVM1. */
struct Property
{
    const char *name; /* Prototype property selector. */
    FVM_NativeFunction getter; /* Native read callback. */
    FVM_NativeFunction setter; /* Native write callback if writable. */
};

const Property properties[] = { /* Lazy Video properties set together on first placement. */
    {"width", dimension<true>, 0}, {"height", dimension<false>, 0},
    {"smoothing", option<true>, set_option<true>}, {"deblocking", option<false>, set_option<false>}};

const FVM_NativeFunction callbacks[] = { /* Stable append-only callback ID order. */
    construct, clear, dimension<true>, dimension<false>, option<true>, set_option<true>, option<false>,
    set_option<false>};


/* [GC:] EN: Stage the first native properties of a new Video prototype without changing its kind.
 * RU: Подготовить начальные свойства прототипа Video, сохраняя его тип. */
void initialize(FVM_Object *prototype)
{
    if (prototype->properties.find(ready_key) != prototype->properties.end())
    {
        return;
    }
    Properties values = prototype->properties;
    fvm_detail::map<fvm_detail::string, unsigned int> attributes = prototype->attributes;
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> methods = prototype->methods;
    fvm_detail::map<fvm_detail::string, FVM_AccessorEntry> accessors = prototype->accessors;
    for (size_t i = 0; i < sizeof(properties) / sizeof(properties[0]); ++i)
    {
        const Property &property = properties[i];
        FVM_AccessorEntry accessor;
        accessor.getter = property.getter;
        accessor.setter = property.setter;
        values.erase(property.name);
        methods.erase(property.name);
        accessors[property.name] = accessor;
        attributes[property.name] = FVM_VIDEO_CLASS_VERSION;
    }
    values[ready_key] = number(1);
    attributes[ready_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    prototype->properties.swap(values);
    prototype->methods.swap(methods);
    prototype->accessors.swap(accessors);
    prototype->attributes.swap(attributes);
}
}


/* [GC:] EN/RU: See video_class.hpp. / См. video_class.hpp. */
FVM_Result fvm_video_stage(FVM_Context *context, Properties &globals)
{
    FVM_Object *function = 0, *base = 0, *movieclip = 0, *klass = 0, *prototype = 0;
    if (private_object(globals["Function"].object, "prototype", function) != FVM_OK ||
        private_object(globals["Object"].object, "prototype", base) != FVM_OK ||
        private_object(globals["MovieClip"].object, "prototype", movieclip) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_object_create(context, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    klass->prototype = function;
    prototype->prototype = base;
    klass->properties["prototype"] = object(prototype);
    klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
    prototype->properties["constructor"] = object(klass);
    prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    const char *const transform[] = {"_parent", "_root", "_target", "_url", "_width", "_height", "_xmouse", "_ymouse"};
    for (size_t i = 0; i < sizeof(transform) / sizeof(transform[0]); ++i)
    {
        const char *key = transform[i];
        prototype->accessors[key] = movieclip->accessors.find(key)->second;
        prototype->attributes[key] = movieclip->attributes.find(key)->second;
    }
    FVM_NativeEntry entry;
    entry.callback = clear;
    prototype->methods["clear"] = entry;
    prototype->attributes["clear"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_VIDEO_CLASS_VERSION;
    entry.callback = fvm_net::attach;
    prototype->methods["attachVideo"] = entry;
    prototype->attributes["attachVideo"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_VIDEO_CLASS_VERSION;
    entry.callback = construct;
    entry.root = klass;
    entry.userdata = klass;
    klass->constructable = klass->invocable = entry;
    movieclip->properties[class_key] = object(klass);
    movieclip->attributes[class_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    globals["Video"] = object(klass);
    return FVM_OK;
}


/* [GC:] EN/RU: See video_class.hpp. / См. video_class.hpp. */
FVM_Result fvm_video_bind(FVM_Object *clip)
{
    FVM_Object *klass = 0, *prototype = 0;
    if (clip->prototype && private_object(clip->prototype, class_key, klass) == FVM_OK &&
        private_object(klass, "prototype", prototype) == FVM_OK && prototype)
    {
        initialize(prototype);
        clip->prototype = prototype;
    }
    return FVM_OK;
}


/* EN/RU: See video_class.hpp. / См. video_class.hpp. */
unsigned long fvm_video_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(callbacks) / sizeof(callbacks[0]); ++i)
    {
        if (callbacks[i] == callback)
        {
            return FVM_VIDEO_CALLBACK_BASE + i;
        }
    }
    const unsigned long camera = fvm_camera::callback_id(callback);
    return camera ? camera : fvm_microphone::callback_id(callback);
}


/* EN/RU: See video_class.hpp. / См. video_class.hpp. */
FVM_NativeFunction fvm_video_callback_from_id(unsigned long id)
{
    if (id >= FVM_VIDEO_CALLBACK_BASE && id - FVM_VIDEO_CALLBACK_BASE < sizeof(callbacks) / sizeof(callbacks[0]))
    {
        return callbacks[id - FVM_VIDEO_CALLBACK_BASE];
    }
    const FVM_NativeFunction camera = fvm_camera::callback_from_id(id);
    return camera ? camera : fvm_microphone::callback_from_id(id);
}
