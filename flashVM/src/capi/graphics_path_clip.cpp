/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish a validated path through the native retained pen.
 * RU: Опубликовать проверенный путь через нативное сохраняемое перо.
 */
#include "flashvm/graphics_path.h"
#include "flashvm/graphics_mesh.h"
#include "flashvm/graphics_data.h"
#include "../avm2/graphics_data_value.hpp"
#include "../avm2/core_members.hpp"
#include "../avm2/matrix.hpp"
#include "../standard/bitmap_fill.hpp"
#include "../avm2/library_values.hpp"
#include "../avm2/loader_state.hpp"
#include "../avm2/vector_value.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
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
    if (gradient)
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

struct OwnedMesh
{
    FVM_GraphicsMesh *value;
    OwnedMesh() : value(0) {}
    ~OwnedMesh() { fvm_graphics_mesh_destroy(value); }
private:
    OwnedMesh(const OwnedMesh &);
    OwnedMesh &operator=(const OwnedMesh &);
};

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


/* [GC:] EN: Stage both outline and optional mesh before a single publication.
 * RU: Подготовить контур и необязательный mesh до единственной публикации. */
static FVM_Result append_path(FVM_Context *context, FVM_Object *clip,
    const FVM_Path *path, unsigned int winding, const FVM_GraphicsMesh *mesh,
    FVM_Object *staged_data = 0, FVM_Object *staged_paths = 0)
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


namespace
{
using namespace fvm_avm2;


/* EN: Charge every copied input, including records that ultimately draw nothing.
 * RU: Списать работу за каждый вход, включая записи, которые ничего не рисуют. */
FVM_Result charge_values(FVM_ExecutionWorkScope &work, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN: A batch bounds aggregate decoded work as well as each individual vector.
 * RU: Пакет ограничивает суммарный объём декодирования помимо каждого вектора. */
template<class T>
FVM_Result numeric_vector(FVM_Context *context, FVM_ExecutionWorkScope &work,
    const FVM_Value &value, Type type, size_t maximum, size_t &remaining,
    fvm_detail::vector<T> &out, bool nullable)
{
    if (value.type == FVM_VALUE_NULL && nullable)
    {
        return FVM_OK;
    }
    const VectorValue *vector = vector_value(context, value);
    if (!vector || vector->type != type || vector->elements.size() > maximum)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t count = vector->elements.size();
    if (count > remaining)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = charge_values(work, count);
    if (result != FVM_OK)
    {
        return result;
    }
    remaining -= count;
    out.resize(count);
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Value &element = vector->elements[i];
        if (element.type != FVM_VALUE_NUMBER ||
            (type == VectorIntType && (!(element.number >= -2147483648.0 &&
                element.number <= 2147483647.0) || std::floor(element.number) != element.number)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        out[i] = static_cast<T>(element.number);
    }
    return FVM_OK;
}


/* EN: Decode with the staged pen; do not touch a previously published path.
 * RU: Декодировать с временным пером, не менять ранее опубликованный путь. */
FVM_Result batch_path(FVM_Context *context, FVM_ExecutionWorkScope &work,
    FVM_Object &record, FVM_Object &data, FVM_Object &paths,
    size_t &remaining, unsigned int version)
{
    const FVM_Value winding = load_slot(&record, LibraryThird);
    if (!core_name(winding, "evenOdd") && !core_name(winding, "nonZero"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<long> commands;
    fvm_detail::vector<double> coordinates;
    FVM_Result result = numeric_vector(context, work, load_slot(&record, LibraryFirst),
        VectorIntType, FVM_GRAPHICS_PATH_MAX_COMMANDS, remaining, commands, true);
    if (result == FVM_OK)
    {
        result = numeric_vector(context, work, load_slot(&record, LibrarySecond),
            VectorNumberType, FVM_GRAPHICS_PATH_MAX_COORDINATES, remaining, coordinates, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value x, y;
    if (field(&data, "cx", x) != FVM_OK || field(&data, "cy", y) != FVM_OK ||
        x.type != FVM_VALUE_NUMBER || y.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnedPath path;
    result = fvm_graphics_path_build(commands.begin(), commands.size(),
        coordinates.begin(), coordinates.size(), x.number, y.number, version, &path.value);
    return result == FVM_OK ? append_path(context, 0, path.value,
        core_name(winding, "evenOdd") ? FVM_GRAPHICS_PATH_EVEN_ODD : FVM_GRAPHICS_PATH_NONZERO,
        0, &data, &paths) : result;
}


/* EN: Preserve the distinction between absent and explicitly empty mesh arrays.
 * RU: Сохранить различие между отсутствующим и явно пустым массивом mesh. */
FVM_Result batch_mesh(FVM_Context *context, FVM_ExecutionWorkScope &work,
    FVM_Object &record, FVM_Object &data, FVM_Object &paths,
    size_t &remaining, unsigned int version)
{
    const FVM_Value culling = load_slot(&record, LibraryFourth);
    unsigned int selected = FVM_GRAPHICS_MESH_CULL_NONE;
    if (core_name(culling, "positive"))
    {
        selected = FVM_GRAPHICS_MESH_CULL_POSITIVE;
    }
    else if (core_name(culling, "negative"))
    {
        selected = FVM_GRAPHICS_MESH_CULL_NEGATIVE;
    }
    else if (!core_name(culling, "none"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value vertices = load_slot(&record, LibraryFirst);
    const FVM_Value indices = load_slot(&record, LibrarySecond);
    const FVM_Value uvt = load_slot(&record, LibraryThird);
    if (vertices.type == FVM_VALUE_NULL)
    {
        return indices.type == FVM_VALUE_NULL && uvt.type == FVM_VALUE_NULL ?
            FVM_OK : FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<double> xy, texture;
    fvm_detail::vector<long> corners;
    FVM_Result result = numeric_vector(context, work, vertices, VectorNumberType,
        2 * FVM_GRAPHICS_MESH_MAX_VERTICES, remaining, xy, false);
    if (result == FVM_OK)
    {
        result = numeric_vector(context, work, indices, VectorIntType,
            3 * FVM_GRAPHICS_MESH_MAX_TRIANGLES, remaining, corners, true);
    }
    if (result == FVM_OK)
    {
        result = numeric_vector(context, work, uvt, VectorNumberType,
            3 * FVM_GRAPHICS_MESH_MAX_VERTICES, remaining, texture, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const long empty_index = 0;
    const double empty_uv = 0;
    OwnedMesh mesh;
    result = fvm_graphics_mesh_build(xy.begin(), xy.size(),
        indices.type == FVM_VALUE_NULL ? 0 : (corners.empty() ? &empty_index : corners.begin()), corners.size(),
        uvt.type == FVM_VALUE_NULL ? 0 : (texture.empty() ? &empty_uv : texture.begin()), texture.size(),
        selected, version, &mesh.value);
    if (result != FVM_OK)
    {
        return result;
    }
    OwnedPath outline;
    result = fvm_graphics_mesh_outline(mesh.value, &outline.value);
    return result == FVM_OK ? append_path(context, 0, outline.value,
        FVM_GRAPHICS_PATH_NONZERO, mesh.value, &data, &paths) : result;
}


/* EN: Select one of the admitted sealed records without invoking any getter.
 * RU: Выбрать одну из допущенных фиксированных записей без вызова геттеров. */
FVM_Result batch_record(FVM_Context *context, FVM_ExecutionWorkScope &work,
    const FVM_Value &entry, FVM_Object &data, FVM_Object &paths,
    size_t &remaining, unsigned int version)
{
    const GlobalNative id = library_value_id(context, entry);
    if (id == NativeGraphicsPath)
    {
        return batch_path(context, work, *entry.object, data, paths, remaining, version);
    }
    if (id == NativeGraphicsTrianglePath)
    {
        return batch_mesh(context, work, *entry.object, data, paths, remaining, version);
    }
    if (id == NativeGraphicsSolidFill)
    {
        const FVM_Value color = load_slot(entry.object, LibraryFirst);
        const FVM_Value alpha = load_slot(entry.object, LibrarySecond);
        if (color.type != FVM_VALUE_NUMBER || alpha.type != FVM_VALUE_NUMBER ||
            !(color.number >= 0 && color.number <= 4294967295.0))
        {
            return FVM_INVALID_ARGUMENT;
        }
        set_solid_fill(data, static_cast<unsigned long>(color.number) & 0xffffffUL,
            alpha.number == alpha.number ? alpha.number * 100.0 : 0);
        return FVM_OK;
    }
    if (id == NativeGraphicsBitmapFill)
    {
        // EN: Snapshot matrix coefficients, but retain the live bitmap source.
        // RU: Копировать коэффициенты матрицы, удерживая живой bitmap.
        const FVM_Value image = load_slot(entry.object, LibraryFirst);
        const FVM_Value matrix = load_slot(entry.object, LibrarySecond);
        const FVM_Value repeat = load_slot(entry.object, LibraryThird);
        const FVM_Value smooth = load_slot(entry.object, LibraryFourth);
        if ((image.type != FVM_VALUE_NULL && image.type != FVM_VALUE_OBJECT) ||
            repeat.type != FVM_VALUE_BOOLEAN || smooth.type != FVM_VALUE_BOOLEAN)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Affine transform = {1, 0, 0, 1, 0, 0};
        if (matrix.type != FVM_VALUE_NULL)
        {
            const FVM_Object *value = matrix_value(context, matrix);
            if (!value)
            {
                return FVM_INVALID_ARGUMENT;
            }
            transform = matrix_snapshot(*value);
        }
        return fvm_movieclip_bitmap_style(context, &data,
            image.type == FVM_VALUE_OBJECT ? image.object : 0,
            transform, repeat.boolean != 0, smooth.boolean != 0);
    }
    if (id == NativeGraphicsEndFill)
    {
        end_current_fill(data);
        return FVM_OK;
    }
    return FVM_INVALID_ARGUMENT;
}
}


/* [GC:] EN/RU: See graphics_data.h. / См. graphics_data.h. */
extern "C" FVM_Result fvm_graphics_clip_draw_data(FVM_Context *context, FVM_Object *clip,
    FVM_Object *records, unsigned int swf_version)
try
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (swf_version < 10)
    {
        return FVM_UNSUPPORTED;
    }

    FVM_NativeCallGuard guard(context);
    const VectorValue *vector = vector_value(context, object(records));
    FVM_Object *data = 0, *paths = 0;
    FVM_Result result = retained(context, clip, data, paths);
    if (result != FVM_OK || !vector || vector->type != VectorGraphicsDataType ||
        vector->elements.size() > FVM_GRAPHICS_DATA_MAX_RECORDS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (vector->elements.empty())
    {
        return FVM_OK;
    }

    /* EN: Prepare a private copy of state and path slots, not existing parts.
     * RU: Подготовить закрытую копию состояния и слотов путей, не старых частей. */
    FVM_ExecutionWorkScope work(context);
    size_t remaining = FVM_GRAPHICS_DATA_MAX_VALUES;
    result = charge_values(work, data->properties.size() + paths->indexed.size());
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *staged_data = 0, *staged_paths = 0;
    result = fvm_object_create(context, &staged_data);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &staged_paths);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope data_root(context, staged_data);
    FVM_ObjectRootScope paths_root(context, staged_paths);
    staged_data->properties = data->properties;
    staged_paths->indexed = paths->indexed;
    staged_data->properties["paths"] = object(staged_paths);

    for (size_t i = 0; i < vector->elements.size(); ++i)
    {
        result = work.step();
        if (result == FVM_OK)
        {
            result = batch_record(context, work, vector->elements[i],
                *staged_data, *staged_paths, remaining, swf_version);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }

    /* EN: Both original managed identities survive; nothing allocates after
     * replacing the existing paths field and swapping the prepared maps.
     * RU: Обе исходные управляемые идентичности сохраняются; после замены
     * существующего поля paths и обмена подготовленных таблиц выделений нет. */
    staged_data->properties.find("paths")->second = object(paths);
    paths->indexed.swap(staged_paths->indexed);
    data->properties.swap(staged_data->properties);
    staged_paths->indexed.clear();
    staged_data->properties.clear();
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
