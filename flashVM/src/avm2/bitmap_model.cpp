/* Copyright (c) 2026 bhgv
 * EN: Retain a checked model in BitmapData and render it with a camera
 * without AS projection, per-face lighting or geometry repacking on GPU.
 * RU: Сохранить проверенную модель в BitmapData и вывести её камерой без
 * проекции, освещения граней и пересборки геометрии в AS при работе GPU.
 */
#include "bitmap.hpp"
#include "data_literals.hpp"
#include "../standard/bitmap_rig.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "bitmap_model_render.hpp"
#include "bitmap_model_wire.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "array_instance.hpp"
#include "byte_array.hpp"
#include "bitmap_mesh_private.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/bitmap_preview_model.hpp"
#include "../capi/graphics_acceleration.h"
#include "../capi/preview_skin_bounds.hpp"
#include "../capi/model_texture_host.h"
#include "flashvm/graphics_target.h"
#include "flashvm/stage3d_renderer.h"
#include <algorithm>
#include <cmath>
#include <cfloat>
#include <climits>

namespace fvm_avm2
{
namespace
{
/* EN: Only plain owner Arrays are accepted; no authored getter dispatch.
 * RU: Принимать только обычные Array владельца без пользовательских getter. */
bool plain_array(FVM_Context *context, const FVM_Value &value)
{
    return array_receiver(context, value) && !array_instance_fields(value.object);
}


using fvm_preview::dot;
using fvm_preview::project;
using fvm_preview::samples;


/* EN: Mirror the two-sided vertex shader before perspective interpolation.
 * RU: Повторить двустороннее освещение вершин до перспективной интерполяции. */
unsigned long shade(const FvmPreviewCamera &camera, const FvmPreviewVertex &corner)
{
    const double light = std::min(1.0, 0.53 + 0.47 * std::fabs(
        -2.0*dot(camera.rows[0], corner.normal) + 3.0*dot(camera.rows[1], corner.normal) +
        4.0*dot(camera.rows[2], corner.normal)) / std::sqrt(29.0));
    unsigned long rgb = 0;
    for (unsigned int j = 0; j < 3; ++j)
    {
        rgb = rgb*256UL + static_cast<unsigned long>(std::floor(corner.color[j]*light));
    }
    return rgb;
}


/* EN: Pack projected native triangles for the existing reference renderer.
 * With projected, admission filled this camera's scratch earlier in the
 * same call. Keep color and lighting per face and charge the original work.
 * RU: Упаковать треугольники для эталонного рендерера. При projected проверка
 * уже заполнила буфер для этой камеры в том же вызове. Сохранить освещение
 * и цвет каждой грани и исходную стоимость работы. */
FVM_Result reference(FVM_Stage3DHostState &host, FVM_BitmapState &bitmap,
    const FvmPreviewCamera &camera, FVM_ExecutionWorkScope &work, bool projected)
{
    const size_t count = bitmap.preview_vertices.size();
    const bool indexed = !bitmap.preview_projection.empty();
    if (indexed && !projected)
    {
        fvm_preview::project_indexed(camera,bitmap.preview_vertices.begin(),
            bitmap.preview_first_corners.begin(),bitmap.preview_projection.size(),bitmap.preview_projection.begin());
    }
    fvm_detail::vector<unsigned char> packed(count * FVM_MESH_STRIDE);
    for (size_t i = 0; i < count; i += 3)
    {
        double row[FVM_MESH_FIELDS];
        const FvmPreviewVertex &corner = bitmap.preview_vertices[i];
        unsigned long colors[3];
        colors[0] = shade(camera,corner);
        for (unsigned int j = 0; j < 3; ++j)
        {
            if (indexed)
            {
                const double *point = bitmap.preview_projection[bitmap.preview_corner_points[i+j]].values;
                std::copy(point,point+3,row+j*3U);
            }
            else
            {
                project(camera, bitmap.preview_vertices[i+j], row+j*3U);
            }
            const FvmPreviewVertex &v = bitmap.preview_vertices[i+j];
            if (j)
            {
                colors[j] = std::equal(corner.normal,corner.normal+3,v.normal) &&
                    std::equal(corner.color,corner.color+3,v.color) ? colors[0] : shade(camera,v);
            }
        }
        row[9] = colors[0];
        const bool varying = colors[0] != colors[1] || colors[0] != colors[2];
        if (!mesh_detail::triangle(row, bitmap.width, bitmap.height,
                packed.begin()+i*FVM_MESH_STRIDE, varying ? colors : 0))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_Result result = mesh_detail::prepare(host, bitmap.width, bitmap.height, true);
    if (result == FVM_OK)
    {
        result = mesh_detail::submit(host.mesh, work, count, packed.begin());
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_device_copy_render_target(host.mesh, bitmap.pixels.begin(), bitmap.width,
            bitmap.height, static_cast<size_t>(bitmap.width)*4U, bitmap.pixels.size(), bitmap.transparent ? 0 : 1);
    }
    return result;
}
}


#include "bitmap_skin_bounds.inc"
#include "bitmap_skin.inc"
#include "bitmap_rig.inc"


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::set_model(FVM_Object &target, const FVM_Value *values, FVM_Value &out, unsigned int arrays)
{
    fvm_value_boolean(&out, false);
    Script &script = frame_.script_;
    const bool skin = arrays == FVM_SKIN_INPUTS;
    const bool update = arrays == FVM_SKIN_UPDATE;
    unsigned long lengths[FVM_SKIN_INPUTS] = {};
    for (unsigned int i = 0; i < arrays; ++i)
    {
        if (!plain_array(script.context, values[i]))
        {
            return FVM_OK;
        }
        unsigned long &length = lengths[update ? 3 : i];
        const FVM_Result result = frame_.array_scan_length(values[i], length);
        /* EN: Reject sparse outer arrays before allocating from a guest length.
         * RU: Проверить заполнение внешних массивов до выделения памяти по длине из AS. */
        if (result == FVM_OK && length > values[i].object->indexed.size())
        {
            return FVM_OK;
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (lengths[0] > FVM_PREVIEW_POINTS || lengths[1] > FVM_PREVIEW_FACES ||
        ((lengths[0] == 0) != (lengths[1] == 0)))
    {
        return FVM_OK;
    }
    if ((skin && (!lengths[0] || lengths[2] != lengths[0])) ||
        ((skin || update) && (!lengths[3] || lengths[3] > FVM_SKIN_BONES)))
    {
        return FVM_OK;
    }
    fvm_detail::vector<SkinTransform> palette(lengths[3]);
    for (unsigned long i = 0; i < lengths[3]; ++i)
    {
        unsigned long length;
        const FVM_Result result = model_row(values[update ? 0 : 3], i, palette[i].v, FVM_SKIN_FIELDS, length);
        if (result != FVM_OK || length != FVM_SKIN_FIELDS)
        {
            return result;
        }
    }
    if (update)
    {
        return apply_pose(target, palette, script.work, out);
    }
    if (lengths[0] > static_cast<size_t>(-1) / sizeof(FvmSkinPoint) ||
        lengths[1] > static_cast<size_t>(-1) / (3U * sizeof(FvmPreviewVertex)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FvmBitmapSkin source;
    if (skin)
    {
        source.bones = palette.size();
        source.points.resize(lengths[0]);
        source.faces.resize(lengths[1]);
    }
    fvm_detail::vector<FvmPreviewPoint> points(lengths[0]);
    fvm_detail::vector<FvmPreviewVertex> vertices(lengths[1]*3U);
    fvm_detail::vector<uint32_t> input_to_point(lengths[0]);
    fvm_detail::vector<uint32_t> corner_points(vertices.size());
    fvm_detail::vector<uint32_t> first_corners;
    for (size_t i = 0; i < input_to_point.size(); ++i)
    {
        input_to_point[i] = FVM_PREVIEW_EMPTY_POINT;
    }
    for (unsigned int stream = 0; stream < 2; ++stream)
    {
        for (unsigned long i = 0; i < lengths[stream]; ++i)
        {
            double fields[4];
            unsigned long length;
            const unsigned long count = stream ? 4U : 3U;
            FVM_Result result = model_row(values[stream], i, fields, count, length);
            if (result != FVM_OK || length != count)
            {
                return result;
            }
            if (!stream)
            {
                if (skin)
                {
                    FvmSkinPoint &p = source.points[i];
                    std::copy(fields, fields+3, p.rest);
                    result = model_row(values[2], i, p.links, FVM_SKIN_LINK_FIELDS, p.length);
                    if (result != FVM_OK || !fvm_skin_point(fields, p.links, p.length, palette))
                    {
                        return result;
                    }
                }
                const double squared = fields[0]*fields[0]+fields[1]*fields[1]+fields[2]*fields[2];
                if (!(squared <= FVM_PREVIEW_RADIUS*FVM_PREVIEW_RADIUS))
                {
                    return FVM_OK;
                }
                for (unsigned int j = 0; j < 3; ++j)
                {
                    points[i].values[j] = fields[j];
                }
            }
            else
            {
                size_t indices[3];
                for (unsigned int j = 0; j < 3; ++j)
                {
                    if (!(fields[j] >= 0 && fields[j] < lengths[0] && std::floor(fields[j]) == fields[j]))
                    {
                        return FVM_OK;
                    }
                    indices[j] = static_cast<size_t>(fields[j]);
                    uint32_t &point = input_to_point[indices[j]];
                    const size_t corner = i*3U+j;
                    if (point == FVM_PREVIEW_EMPTY_POINT)
                    {
                        point = static_cast<uint32_t>(first_corners.size());
                        first_corners.push_back(static_cast<uint32_t>(corner));
                    }
                    corner_points[corner] = point;
                }
                if (!(fields[3] >= 0 && fields[3] <= 16777215.0 && std::floor(fields[3]) == fields[3]))
                {
                    return FVM_OK;
                }
                const unsigned long rgb = static_cast<unsigned long>(fields[3]);
                if (skin)
                {
                    std::copy(indices, indices+3, source.faces[i].indices);
                    source.faces[i].rgb = rgb;
                }
                fvm_preview_face(points.begin(), indices, rgb, vertices.begin()+i*3U);
            }
        }
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred)
    {
        return FVM_OK;
    }
    if (skin)
    {
        skin_batches(source,first_corners.size());
        source.revision = target.owner->stage3d_host.next_preview_revision();
    }
    fvm_preview_commit_model(*target.owner, *bitmap, vertices, corner_points, first_corners);
    bitmap->skin.swap(source);
    fvm_value_boolean(&out, true);
    return FVM_OK;
}


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::draw_model(FVM_Object &target, const FVM_Value &array, bool wire, FVM_Value &out,
    bool cpu_wire, bool present)
{
    fvm_value_number(&out, 0);
    Script &script = frame_.script_;
    unsigned long length;
    if (!plain_array(script.context, array))
    {
        return FVM_OK;
    }
    FVM_Result result = frame_.array_scan_length(array, length);
    if (result != FVM_OK || length != 5)
    {
        return result;
    }
    double v[5];
    for (unsigned int i = 0; i < 5; ++i)
    {
        FVM_Value value;
        result = frame_.array_scan_element(array, i, value);
        if (result != FVM_OK || value.type != FVM_VALUE_NUMBER)
        {
            return result == FVM_NOT_FOUND ? FVM_OK : result;
        }
        v[i] = value.number;
    }
    FvmPreviewCamera camera;
    if (!fvm_preview::make_camera(v, camera))
    {
        return FVM_OK;
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (present && target.owner->stage3d_host.presentation && bitmap && bitmap->transparent &&
        !bitmap->locked_picture && !bitmap->disposed && !bitmap->deferred && !bitmap->preview_vertices.empty())
    {
        const size_t count = bitmap->preview_vertices.size();
        result = script.work.step(count);
        if (result != FVM_OK)
        {
            return result;
        }
        FvmPreviewRect region = {0,0,0,0};
        const bool rig = !bitmap->skin.palette.empty() &&
            fvm_preview::skin_samples(bitmap->skin, camera, bitmap->width, bitmap->height, wire, region)
            <= FVM_GRAPHICS_DRAW_MAX_SAMPLES;
        if (!rig && !bitmap->skin.palette.empty() && !fvm_materialize_skin(bitmap,bitmap->skin.palette))
        {
            return FVM_OK;
        }
        if (rig || samples(camera, bitmap->preview_vertices.begin(), count, bitmap->width, bitmap->height,
            wire, region) <= FVM_GRAPHICS_DRAW_MAX_SAMPLES)
        {
            result = fvm_bitmap_publish_write(target);
            if (result == FVM_OK)
            {
                for (unsigned i = 0; i < 5; ++i)
                {
                    bitmap->preview_pose[i] = v[i];
                }
                bitmap->preview_layer = wire ? 2 : 1;
                bitmap->preview_materialized = false;
                fvm_value_number(&out, target.owner->stage3d_host.presentation & ~FVM_MODEL_DIRTY);
                target.owner->stage3d_host.presentation |= FVM_MODEL_DIRTY;
            }
            return result;
        }
    }
    return draw_preview_model(target, camera, wire, script.work, out, cpu_wire);
}


/* [GC:] EN/RU: Contract/Договор — bitmap_model_render.hpp. */
FVM_Result draw_preview_model(FVM_Object &target, const FvmPreviewCamera &camera,
    bool wire, FVM_ExecutionWorkScope &work, FVM_Value &out, bool cpu_wire)
{
    fvm_value_number(&out, 0);
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred || bitmap->preview_vertices.empty() ||
        !bitmap->width || !bitmap->height || bitmap->pixels.size() !=
        static_cast<size_t>(bitmap->width)*bitmap->height*4U)
    {
        return FVM_OK;
    }
    const size_t count = bitmap->preview_vertices.size();
    FVM_Result result = work.step(count);
    if (result == FVM_OK)
    {
        result = charge_byte_array(work, bitmap->pixels.size());
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Stage3DHostState &host = target.owner->stage3d_host;
    result = mesh_detail::prepare(host, bitmap->width, bitmap->height, false);
    if (result != FVM_OK)
    {
        return result == FVM_UNSUPPORTED || result == FVM_INVALID_ARGUMENT ? FVM_OK : result;
    }
    FVM_GraphicsDevice *device = host.mesh;
    const unsigned long before = device->renderer.gles_draws;
    if (!bitmap->skin.palette.empty())
    {
        FvmPreviewRect region = {0,0,0,0};
        if (device->renderer.gles)
        {
            const unsigned long bound = fvm_preview::skin_samples(bitmap->skin, camera, bitmap->width, bitmap->height, wire, region);
            if (bound <= FVM_GRAPHICS_DRAW_MAX_SAMPLES)
            {
                host.prepare_preview_rgba(bitmap->pixels.size());
                if (fvm_graphics_preview(device,bitmap->preview_vertices.begin(),count,camera,bitmap->width,
                    bitmap->height,bitmap->transparent,host.preview_rgba.begin(),wire,&region,
                    bitmap->preview_revision,&bitmap->skin))
                {
                    result = work.step(bound);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    bitmap->pixels.swap(host.preview_rgba);
                    if (device->renderer.gles_draws != ULONG_MAX)
                    {
                        ++device->renderer.gles_draws;
                    }
                    fvm_value_number(&out,device->renderer.hardware ? 3 : 2);
                    return fvm_bitmap_publish_write(target);
                }
            }
        }
        /* EN: A lost driver or a loose bound must draw the new pose, never stale corners.
         * RU: При потере драйвера или неточной границе выводить новую позу, а не старые углы. */
        if (!fvm_materialize_skin(bitmap,bitmap->skin.palette))
        {
            return FVM_OK;
        }
    }
    bool projected = false;
    if (device->renderer.gles || (wire && cpu_wire))
    {
        FvmPreviewRect region = {0,0,0,0};
        const unsigned long bound = bitmap->preview_projection.empty() ?
            samples(camera, bitmap->preview_vertices.begin(), count, bitmap->width, bitmap->height, wire, region) :
            fvm_preview::samples_indexed(camera, bitmap->preview_vertices.begin(), count,
                bitmap->preview_corner_points.begin(), bitmap->preview_first_corners.begin(),
                bitmap->preview_projection.size(), bitmap->preview_projection.begin(),
                bitmap->width, bitmap->height, wire, region);
        projected = !bitmap->preview_projection.empty();
        if (bound <= FVM_GRAPHICS_DRAW_MAX_SAMPLES)
        {
            /* EN: A bounded driver draw writes private scratch. Charge before
             * publishing, so a stopped script cannot publish a partial picture.
             * RU: Ограниченный вызов пишет рабочую копию. Учесть работу до публикации. */
            host.prepare_preview_rgba(bitmap->pixels.size());
            if (device->renderer.gles && fvm_graphics_preview(device, bitmap->preview_vertices.begin(), count,
                camera, bitmap->width, bitmap->height, bitmap->transparent, host.preview_rgba.begin(), wire, &region,
                bitmap->preview_revision))
            {
                result = work.step(bound);
                if (result != FVM_OK)
                {
                    return result;
                }
                bitmap->pixels.swap(host.preview_rgba);
                if (device->renderer.gles_draws != ULONG_MAX)
                {
                    ++device->renderer.gles_draws;
                }
                fvm_value_number(&out, device->renderer.hardware ? 3 : 2);
                return fvm_bitmap_publish_write(target);
            }
            if (wire && cpu_wire && host.renderer != FVM_STAGE3D_GLES3)
            {
                result = work.step(bound);
                if (result != FVM_OK)
                {
                    return result;
                }
                preview_wire::draw(*bitmap, camera, host.preview_rgba.begin());
                bitmap->pixels.swap(host.preview_rgba);
                if (device->renderer.cpu_draws != ULONG_MAX)
                {
                    ++device->renderer.cpu_draws;
                }
                fvm_value_number(&out, 1);
                return fvm_bitmap_publish_write(target);
            }
        }
    }
    /* EN: A rejected wire draw leaves the bitmap alone. The SWF retains
     * its vector wire fallback; do not silently substitute filled faces.
     * RU: При отказе каркаса bitmap не меняется. SWF рисует каркас
     * векторным путём; не подменять его сплошными гранями. */
    if (wire)
    {
        return FVM_OK;
    }
    result = reference(host, *bitmap, camera, work, projected);
    if (result != FVM_OK)
    {
        return result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED ? FVM_OK : result;
    }
    const bool gles = device->renderer.gles_draws != before;
    fvm_value_number(&out, gles ? (device->renderer.hardware ? 3 : 2) : 1);
    return fvm_bitmap_publish_write(target);
}
}
