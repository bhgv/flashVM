/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode typed graphics data into private drawing state, then publish.
 * RU: Декодировать типизированные graphics data во временное состояние и публиковать.
 */
#include "flashvm/graphics_data.h"
#include "graphics_retained.hpp"
#include "graphics_gradient_data.hpp"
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

using namespace fvm_movieclip_storage;
using namespace fvm_graphics_retained;
using namespace fvm_avm2;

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
    if (id == NativeGraphicsGradientFill)
    {
        return fvm_graphics_batch_gradient(context, work, *entry.object, data, remaining, false);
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
