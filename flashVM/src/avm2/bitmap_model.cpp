/* Copyright (c) 2026 bhgv
 * EN: Retain a checked model in BitmapData and render it with a camera
 * without AS projection, per-face lighting or geometry repacking on GPU.
 * RU: Сохранить проверенную модель в BitmapData и вывести её камерой без
 * проекции, освещения граней и пересборки геометрии в AS при работе GPU.
 */
#include "bitmap.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "array_instance.hpp"
#include "byte_array.hpp"
#include "bitmap_mesh_private.hpp"
#include "../standard/bitmap_state.hpp"
#include "../capi/graphics_acceleration.h"
#include "flashvm/graphics_target.h"
#include <algorithm>
#include <cmath>
#include <climits>

namespace fvm_avm2
{
namespace
{
/* EN: Fixed conversion factor for degrees, matching the viewer.
 * RU: Коэффициент преобразования градусов, как в просмотрщике. */
const double Radians = 3.14159265358979323846 / 180.0;

/* EN: Normalized model point, kept in doubles until validation and normal calculation.
 * RU: Нормированная точка до проверки и вычисления нормали в double. */
struct Point
{
    double values[3]; /* Model XYZ / Координаты модели. */
};


/* EN: Build three corners with a common normalized face normal and RGB.
 * RU: Собрать три угла с общей единичной нормалью и RGB. */
void face(const Point *points, const unsigned long *indices, unsigned long rgb, FvmPreviewVertex *out)
{
    const double *a = points[indices[0]].values;
    const double *b = points[indices[1]].values;
    const double *c = points[indices[2]].values;
    const double u[3] = {b[0]-a[0], b[1]-a[1], b[2]-a[2]};
    const double v[3] = {c[0]-a[0], c[1]-a[1], c[2]-a[2]};
    const double n[3] = {u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]};
    const double length = std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
    for (unsigned int i = 0; i < 3; ++i)
    {
        for (unsigned int j = 0; j < 3; ++j)
        {
            out[i].position[j] = static_cast<float>(points[indices[i]].values[j]);
            out[i].normal[j] = length > 0 ? static_cast<float>(n[j]/length) : 0.0f;
            out[i].color[j] = static_cast<float>((rgb >> ((2U-j)*8U)) & 255U);
        }
    }
}


/* EN: Only plain owner Arrays are accepted; no authored getter dispatch.
 * RU: Принимать только обычные Array владельца без пользовательских getter. */
bool plain_array(FVM_Context *context, const FVM_Value &value)
{
    return array_receiver(context, value) && !array_instance_fields(value.object);
}


/* EN: Apply one camera row to borrowed XYZ.
 * RU: Применить строку камеры к заимствованным XYZ. */
double dot(const float *row, const float *point)
{
    return static_cast<double>(row[0])*point[0] + static_cast<double>(row[1])*point[1] +
        static_cast<double>(row[2])*point[2];
}


/* EN: Project one checked corner, with reciprocal-distance depth.
 * RU: Спроецировать угол с глубиной в обратном расстоянии. */
void project(const FvmPreviewCamera &camera, const FvmPreviewVertex &vertex, double *out)
{
    const double w = 4.0 - dot(camera.rows[2], vertex.position);
    const double scale = 4.0 * camera.size / w;
    out[0] = camera.x + dot(camera.rows[0], vertex.position) * scale;
    out[1] = camera.y - dot(camera.rows[1], vertex.position) * scale;
    out[2] = std::max(0.0, std::min(1.0, 1.0 - 1.0/w));
}


/* EN: Conservative one-pixel GL_LINES visit bound from a padded clipped
 * segment box. Manhattan span bounds a line even after viewport clipping.
 * RU: Верхняя оценка проб GL_LINES шириной один пиксель по расширенному
 * отсечённому прямоугольнику ребра. Сумма длин по осям ограничивает линию. */
unsigned long line_samples(const double *a, const double *b, unsigned int width, unsigned int height)
{
    const double left = std::max(0.0, std::floor(std::min(a[0], b[0])) - 2);
    const double right = std::min(static_cast<double>(width), std::ceil(std::max(a[0], b[0])) + 2);
    const double top = std::max(0.0, std::floor(std::min(a[1], b[1])) - 2);
    const double bottom = std::min(static_cast<double>(height), std::ceil(std::max(a[1], b[1])) + 2);
    return right > left && bottom > top ? static_cast<unsigned long>(right-left+bottom-top+2) : 0UL;
}


/* EN: Bound clipped pixel visits by a padded bounding box for driver work.
 * Only lightweight arithmetic; no generic shader interpreter, color
 * conversion, triangle clipping or pixel iteration on the GPU path.
 * RU: Ограничить работу драйвера расширенным прямоугольником. Без
 * интерпретации шейдера, преобразования цвета, отсечения граней и обхода пикселей. */
unsigned long samples(const FvmPreviewCamera &camera, const FvmPreviewVertex *vertices,
    size_t count, unsigned int width, unsigned int height, bool wire)
{
    unsigned long total = 0;
    for (size_t i = 0; i < count; i += 3)
    {
        double p[9];
        for (unsigned int j = 0; j < 3; ++j)
        {
            project(camera, vertices[i+j], p+j*3U);
        }
        if (wire)
        {
            const unsigned long bound = line_samples(p, p+3, width, height) +
                line_samples(p+3, p+6, width, height) + line_samples(p+6, p, width, height);
            if (bound > FVM_GRAPHICS_DRAW_MAX_SAMPLES - total)
            {
                return FVM_GRAPHICS_DRAW_MAX_SAMPLES + 1UL;
            }
            total += bound;
            continue;
        }
        const double left = std::max(0.0, std::floor(std::min(p[0], std::min(p[3], p[6]))) - 1);
        const double right = std::min(static_cast<double>(width), std::ceil(std::max(p[0], std::max(p[3], p[6]))) + 1);
        const double top = std::max(0.0, std::floor(std::min(p[1], std::min(p[4], p[7]))) - 1);
        const double bottom = std::min(static_cast<double>(height), std::ceil(std::max(p[1], std::max(p[4], p[7]))) + 1);
        if (right > left && bottom > top)
        {
            const unsigned long area = static_cast<unsigned long>((right-left)*(bottom-top));
            if (area > FVM_GRAPHICS_DRAW_MAX_SAMPLES - total)
            {
                return FVM_GRAPHICS_DRAW_MAX_SAMPLES + 1UL;
            }
            total += area;
        }
    }
    return total;
}


/* EN: Pack projected native triangles for the existing reference renderer.
 * This path is used only if the fixed GLES draw is not available.
 * RU: Упаковать нативные треугольники для эталонного рендерера при отказе GLES. */
FVM_Result reference(FVM_Stage3DHostState &host, FVM_BitmapState &bitmap,
    const FvmPreviewCamera &camera, FVM_ExecutionWorkScope &work)
{
    const size_t count = bitmap.preview_vertices.size();
    fvm_detail::vector<unsigned char> packed(count * FVM_MESH_STRIDE);
    fvm_detail::vector<unsigned char> indices(count * 2U);
    for (size_t i = 0; i < count; i += 3)
    {
        double row[FVM_MESH_FIELDS];
        const FvmPreviewVertex &corner = bitmap.preview_vertices[i];
        const double light = std::min(1.0, 0.53 + 0.47 * std::fabs(
            -2.0*dot(camera.rows[0], corner.normal) + 3.0*dot(camera.rows[1], corner.normal) +
            4.0*dot(camera.rows[2], corner.normal)) / std::sqrt(29.0));
        unsigned long rgb = 0;
        for (unsigned int j = 0; j < 3; ++j)
        {
            project(camera, bitmap.preview_vertices[i+j], row+j*3U);
            rgb = rgb*256UL + static_cast<unsigned long>(std::floor(corner.color[j]*light));
            indices[2U*(i+j)] = static_cast<unsigned char>(i+j);
            indices[2U*(i+j)+1U] = static_cast<unsigned char>((i+j) >> 8);
        }
        row[9] = rgb;
        if (!mesh_detail::triangle(row, bitmap.width, bitmap.height, packed.begin()+i*FVM_MESH_STRIDE))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_Result result = mesh_detail::prepare(host, bitmap.width, bitmap.height, true);
    if (result == FVM_OK)
    {
        result = mesh_detail::submit(host.mesh, work, count, packed.begin(), indices.begin());
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_device_copy_render_target(host.mesh, bitmap.pixels.begin(), bitmap.width,
            bitmap.height, static_cast<size_t>(bitmap.width)*4U, bitmap.pixels.size(), bitmap.transparent ? 0 : 1);
    }
    return result;
}
}


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::set_model(FVM_Object &target, const FVM_Value *values, FVM_Value &out)
{
    fvm_value_boolean(&out, false);
    Script &script = frame_.script_;
    unsigned long lengths[2];
    for (unsigned int i = 0; i < 2; ++i)
    {
        if (!plain_array(script.context, values[i]))
        {
            return FVM_OK;
        }
        const FVM_Result result = frame_.array_scan_length(values[i], lengths[i]);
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
    fvm_detail::vector<Point> points(lengths[0]);
    fvm_detail::vector<FvmPreviewVertex> vertices(lengths[1]*3U);
    for (unsigned int stream = 0; stream < 2; ++stream)
    {
        for (unsigned long i = 0; i < lengths[stream]; ++i)
        {
            FVM_Result result = script.work.step(stream ? 5 : 4);
            if (result != FVM_OK)
            {
                return result;
            }
            FVM_Value row;
            result = frame_.array_scan_element(values[stream], i, row);
            if (result != FVM_OK || !plain_array(script.context, row))
            {
                return result == FVM_NOT_FOUND ? FVM_OK : result;
            }
            unsigned long length;
            result = frame_.array_scan_length(row, length);
            if (result != FVM_OK || length != (stream ? 4U : 3U))
            {
                return result;
            }
            double fields[4];
            for (unsigned long j = 0; j < length; ++j)
            {
                FVM_Value value;
                result = frame_.array_scan_element(row, j, value);
                if (result != FVM_OK || value.type != FVM_VALUE_NUMBER)
                {
                    return result == FVM_NOT_FOUND ? FVM_OK : result;
                }
                fields[j] = value.number;
            }
            if (!stream)
            {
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
                unsigned long indices[3];
                for (unsigned int j = 0; j < 3; ++j)
                {
                    if (!(fields[j] >= 0 && fields[j] < lengths[0] && std::floor(fields[j]) == fields[j]))
                    {
                        return FVM_OK;
                    }
                    indices[j] = static_cast<unsigned long>(fields[j]);
                }
                if (!(fields[3] >= 0 && fields[3] <= 16777215.0 && std::floor(fields[3]) == fields[3]))
                {
                    return FVM_OK;
                }
                face(points.begin(), indices, static_cast<unsigned long>(fields[3]), vertices.begin()+i*3U);
            }
        }
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred)
    {
        return FVM_OK;
    }
    bitmap->preview_vertices.swap(vertices);
    fvm_value_boolean(&out, true);
    return FVM_OK;
}


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::draw_model(FVM_Object &target, const FVM_Value &array, bool wire, FVM_Value &out)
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
    if (!(std::fabs(v[0]) <= 3600 && std::fabs(v[1]) <= 3600 &&
          v[2] >= 1 && v[2] <= FVM_PREVIEW_ZOOM &&
          std::fabs(v[3]) <= FVM_PREVIEW_CENTRE && std::fabs(v[4]) <= FVM_PREVIEW_CENTRE))
    {
        return FVM_OK;
    }
    const double cy = std::cos(v[0]*Radians), sy = std::sin(v[0]*Radians);
    const double cp = std::cos(v[1]*Radians), sp = std::sin(v[1]*Radians);
    FvmPreviewCamera camera = {{{static_cast<float>(cy), 0, static_cast<float>(sy), 0},
        {static_cast<float>(sy*sp), static_cast<float>(cp), static_cast<float>(-cy*sp), 0},
        {static_cast<float>(-sy*cp), static_cast<float>(sp), static_cast<float>(cy*cp), 0}},
        static_cast<float>(v[2]), static_cast<float>(v[3]), static_cast<float>(v[4])};
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred || bitmap->preview_vertices.empty() ||
        !bitmap->width || !bitmap->height || bitmap->pixels.size() !=
        static_cast<size_t>(bitmap->width)*bitmap->height*4U)
    {
        return FVM_OK;
    }
    const size_t count = bitmap->preview_vertices.size();
    result = script.work.step(count);
    if (result == FVM_OK)
    {
        result = charge_byte_array(script, bitmap->pixels.size());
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
    if (device->renderer.gles)
    {
        const unsigned long bound = samples(camera, bitmap->preview_vertices.begin(), count,
            bitmap->width, bitmap->height, wire);
        if (bound <= FVM_GRAPHICS_DRAW_MAX_SAMPLES)
        {
            /* EN: A bounded driver draw writes private scratch. Charge before
             * publishing, so a stopped script cannot publish a partial picture.
             * RU: Ограниченный вызов пишет рабочую копию. Учесть работу до публикации. */
            fvm_detail::vector<unsigned char> pixels(bitmap->pixels.size());
            if (fvm_graphics_preview(device, bitmap->preview_vertices.begin(), count,
                camera, bitmap->width, bitmap->height, bitmap->transparent, pixels.begin(), wire))
            {
                result = script.work.step(bound);
                if (result != FVM_OK)
                {
                    return result;
                }
                bitmap->pixels.swap(pixels);
                if (device->renderer.gles_draws != ULONG_MAX)
                {
                    ++device->renderer.gles_draws;
                }
                fvm_value_number(&out, device->renderer.hardware ? 3 : 2);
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
    result = reference(host, *bitmap, camera, script.work);
    if (result != FVM_OK)
    {
        return result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED ? FVM_OK : result;
    }
    const bool gles = device->renderer.gles_draws != before;
    fvm_value_number(&out, gles ? (device->renderer.hardware ? 3 : 2) : 1);
    return fvm_bitmap_publish_write(target);
}
}
