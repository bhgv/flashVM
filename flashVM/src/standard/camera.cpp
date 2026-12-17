/* Copyright (c) 2026 bhgv
 * EN: Expose one explicitly authorized camera and present owner-thread RGBA frames.
 * RU: Предоставить одну разрешённую камеру и показывать кадры RGBA из потока-владельца.
 */
#include "camera.hpp"
#include "base_state.hpp"
#include "connection/net_stream.hpp"
#include "connection/rtmp_session.hpp"
#include "movieclip_provenance_constants.h"
#include "../core/native_call_guard.hpp"
#include "../multimedia/common/session.hpp"
#include "../swf/video.hpp"
#include "flashvm/avm1_camera.h"
#include "flashvm/execution.h"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "flashvm/stage.h"
#include "flashvm/utf8.h"
#include <cfloat>
#include <cstring>
#include <new>
namespace
{
using namespace fvm_movieclip_storage;
using namespace fvm_camera;

const char prototype_key[] = "$cameraPrototype"; /* Retained by the native MovieClip prototype. */
const unsigned long callback_base = 5430UL; /* Stable first Camera callback ID. */


/* EN: Check whether host publication is at an active owner safe point.
 * RU: Проверить, что публикация выполняется в безопасной точке владельца. */
bool available(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting &&
        !context->gc_releasing && !context->gc_native_depth && !context->script_depth && !context->avm1_execution_depth;
}


/* [GC:] EN: Borrow the installed native Camera prototype independently of the script global.
 * RU: Заимствовать нативный прототип Camera независимо от глобальной переменной скрипта. */
FVM_Object *prototype(FVM_Context *context)
{
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator constructor =
        context->constructors.find("MovieClip");
    FVM_Object *movieclip = 0, *camera = 0;
    if (constructor != context->constructors.end() &&
        private_object(constructor->second.root, "prototype", movieclip) == FVM_OK)
    {
        private_object(movieclip, prototype_key, camera);
    }
    return camera;
}


/* EN: Release the private copied frame when the script object is collected.
 * RU: Освободить копию кадра при сборке объекта скрипта. */
void release(void *payload)
{
    delete static_cast<State *>(payload);
}


/* [GC:] EN: Prepare and pin a camera receiver backed by its own traced target table.
 * RU: Подготовить и закрепить экземпляр камеры с трассируемым списком получателей. */
FVM_Result create(FVM_Context *context, FVM_Object *base, const FVM_Value &name, FVM_Object **out)
{
    FVM_Object *camera = 0, *targets = 0;
    FVM_Result result = fvm_object_create(context, &camera);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &targets);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    camera->prototype = base;
    targets->properties["name"] = name;
    State *payload = new (std::nothrow) State(targets);
    if (!payload)
    {
        return FVM_OUT_OF_MEMORY;
    }
    camera->resource_kind = FVM_RESOURCE_AVM1_CAMERA;
    camera->resource_result = object(targets);
    camera->resource_result_valid = true;
    camera->resource = payload;
    camera->release_resource = release;
    result = fvm_gc_pin(context, camera);
    if (result == FVM_OK)
    {
        *out = camera;
    }
    return result;
}


/* [GC:] EN: Return the registered camera for its optional zero-based index.
 * RU: Вернуть зарегистрированную камеру по необязательному индексу с нуля. */
FVM_Result get(FVM_Context *context, FVM_Object *, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    *out = object(0);
    FVM_Value index = number(0);
    const FVM_Result result = count && args[0].type != FVM_VALUE_UNDEFINED ?
        fvm_exec_to_number(context, 1, args, &index) : FVM_OK;
    if (result == FVM_OK && index.number == 0)
    {
        *out = object(context->avm1_camera);
    }
    return result;
}


/* [GC:] EN: Return a fresh Array of names for the camera granted by this host.
 * RU: Вернуть новый Array с именем камеры, предоставленной хостом. */
FVM_Result names(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    State *camera = state(context, context->avm1_camera);
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, camera ? 1UL : 0UL, &array, true);
    if (result == FVM_OK && camera)
    {
        result = fvm_array_store_own(context, array, 0, camera->targets->properties.find("name")->second);
    }
    if (result == FVM_OK)
    {
        *out = object(array);
    }
    return result;
}


/* [GC:] EN: Report the capture dimensions of a live or previously muted camera.
 * RU: Вернуть размеры захвата действующей или выключенной камеры. */
template <bool horizontal>
FVM_Result extent(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (State *camera = state(context, self))
    {
        fvm_value_number(out, horizontal ? camera->width : camera->height);
    }
    return FVM_OK;
}


/* [GC:] EN: Read whether the source is waiting for frames or its host has muted it.
 * RU: Проверить, ждёт ли источник кадры или хост отключил его вывод. */
FVM_Result muted(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (State *camera = state(context, self))
    {
        fvm_value_boolean(out, camera->pixels.empty() ? 1 : 0);
    }
    return FVM_OK;
}


/* [GC:] EN: Read the immutable host label from the managed private table.
 * RU: Прочитать неизменяемое имя хоста из управляемой скрытой таблицы. */
FVM_Result name(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (State *camera = state(context, self))
    {
        *out = camera->targets->properties.find("name")->second;
    }
    return FVM_OK;
}


/* [GC:] EN: Report the single context camera's position in Camera.names.
 * RU: Вернуть положение единственной камеры контекста в Camera.names. */
FVM_Result index(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (state(context, self))
    {
        fvm_value_number(out, 0);
    }
    return FVM_OK;
}


#include "camera_mode.inc"
#include "camera_rate.inc"
#include "camera_motion_controls.inc"

const FVM_NativeFunction callbacks[] = { /* Stable append-only Camera class entries. */
    get, names, extent<true>, extent<false>, muted, name, index, set_mode, requested_fps, measured_fps,
    motion_property<int, &State::motion_level>, motion_property<int, &State::motion_timeout>,
    motion_property<double, &State::activity_level>, set_motion, set_cursor};


#include "camera_targets.inc"


/* [GC:] EN: Present the prepared picture and report a mute transition after publication.
 * RU: Показать подготовленный кадр и сообщить об изменении muted после публикации. */
FVM_Result show(FVM_Context *context, FVM_Object *camera, State &source, bool was_muted)
{
    const bool now_muted = source.pixels.empty();
    FVM_Result result = update_targets(context, camera, source, now_muted, false);
    if (result == FVM_OK && !now_muted)
    {
        result = fvm_net::present_live(context, camera, source.targets, source.width, source.height,
            fvm_net::camera_preview(camera));
    }
    return result == FVM_OK && now_muted != was_muted ?
        fvm_net::status(context, camera, now_muted ? "Camera.Muted" : "Camera.Unmuted", false) : result;
}


/* [GC:] EN: Clear and unpin a previously registered camera without breaking script references.
 * RU: Очистить и открепить прежнюю камеру, сохраняя ссылки из скрипта. */
FVM_Result revoke(FVM_Context *context, FVM_Object *camera)
{
    State *source = state(context, camera);
    if (!source)
    {
        return FVM_OK;
    }
    const bool was_muted = source->pixels.empty();
    const bool motion_changed = sample_motion(*source, 0, source->pixels);
    fvm_detail::vector<unsigned char>().swap(source->pixels);
    reset_rate(*source);
    fvm_net::reset_camera(camera);
    const FVM_Result result = update_targets(context, camera, *source, true, true);
    /* [GC:] The caller's native barrier retains the unpinned camera through event delivery. */
    fvm_gc_unpin(context, camera);
    const FVM_Result notified = result == FVM_OK && !was_muted ?
        fvm_net::status(context, camera, "Camera.Muted", false) : result;
    return notified == FVM_OK && motion_changed ? notify_motion(*camera, false) : notified;
}
}

namespace fvm_camera
{


/* [GC:] EN/RU: See camera.hpp. / См. camera.hpp. */
State::State(FVM_Object *attached) : targets(attached), width(0), height(0),
    bandwidth(FVM_CAMERA_DEFAULT_BANDWIDTH), quality(0), interval(FVM_CAMERA_DEFAULT_INTERVAL),
    loopback(false), cursor(false), cursor_pending(false), mode_pending(false), mode(),
    capture_count(0), capture_next(0), capture_receipt(0), capture_timestamped(false),
    motion_level(FVM_CAMERA_MOTION_DEFAULT), motion_timeout(FVM_CAMERA_MOTION_TIMEOUT),
    activity_level(-1), motion_at(0), motion_active(false),
    attachment_key(fvm_net::video_source_key), scene_key("scene_symbol"), video_key("video_packets"),
    paths_key("paths"), surface_key("swf_video_surface"), parent_key("parent"), detached_key("detached")
{
}


/* [GC:] EN/RU: See camera.hpp. / См. camera.hpp. */
State *state(FVM_Context *context, FVM_Object *camera)
{
    return camera && camera->owner == context && camera->resource_kind == FVM_RESOURCE_AVM1_CAMERA &&
        camera->release_resource == release ? static_cast<State *>(camera->resource) : 0;
}


/* [GC:] EN/RU: See camera.hpp. / См. camera.hpp. */
void prune(FVM_Context *context)
{
    FVM_Object *camera = context->avm1_camera;
    if (State *source = state(context, camera))
    {
        update_targets(context, camera, *source, false, false);
    }
}


/* [GC:] EN/RU: See camera.hpp. / См. camera.hpp. */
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
    const char *const fields[] = {"width", "height", "muted", "name", "index"};
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        instance->accessors[fields[i]].getter = callbacks[2 + i];
        instance->attributes[fields[i]] = flags;
    }
    instance->methods["setMode"].callback = set_mode;
    instance->attributes["setMode"] = FVM_PROPERTY_BUILTIN_FLAGS;
    instance->methods["setCursor"].callback = set_cursor;
    instance->attributes["setCursor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    instance->accessors["fps"].getter = requested_fps;
    instance->attributes["fps"] = flags;
    instance->accessors["currentFps"].getter = measured_fps;
    instance->attributes["currentFps"] = flags;
    instance->accessors["motionLevel"].getter = motion_property<int, &State::motion_level>;
    instance->accessors["motionTimeout"].getter = motion_property<int, &State::motion_timeout>;
    instance->accessors["activityLevel"].getter = motion_property<double, &State::activity_level>;
    instance->attributes["motionLevel"] = flags;
    instance->attributes["motionTimeout"] = flags;
    instance->attributes["activityLevel"] = flags;
    instance->methods["setMotionLevel"].callback = set_motion;
    instance->attributes["setMotionLevel"] = FVM_PROPERTY_BUILTIN_FLAGS;
    instance->properties["constructor"] = object(klass);
    instance->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    movieclip->properties[prototype_key] = object(instance);
    movieclip->attributes[prototype_key] = flags;
    globals["Camera"] = object(klass);
    return FVM_OK;
}


/* EN/RU: See camera.hpp. / См. camera.hpp. */
unsigned long callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(callbacks) / sizeof(callbacks[0]); ++i)
    {
        if (callbacks[i] == callback)
        {
            return callback_base + i;
        }
    }
    return 0;
}


/* EN/RU: See camera.hpp. / См. camera.hpp. */
FVM_NativeFunction callback_from_id(unsigned long id)
{
    return id >= callback_base && id - callback_base < sizeof(callbacks) / sizeof(callbacks[0]) ?
        callbacks[id - callback_base] : 0;
}
}


/* [GC:] EN/RU: See flashvm/avm1_camera.h. / См. flashvm/avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_set_camera_source(FVM_Context *context, const char *name)
{
    if (!available(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *next = 0;
        if (name)
        {
            const size_t count = std::strlen(name);
            if (!count || count > FVM_AVM1_CAMERA_NAME_MAX_BYTES ||
                fvm_utf8_validate(name, count, 0) != FVM_UTF8_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Object *base = prototype(context);
            if (!base)
            {
                return FVM_NOT_FOUND;
            }
            FVM_Value label;
            FVM_Result result = fvm_value_string_bytes(&label, name, count);
            result = fvm_native_result(context, result, &label);
            if (result == FVM_OK)
            {
                result = create(context, base, label, &next);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        FVM_Object *previous = context->avm1_camera;
        context->avm1_camera = next;
        return revoke(context, previous);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/avm1_camera.h. / См. flashvm/avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_camera_frame(FVM_Context *context, const FVM_MediaFrame *frame)
{
    if (!available(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *camera = context->avm1_camera;
    State *source = state(context, camera);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    fvm_detail::vector<unsigned char> pixels;
    try
    {
        FVM_NativeCallGuard guard(context);
        if (frame)
        {
            if (!fvm_media_frame_valid(frame, FVM_MEDIA_VIDEO) ||
                frame->width > FVM_VIDEO_MAX_EXTENT || frame->height > FVM_VIDEO_MAX_EXTENT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const size_t row = frame->width * FVM_MEDIA_RGBA_BYTES_PER_PIXEL;
            pixels.resize(row * frame->height);
            for (size_t y = 0; y < frame->height; ++y)
            {
                std::memcpy(pixels.begin() + y * row, frame->data + y * frame->stride, row);
            }
            record_rate(*source, *frame);
        }
        else
        {
            reset_rate(*source);
            fvm_net::reset_camera(camera);
        }
        const bool was_muted = source->pixels.empty();
        const bool motion_changed = sample_motion(*source, frame, pixels);
        if (frame)
        {
            source->width = frame->width;
            source->height = frame->height;
        }
        source->pixels.swap(pixels);
        if (frame)
        {
            const FVM_Result sent = fvm_net::publish_frame(context, camera);
            if (sent != FVM_OK)
            {
                return sent;
            }
        }
        FVM_Result shown = show(context, camera, *source, was_muted);
        if (shown == FVM_OK && motion_changed)
        {
            shown = notify_motion(*camera, source->motion_active);
        }
        return shown;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/avm1_camera.h. / См. flashvm/avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_camera_take_mode(FVM_Context *context, FVM_AVM1CameraMode *out)
{
    if (!available(context) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *camera = state(context, context->avm1_camera);
    if (!camera || !camera->mode_pending)
    {
        return FVM_NOT_FOUND;
    }
    *out = camera->mode;
    camera->mode_pending = false;
    reset_rate(*camera);
    return FVM_OK;
}


/* [GC:] EN/RU: See avm1_camera.h. / См. avm1_camera.h. */
extern "C" FVM_Result fvm_avm1_camera_take_cursor(FVM_Context *context, int *visible)
{
    if (!available(context) || !visible)
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *camera = state(context, context->avm1_camera);
    if (!camera || !camera->cursor_pending)
    {
        return FVM_NOT_FOUND;
    }
    *visible = camera->cursor;
    camera->cursor_pending = false;
    return FVM_OK;
}
