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
#include "modelio/stl.h"
#include "modelio/obj_triangulate.h"
#include "modelio/ply.h"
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


/* EN: Keep the ModelIO triangle list alive through the final upload.
 * RU: Удерживать список треугольников ModelIO при передаче в модель. */
struct TriangleOwner
{
    modelio_stl_triangle *data; /* Unique array / Единственный владелец. */


    /* EN/RU: Empty until decoded / До загрузки пусто. */
    TriangleOwner() : data(0)
    {
    }


    /* EN/RU: Free even after an exception / Освободить и при исключении. */
    ~TriangleOwner()
    {
        modelio_stl_free(data);
    }

  private:
    TriangleOwner(const TriangleOwner &);
    TriangleOwner &operator=(const TriangleOwner &);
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


/* EN: Return a checked GLB vertex position by index.
 * RU: Получить позицию вершины GLB по проверенному индексу. */
const float *position(const modelio_gltf_vertex *vertices, size_t index)
{
    return vertices[index].position;
}


/* EN: Read XYZ of the PLY vertex at index.
 * RU: Получить XYZ вершины PLY по индексу. */
const float *position(const modelio_ply_vertex *vertices, size_t index)
{
    return vertices[index].position;
}


/* EN: Borrow corner index from a triangle list without building an identity map.
 * RU: Заимствовать угол index из списка треугольников без массива индексов. */
const float *position(const modelio_stl_triangle *triangles, size_t index)
{
    return triangles[index/3].position[index%3];
}


/* EN: Group identical finite XYZ positions without changing corner order,
 * normals or colors. Use original order to choose a stable representative.
 * RU: Группировать совпадающие конечные XYZ без изменения порядка углов,
 * нормалей и цветов. Представитель выбирается в исходном порядке. */
struct PositionOrder
{
    const FvmPreviewVertex *vertices; /* Borrowed array / Заимствованный массив. */


    /* EN: Compare two checked corner IDs by position, then by ID.
     * RU: Сравнить два проверенных угла по позиции, затем по номеру. */
    bool operator()(uint16_t a, uint16_t b) const
    {
        for (size_t axis = 0; axis < 3; ++axis)
        {
            const float x = vertices[a].position[axis];
            const float y = vertices[b].position[axis];
            if (x != y)
            {
                return x < y;
            }
        }
        return a < b;
    }
};


/* EN: Index STL for projection only. Reuse first as sorting scratch and
 * compact in place. If budget cannot cover the worst case, retain the
 * original unindexed path. No tolerance or welding of nearby positions.
 * RU: Индексировать STL только для проекции. Сортировать и сжимать в first.
 * Если budget мал, оставить обычный путь без индексов. Не объединять
 * близкие точки по допуску. */
void index_stl(const fvm_detail::vector<FvmPreviewVertex> &vertices, size_t budget,
    fvm_detail::vector<uint16_t> &indices, fvm_detail::vector<uint16_t> &first)
{
    const size_t count = vertices.size();
    if (!take(budget,count,2U*sizeof(uint16_t)+sizeof(FvmPreviewProjected)))
    {
        return;
    }
    indices.resize(count);
    first.resize(count);
    for (size_t i = 0; i < count; ++i)
    {
        first[i] = static_cast<uint16_t>(i);
    }
    const PositionOrder less = {vertices.begin()};
    std::sort(first.begin(),first.end(),less);
    size_t unique = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const uint16_t corner = first[i];
        if (!unique || !std::equal(vertices[corner].position,vertices[corner].position+3,
            vertices[first[unique-1]].position))
        {
            first[unique++] = corner;
        }
        indices[corner] = static_cast<uint16_t>(unique-1);
    }
    first.resize(unique);
}


/* EN: Normalize referenced world positions with their bounding-box centre
 * and maximum radial distance. Use indices for GLB, direct corners for STL.
 * RU: Нормировать используемые мировые позиции по центру ограничивающего
 * параллелепипеда и максимальному радиусу. Индексы для GLB, углы для STL. */
template<class Vertex>
bool normalize(const Vertex *vertices, size_t count, const size_t *indices, size_t corners,
    FvmPreviewPoint *points)
{
    if (!corners)
    {
        return true;
    }
    if (!count || (indices && indices[0] >= count))
    {
        return false;
    }
    double lo[3], hi[3], centre[3];
    for (unsigned int j = 0; j < 3; ++j)
    {
        lo[j] = hi[j] = position(vertices,indices ? indices[0] : 0)[j];
    }
    for (size_t i = 0; i < corners; ++i)
    {
        const size_t index = indices ? indices[i] : i;
        if (index >= count)
        {
            return false;
        }
        for (unsigned int j = 0; j < 3; ++j)
        {
            const double n = position(vertices,index)[j];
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
    for (size_t i = 0; i < corners; ++i)
    {
        const size_t index = indices ? indices[i] : i;
        double squared = 0;
        for (unsigned int j = 0; j < 3; ++j)
        {
            const double n = position(vertices,index)[j]-centre[j];
            squared += n*n;
        }
        maximum = std::max(maximum,squared);
    }
    const double scale = maximum > 0 ? 1.0/std::sqrt(maximum) : 1.0;
    for (size_t i = 0; i < corners; ++i)
    {
        const size_t index = indices ? indices[i] : i;
        for (unsigned int j = 0; j < 3; ++j)
        {
            points[index].values[j] = (position(vertices,index)[j]-centre[j])*scale;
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
    if (!normalize(scene.vertices,points,scene.indices,corners,normalized.begin()))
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
            /* EN: Only the viewer asks for authored shading. ModelIO already
             * applied the inverse transpose and reflected winding.
             * RU: Только просмотрщик запрашивает авторское освещение.
             * ModelIO уже учёл обратную транспозицию и отражение обхода. */
            if (decoded.colors && range.has_normals)
            {
                for (size_t j = 0; j < 3; ++j)
                {
                    const float *n = scene.vertices[scene.indices[i+j]].normal;
                    if (n[0] || n[1] || n[2])
                    {
                        std::copy(n,n+3,vertices[i+j].normal);
                    }
                }
            }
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


/* [GC:] EN/RU: See model_preview_private.hpp. / См. model_preview_private.hpp. */
FVM_Result fvm_preview_import_stl(FVM_Context &context, FVM_BitmapState &bitmap,
    const void *data, size_t size, unsigned long rgb, size_t budget)
{
#ifdef FVM_MODEL_PREVIEW_MODELIO
    if (!data || size <= FVM_PREVIEW_STL_HEADER || (size-FVM_PREVIEW_STL_HEADER)%FVM_PREVIEW_STL_RECORD)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t count = (size-FVM_PREVIEW_STL_HEADER)/FVM_PREVIEW_STL_RECORD;
    if (count > FVM_PREVIEW_FACES)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t corners = 3U*count;
    if (!take(budget,count,sizeof(modelio_stl_triangle)) ||
        !take(budget,corners,sizeof(FvmPreviewPoint)) ||
        !take(budget,corners,sizeof(FvmPreviewVertex)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        TriangleOwner decoded;
        size_t actual = 0;
        const modelio_stl_status status = modelio_stl_decode(data,size,MODELIO_STL_BINARY,
            count,&decoded.data,&actual);
        if (status != MODELIO_STL_OK || actual != count)
        {
            if (status == MODELIO_STL_MEMORY)
            {
                return FVM_OUT_OF_MEMORY;
            }
            return status == MODELIO_STL_UNSUPPORTED ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        }
        fvm_detail::vector<FvmPreviewPoint> normalized(corners);
        if (!normalize(decoded.data,corners,0,corners,normalized.begin()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_detail::vector<FvmPreviewVertex> vertices(corners);
        for (size_t i = 0; i < corners; i += 3U)
        {
            const size_t face[3] = {i,i+1,i+2};
            fvm_preview_face(normalized.begin(),face,rgb,vertices.begin()+i);
            const float *normal = vertices[i].normal;
            if (!normal[0] && !normal[1] && !normal[2])
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        fvm_detail::vector<uint16_t> indices, first;
        index_stl(vertices,budget,indices,first);
        fvm_preview_commit_model(context,bitmap,vertices,indices,first);
        return FVM_OK;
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
    (void)rgb;
    (void)budget;
    return FVM_UNSUPPORTED;
#endif
}

#include "model_preview_ply.inc"
