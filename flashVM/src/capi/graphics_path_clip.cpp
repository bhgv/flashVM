/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish a validated path through the native retained pen.
 * RU: Опубликовать проверенный путь через нативное сохраняемое перо.
 */
#include "flashvm/graphics_path.h"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_storage.hpp"
#include <new>

namespace
{
using namespace fvm_movieclip_storage;

/* [GC:] EN: Validate all borrowed edges before staging managed objects.
 * RU: Проверить все заимствованные ссылки до создания объектов. */
FVM_Result retained(FVM_Context *context, FVM_Object *clip, FVM_Object *&data, FVM_Object *&paths)
{
    if (!context || !clip || clip->owner != context ||
        state(clip, data) != FVM_OK || data->owner != context ||
        private_object(data, "paths", paths) != FVM_OK || paths->owner != context ||
        paths->indexed.size() > FVM_MOVIECLIP_MAX_DRAW_PATHS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* [GC:] EN: Copy current paint and line selectors to an unpublished path.
 * RU: Копировать текущие стили в ещё не опубликованный путь. */
FVM_Result paint(FVM_Object &data, FVM_Object &part)
{
    const char *required[] = {"fill", "rgb", "alpha", "stroke", "width", "lineRgb", "lineAlpha"};
    for (size_t i = 0; i < sizeof(required) / sizeof(*required); ++i)
    {
        FVM_Value value;
        if (field(&data, required[i], value) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        part.properties[required[i]] = value;
    }
    const char *optional[] = {"gradient", "bitmap", "lineGradient", "lineBitmap",
        "lineCap", "lineJoin", "lineMiterLimit", "lineScaleMode", "linePixelHinting"};
    for (size_t i = 0; i < sizeof(optional) / sizeof(*optional); ++i)
    {
        Properties::const_iterator value = data.properties.find(optional[i]);
        if (value != data.properties.end())
        {
            part.properties[optional[i]] = value->second;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Copy a path command to the retained layout.
 * RU: Скопировать команду в сохраняемую разметку. */
FVM_Result command_object(FVM_Context *context, const FVM_PathCommand &command, FVM_Object *&out)
{
    FVM_Result result = fvm_object_create(context, &out);
    if (result != FVM_OK)
    {
        return result;
    }
    const char *const x[] = {"x0", "x1", "x2"}, *const y[] = {"y0", "y1", "y2"};
    const unsigned int count = command.verb == FVM_PATH_CUBIC ? 3 :
        command.verb == FVM_PATH_QUADRATIC ? 2 : 1;
    out->properties["verb"] = number(command.verb);
    for (unsigned int i = 0; i < count; ++i)
    {
        out->properties[x[i]] = number(command.x[i]);
        out->properties[y[i]] = number(command.y[i]);
    }
    return FVM_OK;
}

struct OwnedPath
{
    FVM_Path *value;
    OwnedPath() : value(0) {}
    ~OwnedPath() { fvm_path_destroy(value); }
private:
    OwnedPath(const OwnedPath &);
    OwnedPath &operator=(const OwnedPath &);
};
}


/* [GC:] EN/RU: See graphics_path.h. / См. graphics_path.h. */
extern "C" FVM_Result fvm_graphics_clip_append_path(FVM_Context *context, FVM_Object *clip,
                                                     const FVM_Path *path, unsigned int winding)
try
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !path || winding > FVM_GRAPHICS_PATH_EVEN_ODD)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    FVM_Object *data = 0, *paths = 0;
    FVM_Result result = retained(context, clip, data, paths);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t count = fvm_path_count(path);
    if (!count)
    {
        return FVM_OK;
    }
    if (count > FVM_MOVIECLIP_MAX_DRAW_COMMANDS ||
        paths->indexed.size() >= FVM_MOVIECLIP_MAX_DRAW_PATHS)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Properties::iterator active = data->properties.find("active"), x = data->properties.find("cx"),
        y = data->properties.find("cy");
    if (active == data->properties.end() || x == data->properties.end() ||
        y == data->properties.end() || x->second.type != FVM_VALUE_NUMBER || y->second.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *part = 0, *commands = 0;
    result = fvm_object_create(context, &part);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &commands);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    result = paint(*data, *part);
    if (result != FVM_OK)
    {
        return result;
    }
    part->properties["commands"] = object(commands);
    part->properties["even_odd"] = number(winding);
    double current_x = x->second.number, current_y = y->second.number;
    double start_x = current_x, start_y = current_y;
    for (size_t i = 0; i < count; ++i)
    {
        FVM_PathCommand command;
        result = fvm_path_get(path, i, &command);
        if (result != FVM_OK || (!i && command.verb != FVM_PATH_MOVE))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned int end = command.verb == FVM_PATH_CUBIC ? 2 :
            command.verb == FVM_PATH_QUADRATIC ? 1 : 0;
        if (command.verb == FVM_PATH_CLOSE)
        {
            command.x[0] = start_x;
            command.y[0] = start_y;
        }
        current_x = command.x[end];
        current_y = command.y[end];
        if (command.verb == FVM_PATH_MOVE)
        {
            start_x = current_x;
            start_y = current_y;
        }
        FVM_Object *stored = 0;
        result = command_object(context, command, stored);
        if (result != FVM_OK)
        {
            return result;
        }
        commands->indexed[static_cast<unsigned long>(i)] = object(stored);
    }
    /* [GC:] EN: Publication is the last allocation; final assignments
     * cannot allocate. RU: Публикация — последнее выделение; оставшиеся
     * присваивания память не выделяют. */
    paths->indexed[static_cast<unsigned long>(paths->indexed.size())] = object(part);
    active->second = object(part);
    x->second = number(current_x);
    y->second = number(current_y);
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}


/* [GC:] EN/RU: See graphics_path.h. / См. graphics_path.h. */
extern "C" FVM_Result fvm_graphics_clip_draw_path(FVM_Context *context, FVM_Object *clip,
                                                   const long *commands, size_t command_count,
                                                   const double *coordinates, size_t coordinate_count,
                                                   unsigned int winding, unsigned int swf_version)
try
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        winding > FVM_GRAPHICS_PATH_EVEN_ODD)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    FVM_Object *data = 0, *paths = 0;
    FVM_Result result = retained(context, clip, data, paths);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value x, y;
    if (field(data, "cx", x) != FVM_OK || field(data, "cy", y) != FVM_OK ||
        x.type != FVM_VALUE_NUMBER || y.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnedPath path;
    result = fvm_graphics_path_build(commands, command_count, coordinates, coordinate_count,
        x.number, y.number, swf_version, &path.value);
    return result == FVM_OK ? fvm_graphics_clip_append_path(context, clip, path.value, winding) : result;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
