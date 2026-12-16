/* Copyright (c) 2026 bhgv
 * [GC:] EN: Present AS3 Video through the same stream attachment and bitmap path as authored video.
 * RU: Показывать Video из AS3 через то же подключение потока и растровое состояние, что у авторского видео.
 */
#include "library_scene_values.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "core_members.hpp"
#include "graphics.hpp"
#include "loader_state.hpp"
#include "library_values.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/connection/net_stream.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/movieclip_video.hpp"
#include "../swf/video.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Read ordinary video dimensions or per-instance material options.
 * RU: Прочитать размеры видеокадра или параметры конкретного экземпляра. */
FVM_Result video_property(FVM_Object &data, FVM_Object &symbol, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "videoWidth") || core_name(name, "videoHeight"))
    {
        out = number(0);
        field(&data, core_name(name, "videoWidth") ? "swf_video_width" : "swf_video_height", out);
        return FVM_OK;
    }
    const bool smooth = core_name(name, "smoothing");
    if (smooth || core_name(name, "deblocking"))
    {
        const char *key = smooth ? "video_smoothing" : "video_deblocking";
        unsigned long value = 0;
        const unsigned int maximum = smooth ? 1U : FVM_VIDEO_DEBLOCKING_MAX;
        if (integer_field(&data, key, maximum, value) != FVM_OK)
        {
            integer_field(&symbol, key, maximum, value);
        }
        if (smooth)
        {
            fvm_value_boolean(&out, value != 0);
        }
        else
        {
            out = number(value);
        }
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN: Coerce both extents before applying Flash Player 9's paired defaults and bounds.
 * RU: Привести оба размера перед применением общих значений и пределов Flash Player 9. */
FVM_Result video_extents(FVM_Context *context, FVM_Value &width, FVM_Value &height)
{
    FVM_Result result = coerce(context, width, IntType);
    if (result == FVM_OK)
    {
        result = coerce(context, height, IntType);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (width.number >= 0 && height.number >= 0)
    {
        if (width.number == 0 || height.number == 0)
        {
            width = number(FVM_VIDEO_DEFAULT_WIDTH);
            height = number(FVM_VIDEO_DEFAULT_HEIGHT);
        }
        if (width.number <= FVM_VIDEO_MAX_EXTENT && height.number <= FVM_VIDEO_MAX_EXTENT)
        {
            return FVM_OK;
        }
    }
    return raise_error(context, NativeRangeError, "Invalid Video dimensions", FVM_AVM2_VIDEO_DIMENSION_RANGE);
}
}


/* [GC:] EN/RU: See library_scene_values.hpp. / См. library_scene_values.hpp. */
FVM_Result construct_video(Script &script, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script.context;
    if (count > 2)
    {
        return raise_error(context, NativeArgumentError, "Invalid Video constructor arity",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value width = count ? args[0] : number(FVM_VIDEO_DEFAULT_WIDTH);
    FVM_Value height = count > 1 ? args[1] : number(FVM_VIDEO_DEFAULT_HEIGHT);
    FVM_Result result = video_extents(context, width, height);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *clip = 0;
    result = fvm_movieclip_create_symbol(context, script.movie.library, 0, &clip);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope keep_clip(context, clip);
    FVM_Object *symbol = 0;
    result = fvm_object_create(context, &symbol);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope keep_symbol(context, symbol);
    FVM_Object *parts = 0, *packets = 0;
    result = fvm_object_create(context, &parts);
    if (result == FVM_OK)
    {
        symbol->properties["paths"] = object(parts);
        result = fvm_object_create(context, &packets);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    symbol->properties["video_packets"] = object(packets);
    symbol->properties["video_width"] = width;
    symbol->properties["video_height"] = height;
    symbol->properties["video_count"] = number(0);
    symbol->properties["video_codec"] = number(0);
    symbol->properties["video_deblocking"] = number(0);
    symbol->properties["video_smoothing"] = number(0);
    symbol->properties["xMin"] = number(0);
    symbol->properties["yMin"] = number(0);
    symbol->properties["xMax"] = width;
    symbol->properties["yMax"] = height;
    FVM_Object *data = clip->resource_result.object;
    data->properties["scene_symbol"] = object(symbol);
    data->properties["paths"] = object(parts);
    data->properties["static_art"] = number(1);
    data->properties["avm2_video_bounds"] = number(1);
    mark_display(clip, NativeVideo);
    out = object(clip);
    return FVM_OK;
}


/* [GC:] EN/RU: See library_scene_values.hpp. / См. library_scene_values.hpp. */
FVM_Result read_scene_value(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    FVM_Object *data = 0, *symbol = 0;
    if (id == NativeVideo && fvm_movieclip_video_state(receiver.object, data, symbol))
    {
        return video_property(*data, *symbol, name, out);
    }
    if (id == NativeStaticText && core_name(name, "text") && state(receiver.object, data) == FVM_OK &&
        private_object(data, "scene_symbol", symbol) == FVM_OK)
    {
        return field(symbol, "static_text", out);
    }
    if (id == NativeTextSnapshot && core_name(name, "charCount"))
    {
        out = load_slot(receiver.object, LibraryThird);
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See library_scene_values.hpp. / См. library_scene_values.hpp. */
FVM_Result write_scene_value(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Object *data = 0, *symbol = 0;
    if (id == NativeVideo && fvm_movieclip_video_state(receiver.object, data, symbol))
    {
        FVM_Context *context = data->owner;
        FVM_Value converted = value;
        if (core_name(name, "smoothing"))
        {
            const FVM_Result result = coerce(context, converted, BooleanType);
            return result == FVM_OK ? fvm_movieclip_smooth_video(context, data, converted.boolean != 0) : result;
        }
        if (core_name(name, "deblocking"))
        {
            const FVM_Result result = coerce(context, converted, IntType);
            if (result == FVM_OK)
            {
                if (converted.number < 0 || converted.number > FVM_VIDEO_DEBLOCKING_MAX)
                {
                    return raise_error(context, NativeArgumentError, "Invalid Video deblocking", 2008);
                }
                fvm_movieclip_deblock_video(receiver.object, data, static_cast<unsigned>(converted.number));
                data->properties["video_deblocking"] = converted;
            }
            return result;
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See library_scene_values.hpp. / См. library_scene_values.hpp. */
FVM_Result call_video(FVM_Object &video, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *data = 0, *symbol = 0;
    if (!fvm_movieclip_video_state(&video, data, symbol))
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_undefined(&out);
    if (core_name(name, "clear") && !count)
    {
        return fvm_movieclip_clear_video(video.owner, data, symbol);
    }
    const bool camera = core_name(name, "attachCamera");
    if (count == 1 && (camera || core_name(name, "attachNetStream")))
    {
        FVM_Value input = args[0];
        const FVM_Result result = coerce(video.owner, input, camera ? CameraType : NetStreamType);
        return result == FVM_OK ? fvm_net::attach(video.owner, &video, 1, &input, &out, 0) : result;
    }
    return FVM_NOT_FOUND;
}
}
