/* Copyright (c) 2026 bhgv
 * EN: Submit projected, flat-coloured triangles to the shared Stage3D rasterizer.
 * A private device publishes a finished depth-tested picture into BitmapData.
 * RU: Передать спроецированные одноцветные треугольники растеризатору Stage3D.
 * Отдельное устройство публикует готовое изображение с тестом глубины в BitmapData.
 */
#include "bitmap.hpp"
#include "bitmap_mesh_private.hpp"
#include "activation.hpp"
#include "byte_array.hpp"
#include "../standard/bitmap_state.hpp"
#include "../capi/graphics_acceleration.h"
#include "../capi/graphics_preview_draw.h"
#include "../capi/agal_private.h"
#include "flashvm/graphics_target.h"
#include <cmath>
#include <cstring>

#include <stdint.h>
#define FVM_MESH_FLOATS 8U         /* Position and colour / Позиция и цвет. */
#define FVM_MESH_MAX_XY 1048576.0  /* Pixel coordinate magnitude / Модуль координаты. */
#define FVM_MESH_MAX_RGB 16777215U /* Exact opaque RGB / Точный цвет RGB. */
#define FVM_MESH_XYZW 228U         /* AGAL identity swizzle / Порядок xyzw. */

namespace fvm_avm2
{
namespace mesh_detail
{


/* EN: Assemble an AGAL1 header followed by direct MOV output from source.
 * RU: Собрать заголовок AGAL1 и команду MOV из source в выходной регистр. */
void shader(unsigned char *bytes, unsigned char stage, unsigned char source)
{
    bytes[0] = AGAL_MAGIC;
    bytes[1] = AGAL_VERSION;
    bytes[5] = AGAL_STAGE_MARKER;
    bytes[6] = stage;
    unsigned char *instruction = bytes + AGAL_HEADER_BYTES;
    instruction[0] = AGAL_MOV;
    instruction[6] = AGAL_ALL;
    instruction[7] = AGAL_OUTPUT;
    instruction[11] = FVM_MESH_XYZW;
    instruction[12] = source;
}


/* EN: Build one shader pair per device. Pass va0 to op and va1 via v0 to oc.
 * RU: Собрать пару шейдеров на устройство. Передать va0 в op и va1 через v0 в oc. */
FVM_Result program(FVM_GraphicsDevice *device)
{
    unsigned char vs[AGAL_HEADER_BYTES + 2U * AGAL_RECORD_BYTES] = {};
    unsigned char fs[AGAL_HEADER_BYTES + AGAL_RECORD_BYTES] = {};
    shader(vs, 0, AGAL_ATTRIBUTE);
    shader(fs, 1, AGAL_VARYING);
    unsigned char *colour = vs + AGAL_HEADER_BYTES + AGAL_RECORD_BYTES;
    colour[0] = AGAL_MOV;
    colour[6] = AGAL_ALL;
    colour[7] = AGAL_VARYING;
    colour[8] = 1;
    colour[11] = FVM_MESH_XYZW;
    colour[12] = AGAL_ATTRIBUTE;
    FVM_GraphicsHandle token;
    FVM_Result result = fvm_graphics_program_create(device, &token);
    if (result == FVM_OK)
    {
        result = fvm_graphics_program_upload(device, token, vs, sizeof(vs), fs, sizeof(fs));
    }
    return result == FVM_OK ? fvm_graphics_program_bind(device, token) : result;
}


/* EN: Reuse the owner's device across frames. Recheck a changed policy before
 * spending the old resources. No PlaneContext, guest bindings or callbacks.
 * RU: Повторно использовать устройство владельца. Проверять смену политики
 * до замены. Без PlaneContext, гостевых привязок и обратных вызовов. */
FVM_Result prepare(FVM_Stage3DHostState &host, unsigned int width, unsigned int height, bool reference)
{
    FVM_GraphicsDevice *device = host.mesh;
    FVM_Result result = FVM_OK;
    if (!device)
    {
        FVM_GraphicsDeviceConfig config;
        fvm_graphics_device_config_init(&config);
        result = fvm_graphics_device_create_cpu(&config, &device);
        if (result == FVM_OK)
        {
            result = program(device);
        }
        if (result == FVM_OK)
        {
            result = fvm_graphics_accelerator_switch(device, host.renderer);
        }
        if (result != FVM_OK)
        {
            fvm_graphics_device_destroy(device);
            return result;
        }
        host.mesh = device;
    }
    else if (device->renderer.policy != host.renderer ||
             (host.renderer == FVM_STAGE3D_GLES3 && !device->renderer.hardware))
    {
        result = fvm_graphics_accelerator_switch(device, host.renderer);
    }
    if (!reference)
    {
        return result;
    }
    if (result == FVM_OK && (device->info.width != width || device->info.height != height))
    {
        result = fvm_graphics_device_configure_reference_depth(device, width, height);
    }
    return result == FVM_OK ? fvm_graphics_device_set_depth_state(device, 1, 1,
        FVM_GRAPHICS_COMPARE_LESS_EQUAL) : result;
}


/* EN: Encode one binary32 lane at dst in device byte order, without aliasing.
 * RU: Записать binary32 в dst в порядке байтов устройства без нарушения aliasing. */
void lane(unsigned char *dst, float value)
{
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    for (unsigned int i = 0; i < sizeof(bits); ++i)
    {
        dst[i] = static_cast<unsigned char>(bits >> (8U * i));
    }
}


/* EN: Convert a checked pixel triangle to clip space and append its RGB to every vertex.
 * RU: Перевести треугольник из пикселей в clip space и записать RGB в каждую вершину. */
bool triangle(const double *row, unsigned int width, unsigned int height, unsigned char *dst,
    const unsigned long *shades)
{
    const double colour = row[FVM_MESH_FIELDS - 1U];
    if (!(colour >= 0 && colour <= FVM_MESH_MAX_RGB && std::floor(colour) == colour))
    {
        return false;
    }
    for (unsigned int i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
    {
        const double *point = row + i * 3U;
        if (!(std::fabs(point[0]) <= FVM_MESH_MAX_XY && std::fabs(point[1]) <= FVM_MESH_MAX_XY &&
              point[2] >= 0 && point[2] <= 1))
        {
            return false;
        }
        /* EN: Recover clip W only for varying preview colors. Legacy
         * projected triangles keep their original unit W and depth.
         * RU: Восстановить W только для переменного цвета модели.
         * У обычных проекций сохранить единичный W и глубину. */
        const unsigned long rgb = shades ? shades[i] : static_cast<unsigned long>(colour);
        if (shades && point[2] >= 1.0)
        {
            return false;
        }
        const double w = shades ? 1.0/(1.0-point[2]) : 1.0;
        lane(dst, static_cast<float>((point[0] * 2.0 / width - 1.0)*w));
        lane(dst + 4, static_cast<float>((1.0 - point[1] * 2.0 / height)*w));
        lane(dst + 8, static_cast<float>(point[2]*w));
        lane(dst + 12, static_cast<float>(w));
        lane(dst + 16, ((rgb >> 16) & 255U) / 255.0f);
        lane(dst + 20, ((rgb >> 8) & 255U) / 255.0f);
        lane(dst + 24, (rgb & 255U) / 255.0f);
        lane(dst + 28, 1.0f);
        dst += FVM_MESH_STRIDE;
    }
    return true;
}


/* EN: Charge the active script for the rasterizer's measured traversal.
 * RU: Списать с активного сценария измеренный объём работы растеризатора. */
FVM_Result charge(void *state, size_t units)
{
    return static_cast<FVM_ExecutionWorkScope *>(state)->step(units);
}


/* EN: The caller owns both temporary uploads. Release every token before returning.
 * RU: Обе временные загрузки принадлежат вызывающему. Освободить токены при выходе. */
static FVM_Result batch(FVM_GraphicsDevice *device, FVM_ExecutionWorkScope &work, size_t count,
                  const unsigned char *vertices, const unsigned char *indices, bool first)
{
    const FVM_RasterColor clear = {0, 0, 0, 0};
    FVM_GraphicsHandle vb = {};
    FVM_GraphicsHandle ib = {};
    FVM_Result result = fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32,
        count, FVM_MESH_FLOATS, &vb);
    if (result == FVM_OK)
    {
        result = fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, count, 1, &ib);
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_buffer_upload_elements(device, vb, 0, count, vertices, count * FVM_MESH_STRIDE);
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_buffer_upload_elements(device, ib, 0, count, indices, count * 2U);
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4);
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_vertex_bind(device, 1, vb, 4, FVM_GRAPHICS_VERTEX_FLOAT_4);
    }
    if (result == FVM_OK && first)
    {
        result = fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, clear, 1, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_device_draw_triangles_counted(device, ib, 0, count / FVM_DRAW_TRIANGLE_VERTICES,
            charge, &work);
    }
    if (ib.token)
    {
        fvm_graphics_buffer_dispose(device, ib);
    }
    if (vb.token)
    {
        fvm_graphics_buffer_dispose(device, vb);
    }
    return result;
}


/* [GC:] EN: Reuse zero-based U16 indices per batch. Only the first draw clears
 * color and depth. The caller publishes pixels after the last successful draw.
 * RU: В каждом пакете свои индексы U16 от нуля. Очищать цвет и глубину только
 * вначале. Вызывающий код публикует пиксели после успеха всех пакетов. */
FVM_Result submit(FVM_GraphicsDevice *device, FVM_ExecutionWorkScope &work, size_t count,
                  const unsigned char *vertices)
{
    /* EN: A batch must fit U16 indices and end on a triangle boundary.
     * RU: Пакет должен помещаться в индексы U16 и заканчиваться целым треугольником. */
    const size_t maximum = static_cast<uint16_t>(-1);
    const size_t capacity = count < maximum ? count : maximum;
    if (!device->accelerator && count)
    {
        const FVM_RasterColor clear = {0, 0, 0, 0};
        FVM_Result status = fvm_graphics_device_clear_reference(device,
            FVM_GRAPHICS_REFERENCE_CLEAR_ALL,clear,1,0);
        for (size_t offset = 0; status == FVM_OK && offset < count; offset += capacity)
        {
            const size_t n = count-offset < capacity ? count-offset : capacity;
            status = fvm_draw_preview_packed(device,vertices+offset*FVM_MESH_STRIDE,
                n*FVM_MESH_STRIDE,n/FVM_DRAW_TRIANGLE_VERTICES,charge,&work);
        }
        return status;
    }
    fvm_detail::vector<unsigned char> indices(capacity * 2U);
    for (size_t i = 0; i < capacity; ++i)
    {
        indices[2U*i] = static_cast<unsigned char>(i);
        indices[2U*i+1U] = static_cast<unsigned char>(i >> 8);
    }
    for (size_t offset = 0; offset < count; offset += capacity)
    {
        const size_t n = count - offset < capacity ? count - offset : capacity;
        const FVM_Result status = batch(device,work,n,vertices + offset*FVM_MESH_STRIDE,
            indices.begin(),offset == 0);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}

}


/* [GC:] EN/RU: Contract/Договор — bitmap.hpp. */
FVM_Result BitmapOperation::draw_mesh(FVM_Object &target, const FVM_Value &array, FVM_Value &out)
{
    unsigned long length = 0;
    fvm_value_number(&out, 0);
    FVM_Result result = frame_.array_scan_length(array, length);
    if (result != FVM_OK || !length || length % FVM_MESH_FIELDS ||
        length / FVM_MESH_FIELDS > static_cast<size_t>(-1) / (FVM_DRAW_TRIANGLE_VERTICES * FVM_MESH_STRIDE))
    {
        return result;
    }
    Script &script = frame_.script_;
    result = script.work.step(length);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->deferred || !bitmap->width || !bitmap->height ||
        bitmap->pixels.size() != static_cast<size_t>(bitmap->width) * bitmap->height * 4U)
    {
        return FVM_OK;
    }
    const unsigned int width = bitmap->width;
    const unsigned int height = bitmap->height;
    const size_t count = length / FVM_MESH_FIELDS * FVM_DRAW_TRIANGLE_VERTICES;
    fvm_detail::vector<unsigned char> vertices;
    for (unsigned long i = 0; i < length; i += FVM_MESH_FIELDS)
    {
        double row[FVM_MESH_FIELDS];
        for (unsigned int j = 0; j < FVM_MESH_FIELDS; ++j)
        {
            FVM_Value value;
            result = frame_.array_scan_element(array, i+j, value);
            if (result != FVM_OK || value.type != FVM_VALUE_NUMBER)
            {
                return result == FVM_NOT_FOUND ? FVM_OK : result;
            }
            row[j] = value.number;
        }
        /* EN: Grow geometrically, without trusting a sparse guest length.
         * RU: Удваивать ёмкость, не выделяя весь буфер по длине разреженного массива. */
        const size_t required = vertices.size() + FVM_DRAW_TRIANGLE_VERTICES * FVM_MESH_STRIDE;
        if (required > vertices.capacity())
        {
            const size_t total = count * FVM_MESH_STRIDE;
            vertices.reserve(required > total / 2U ? total : 2U * required);
        }
        vertices.resize(required);
        if (!mesh_detail::triangle(row, width, height, vertices.begin() + i / FVM_MESH_FIELDS *
            FVM_DRAW_TRIANGLE_VERTICES * FVM_MESH_STRIDE))
        {
            return FVM_OK;
        }
    }
    bitmap = fvm_bitmap_pixels(&target);
    if (!bitmap || bitmap->disposed || bitmap->width != width || bitmap->height != height)
    {
        return FVM_OK;
    }
    result = charge_byte_array(script, bitmap->pixels.size());
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Stage3DHostState &host = target.owner->stage3d_host;
    result = mesh_detail::prepare(host, width, height, true);
    if (result != FVM_OK)
    {
        return result == FVM_UNSUPPORTED || result == FVM_INVALID_ARGUMENT ? FVM_OK : result;
    }
    FVM_GraphicsDevice *device = host.mesh;
    const unsigned long before = device->renderer.gles_draws;
    result = mesh_detail::submit(device, script.work, count, vertices.begin());
    if (result == FVM_OK)
    {
        result = fvm_graphics_device_copy_render_target(device, bitmap->pixels.begin(), width, height,
            static_cast<size_t>(width) * 4U, bitmap->pixels.size(), bitmap->transparent ? 0 : 1);
    }
    if (result != FVM_OK)
    {
        return result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED ? FVM_OK : result;
    }
    const bool gles = device->renderer.gles_draws != before;
    fvm_value_number(&out, gles ? (device->renderer.hardware ? 3 : 2) : 1);
    return fvm_bitmap_publish_write(target);
}
}
