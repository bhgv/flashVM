/* Copyright (c) 2027 bhgv
 * [GC:] EN: Bridge trusted ModelIO scene output to the same retained BitmapData
 * model used by setModel3D. No guest code or pixel mutation during import.
 * RU: Перенести доверенную сцену ModelIO в модель BitmapData setModel3D
 * без кода гостя и изменения пикселей при импорте.
 */
#include "flashvm/model_preview.h"
#include "model_preview_private.hpp"
#include "../standard/bitmap_preview_model.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include <new>
#ifdef FVM_MODEL_PREVIEW_MODELIO
#include "modelio/gltf.h"
#include <algorithm>
#include <cfloat>
#include <cmath>

namespace
{
/* EN: Own decoded output until conversion ends, even on allocation failure.
 * RU: Владеть декодированным выходом до конца преобразования при любой ошибке. */
struct SceneOwner
{
    modelio_gltf_colored_scene scene; /* Owned or null / Владение либо null. */


    /* EN: Start without output. RU: Начать без выхода. */
    SceneOwner() : scene()
    {
    }


    /* EN: Free the output through the originating library.
     * RU: Освободить выход через исходную библиотеку. */
    ~SceneOwner()
    {
        modelio_gltf_colored_scene_free(&scene);
    }

  private:
    SceneOwner(const SceneOwner &); /* Unique ownership / Единственное владение. */
    SceneOwner &operator=(const SceneOwner &); /* No assignment / Без присваивания. */
};


/* EN: Debit count records of stride bytes from remaining, overflow-free.
 * On refusal leave remaining intact. RU: Учесть count записей по stride
 * байтов из remaining без переполнения; отказ не меняет остаток. */
bool take(size_t &remaining, size_t count, size_t stride)
{
    if (count > remaining/stride)
    {
        return false;
    }
    remaining -= count*stride;
    return true;
}


/* EN: Bound both the retained decoder output and worst-case candidate
 * arrays. The preceding parser peak is separately bounded by the same budget.
 * RU: Ограничить сохранённый результат декодирования и максимальные массивы
 * кандидата. Предыдущий пик парсера ограничен отдельно тем же бюджетом. */
bool fits(const modelio_gltf_scene_geometry &scene, size_t budget, bool colors)
{
    const size_t points = scene.vertex_count;
    const size_t corners = scene.index_count;
    const size_t unique = std::min(points, corners);
    return take(budget,1,sizeof(scene)) &&
        take(budget,points,sizeof(modelio_gltf_vertex)) &&
        take(budget,corners,sizeof(size_t)) &&
        take(budget,scene.range_count,sizeof(modelio_gltf_draw_range)) &&
        (!colors || take(budget,scene.range_count,sizeof(modelio_gltf_base_color))) &&
        take(budget,points,sizeof(FvmPreviewPoint)) &&
        take(budget,corners,sizeof(FvmPreviewVertex)) &&
        take(budget,points,sizeof(uint16_t)) &&
        take(budget,corners,sizeof(uint16_t)) &&
        take(budget,unique,sizeof(uint16_t)) &&
        take(budget,unique,sizeof(FvmPreviewProjected));
}


/* EN: Normalize referenced world positions with their bounding-box centre
 * and maximum radial distance. Empty input has no points to normalize.
 * RU: Нормировать используемые мировые позиции по центру ограничивающего
 * параллелепипеда и максимальному радиусу. У пустого входа точек нет. */
bool normalize(const modelio_gltf_scene_geometry &scene, FvmPreviewPoint *points)
{
    if (!scene.index_count)
    {
        return true;
    }
    if (scene.indices[0] >= scene.vertex_count)
    {
        return false;
    }
    double lo[3], hi[3], centre[3];
    for (unsigned int j = 0; j < 3; ++j)
    {
        lo[j] = hi[j] = scene.vertices[scene.indices[0]].position[j];
    }
    for (size_t i = 0; i < scene.index_count; ++i)
    {
        const size_t index = scene.indices[i];
        if (index >= scene.vertex_count)
        {
            return false;
        }
        for (unsigned int j = 0; j < 3; ++j)
        {
            const double n = scene.vertices[index].position[j];
            if (!(n >= -FLT_MAX && n <= FLT_MAX))
            {
                return false;
            }
            lo[j] = std::min(lo[j], n);
            hi[j] = std::max(hi[j], n);
        }
    }
    for (unsigned int j = 0; j < 3; ++j)
    {
        centre[j] = (lo[j]+hi[j])*0.5;
    }
    double maximum = 0;
    for (size_t i = 0; i < scene.index_count; ++i)
    {
        const size_t index = scene.indices[i];
        double squared = 0;
        for (unsigned int j = 0; j < 3; ++j)
        {
            const double n = scene.vertices[index].position[j]-centre[j];
            squared += n*n;
        }
        maximum = std::max(maximum,squared);
    }
    const double scale = maximum > 0 ? 1.0/std::sqrt(maximum) : 1.0;
    for (size_t i = 0; i < scene.index_count; ++i)
    {
        const size_t index = scene.indices[i];
        for (unsigned int j = 0; j < 3; ++j)
        {
            points[index].values[j] = (scene.vertices[index].position[j]-centre[j])*scale;
        }
    }
    return true;
}


/* EN: Convert one validated linear RGB factor to the preview's sRGB24.
 * RU: Перевести проверенный линейный RGB в sRGB24 просмотрщика. */
unsigned long srgb(const modelio_gltf_base_color &color)
{
    unsigned long rgb = 0;
    for (unsigned int i = 0; i < 3; ++i)
    {
        const double n = color.rgba[i];
        const double value = n <= 0.0031308 ? 12.92*n : 1.055*std::pow(n,1.0/2.4)-0.055;
        rgb = (rgb << 8) | static_cast<unsigned long>(value*255+0.5);
    }
    return rgb;
}


/* EN: Build checked expanded corners and compact point identities, then
 * publish via the same transactional path as setModel3D. All allocation
 * failures propagate to the enclosing protected C entry.
 * RU: Построить углы и компактные номера точек, затем опубликовать через
 * транзакционный путь setModel3D. Ошибки выделения передать входу C. */
FVM_Result convert(FVM_Context &context, FVM_BitmapState &bitmap,
    const modelio_gltf_colored_scene &decoded, unsigned long rgb, size_t budget)
{
    const modelio_gltf_scene_geometry &scene = *decoded.geometry;
    const size_t points = scene.vertex_count, corners = scene.index_count;
    if (points > FVM_PREVIEW_POINTS || corners > FVM_PREVIEW_FACES*3U || corners%3U)
    {
        return FVM_UNSUPPORTED;
    }
    if (!fits(scene,budget,decoded.colors != 0))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<FvmPreviewPoint> normalized(points);
    if (!normalize(scene,normalized.begin()))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<FvmPreviewVertex> vertices(corners);
    fvm_detail::vector<uint16_t> input_to_point(points), corner_points(corners), first_corners;
    first_corners.reserve(std::min(points,corners));
    for (size_t i = 0; i < points; ++i)
    {
        input_to_point[i] = UINT16_MAX;
    }
    for (size_t i = 0; i < corners; ++i)
    {
        uint16_t &point = input_to_point[scene.indices[i]];
        if (point == UINT16_MAX)
        {
            point = static_cast<uint16_t>(first_corners.size());
            first_corners.push_back(static_cast<uint16_t>(i));
        }
        corner_points[i] = point;
    }
    for (size_t r = 0; r < scene.range_count; ++r)
    {
        const modelio_gltf_draw_range &range = scene.ranges[r];
        const unsigned long face = decoded.colors && range.has_material ? srgb(decoded.colors[r]) : rgb;
        const size_t end = range.first_index+range.index_count;
        for (size_t i = range.first_index; i < end; i += 3U)
        {
            fvm_preview_face(normalized.begin(),scene.indices+i,face,vertices.begin()+i);
        }
    }
    fvm_preview_commit_model(context,bitmap,vertices,corner_points,first_corners);
    return FVM_OK;
}
}
#endif


/* [GC:] EN/RU: Contract/Договор — flashvm/model_preview.h. */
extern "C" FVM_Result fvm_bitmap_set_model_glb(FVM_Context *context, FVM_Object *object,
    const void *data, size_t size, size_t scene, unsigned long rgb, size_t max_bytes)
{
    if (!context || !object || object->owner != context || !data || !size ||
        !max_bytes || rgb > FVM_MODEL_PREVIEW_RGB_MAX || context->destroying ||
        context->gc_collecting || context->gc_releasing || context->swf_advancing ||
        context->swf_importing || context->avm2_running || context->avm2_loading || context->script_depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(object);
    if (!bitmap || bitmap->disposed || bitmap->deferred)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t limit = context->runtime->config.memory_limit_bytes;
    const size_t budget = limit && limit < max_bytes ? limit : max_bytes;
    FVM_NativeCallGuard guard(context);
    FVM_ObjectRootScope root(context, object);
    return fvm_preview_import_glb(*context,*bitmap,data,size,scene,rgb,budget,true);
}


/* [GC:] EN/RU: See model_preview_private.hpp. / См. model_preview_private.hpp. */
FVM_Result fvm_preview_import_glb(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, size_t scene, unsigned long rgb, size_t budget, bool allow_empty, bool colors)
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    try
    {
        SceneOwner decoded;
        const modelio_glb_status status = colors ?
            modelio_gltf_decode_scene_colors(data,size,scene,budget,&decoded.scene) :
            modelio_gltf_decode_scene_geometry(data,size,scene,budget,&decoded.scene.geometry);
        if (status != MODELIO_GLB_OK)
        {
            if (status == MODELIO_GLB_MEMORY || status == MODELIO_GLB_LIMIT)
            {
                return FVM_OUT_OF_MEMORY;
            }
            return status == MODELIO_GLB_UNSUPPORTED ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        }
        if (!allow_empty && !decoded.scene.geometry->index_count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return convert(context,bitmap,decoded.scene,rgb,budget);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
#else
    (void)context;
    (void)bitmap;
    (void)data;
    (void)size;
    (void)scene;
    (void)rgb;
    (void)budget;
    (void)allow_empty;
    (void)colors;
    return FVM_UNSUPPORTED;
#endif
}
