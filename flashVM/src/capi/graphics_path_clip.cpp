/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish a validated path through the native retained pen.
 * RU: Опубликовать проверенный путь через нативное сохраняемое перо.
 */
#include "graphics_retained.hpp"
#include "../standard/shader_paint.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_path_hull.hpp"
#include <new>

using namespace fvm_movieclip_storage;
using namespace fvm_graphics_retained;

/* [GC:] EN: Validate all borrowed edges before staging managed objects.
 * RU: Проверить все заимствованные ссылки до создания объектов. */
FVM_Result fvm_graphics_retained::retained(FVM_Context *context, FVM_Object *clip, FVM_Object *&data, FVM_Object *&paths)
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


namespace
{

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

/* [GC:] EN: Store an immutable flattened mesh beside its measurable outline.
 * RU: Сохранить неизменный развёрнутый mesh рядом с измеряемым контуром. */
FVM_Result store_mesh(FVM_Context *context, FVM_Object &part, const FVM_GraphicsMesh &mesh)
{
    const size_t count = fvm_graphics_mesh_count(&mesh);
    if (!count)
    {
        return FVM_OK;
    }
    FVM_GraphicsMeshTriangle first;
    FVM_Result result = fvm_graphics_mesh_get(&mesh, 0, &first);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool bitmap = part.properties.find("bitmap") != part.properties.end();
    const bool gradient = part.properties.find("gradient") != part.properties.end();
    FVM_Value fill;
    if (field(&part, "fill", fill) != FVM_OK || fill.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Without UVT, normal bitmap/gradient path rules apply. Explicit
     * gradient UV coordinates are not implemented at this boundary.
     * RU: Без UVT действуют обычные правила bitmap/gradient. Явные UV
     * градиента на этой границе пока не реализованы. */
    if (!fill.number || ((bitmap || gradient) && !first.uv_components))
    {
        return FVM_OK;
    }
    FVM_Object *paint = 0;
    if (gradient || (bitmap && private_object(&part, "bitmap", paint) == FVM_OK &&
        fvm_shader_paint_record(paint)))
    {
        return FVM_UNSUPPORTED;
    }
    if (count > FVM_GRAPHICS_MESH_MAX_VERTICES / 3U)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Object *storage = 0;
    result = fvm_object_create(context, &storage);
    if (result != FVM_OK)
    {
        return result;
    }
    storage->properties["components"] = number(first.uv_components);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_GraphicsMeshTriangle triangle;
        result = fvm_graphics_mesh_get(&mesh, i, &triangle);
        if (result != FVM_OK || triangle.uv_components != first.uv_components)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (unsigned int j = 0; j < 3; ++j)
        {
            const FVM_GraphicsMeshVertex &v = triangle.vertices[j];
            const unsigned long slot = static_cast<unsigned long>((i * 3 + j) * 5);
            storage->indexed[slot] = number(v.x);
            storage->indexed[slot + 1] = number(v.y);
            storage->indexed[slot + 2] = number(v.u);
            storage->indexed[slot + 3] = number(v.v);
            storage->indexed[slot + 4] = number(v.t);
        }
    }
    part.properties["mesh"] = object(storage);
    return FVM_OK;
}

}


/* [GC:] EN: Stage both outline and optional mesh before a single publication.
 * RU: Подготовить контур и необязательный mesh до единственной публикации. */
FVM_Result fvm_graphics_retained::append_path(FVM_Context *context, FVM_Object *clip,
    const FVM_Path *path, unsigned int winding, const FVM_GraphicsMesh *mesh,
    FVM_Object *staged_data, FVM_Object *staged_paths)
try
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !path || winding > FVM_GRAPHICS_PATH_EVEN_ODD)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    FVM_Object *data = staged_data, *paths = staged_paths;
    FVM_Result result = data && paths ? FVM_OK : retained(context, clip, data, paths);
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
    if (mesh)
    {
        result = store_mesh(context, *part, *mesh);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    part->properties["commands"] = object(commands);
    part->properties["even_odd"] = number(winding);
    double current_x = x->second.number, current_y = y->second.number;
    double start_x = current_x, start_y = current_y;
    fvm_movieclip_path::Hull hull;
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
        hull.add(command);
    }
    fvm_movieclip_path::keep_hull(*commands, hull);
    /* [GC:] EN: Publication is the last allocation; final assignments
     * cannot allocate. RU: Публикация — последнее выделение; оставшиеся
     * присваивания память не выделяют. */
    paths->indexed[static_cast<unsigned long>(paths->indexed.size())] = object(part);
    if (mesh)
    {
        /* EN: Later strokes must form a new paint, not append to a mesh.
         * RU: Последующие линии должны создать новый paint, не дополнять mesh. */
        active->second = object(0);
    }
    else
    {
        active->second = object(part);
        x->second = number(current_x);
        y->second = number(current_y);
    }
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}



/* [GC:] EN/RU: See graphics_path.h. / См. graphics_path.h. */
extern "C" FVM_Result fvm_graphics_clip_append_path(FVM_Context *context, FVM_Object *clip,
    const FVM_Path *path, unsigned int winding)
{
    return append_path(context, clip, path, winding, 0);
}


/* [GC:] EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_clip_append_mesh(FVM_Context *context, FVM_Object *clip,
    const FVM_GraphicsMesh *mesh)
{
    if (!mesh)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnedPath outline;
    const FVM_Result result = fvm_graphics_mesh_outline(mesh, &outline.value);
    return result == FVM_OK ? append_path(context, clip, outline.value, FVM_GRAPHICS_PATH_NONZERO, mesh) : result;
}


/* [GC:] EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_clip_draw_triangles(FVM_Context *context, FVM_Object *clip,
    const double *vertices, size_t coordinate_count, const long *indices, size_t index_count,
    const double *uvt, size_t uvt_count, unsigned int culling, unsigned int swf_version)
{
    OwnedMesh mesh;
    const FVM_Result result = fvm_graphics_mesh_build(vertices, coordinate_count,
        indices, index_count, uvt, uvt_count, culling, swf_version, &mesh.value);
    return result == FVM_OK ? fvm_graphics_clip_append_mesh(context, clip, mesh.value) : result;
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
