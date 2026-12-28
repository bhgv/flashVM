/* Copyright (c) 2026 bhgv
 * EN: Draw overlapping triangles through common AGAL and D24S8.
 * RU: Нарисовать перекрывающиеся треугольники через общий AGAL и D24S8.
 */
#include "flashvm/graphics_depth.h" /* Indexed draw and device / Рисование и устройство. */
#include "flashvm/graphics_stencil.h" /* Stencil / Трафарет. */
#include <stdio.h>                 /* Print pixels / Печать пикселей. */
#include <string.h>                /* Generate wire records / Генерация записей. */

#define MOV_WIRE_BYTES 31U /* AGAL1 header + one instruction / Заголовок + команда. */


/* EN: Generate a MOV op,va0 or MOV oc,fc0; source bank selects input kind.
 * RU: Сгенерировать MOV op,va0 или MOV oc,fc0; банк выбирает вид входа. */
static void make_mov(unsigned char *wire, unsigned int stage)
{
    memset(wire, 0, MOV_WIRE_BYTES); /* Zero unused fields / Нулевые неиспользуемые поля. */
    wire[0] = 0xa0;                 /* Version marker / Маркер версии. */
    wire[1] = 1;                    /* AGAL1 / Версия 1. */
    wire[5] = 0xa1;                 /* Stage marker / Маркер стадии. */
    wire[6] = (unsigned char)stage; /* Vertex or fragment / Вершина или фрагмент. */
    wire[13] = 15;                  /* All xyzw destination lanes / Все компоненты. */
    wire[14] = 3;                   /* Output bank / Банк выходов. */
    wire[18] = 228;                 /* Identity swizzle / Прямой порядок. */
    wire[19] = stage == FVM_GRAPHICS_SHADER_VERTEX ? 0 : 1; /* va0 or fc0 / Регистр. */
}


/* EN: Create an in-memory 2x2 surface and one indexed triangle, upload source
 * recipes, select inputs, draw, present and verify pixel color. Always destroy.
 * RU: Создать поверхность 2x2 и индексированный треугольник, загрузить рецепты,
 * выбрать входы, нарисовать, показать и проверить цвет. Всегда удалить устройство. */
int main(void)
{
    /* EN: Three clip positions, xyzw, z=0.5,w=1 in binary32 LE.
     * RU: Три clip-позиции xyzw, z=0.5,w=1 в binary32 LE. */
    unsigned char positions[] = {
        0,0,128,191, 0,0,128,63, 0,0,0,63, 0,0,128,63,
        0,0,128,63, 0,0,128,63, 0,0,0,63, 0,0,128,63,
        0,0,128,191, 0,0,128,191, 0,0,0,63, 0,0,128,63
    };
    const unsigned char indices[] = {0,0, 1,0, 2,0}; /* Three uint16 / Три индекса. */
    const float near_color[] = {0,1,0,1}; /* fc0 / Ближний цвет. */
    const float far_color[] = {1,0,0,1}; /* occluded red / Закрытый красный. */
    const FVM_RasterColor clear = {0,0,0,0}; /* Transparent background / Прозрачный фон. */
    const unsigned char expected[] = {0,255,0,255, 0,0,0,0, 0,0,0,0, 0,0,0,0}; /* Oracle / Эталон. */
    FVM_GraphicsDeviceConfig config; /* Retained budget / Бюджет. */
    FVM_GraphicsDevice *device = NULL; /* Owner's device / Устройство владельца. */
    FVM_GraphicsHandle vb; /* Typed vertex token / Токен вершин. */
    FVM_GraphicsHandle ib; /* Typed index token / Токен индексов. */
    FVM_GraphicsHandle program; /* Program token / Токен программы. */
    unsigned char vertex[MOV_WIRE_BYTES]; /* Generated vertex stage / Стадия вершин. */
    unsigned char fragment[MOV_WIRE_BYTES]; /* Generated fragment stage / Стадия фрагментов. */
    unsigned char pixels[16]; /* Four packed RGBA8 pixels / Четыре пикселя. */
    unsigned char depth[16]; /* D24S8 back / D24S8 back. */
    unsigned int i; /* Vertex index / Индекс вершины. */
    int ok; /* Result code / Результат. */
    make_mov(vertex, FVM_GRAPHICS_SHADER_VERTEX); /* Build vertex recipe / Рецепт вершины. */
    make_mov(fragment, FVM_GRAPHICS_SHADER_FRAGMENT); /* Build fragment recipe / Рецепт фрагмента. */
    ok = fvm_graphics_device_config_init(&config) == FVM_OK && /* Default budget / Бюджет. */
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK && /* Reference provider / Эталон. */
        fvm_graphics_device_configure_reference_depth(device, 2, 2) == FVM_OK && /* RGBA8 + D24S8. */
        fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, clear, 1, 7) == FVM_OK &&
        fvm_graphics_device_set_depth_state(device, 1, 1, FVM_GRAPHICS_COMPARE_LESS) == FVM_OK &&
        fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4, &vb) == FVM_OK &&
        fvm_graphics_buffer_upload_elements(device, vb, 0, 3, positions, sizeof(positions)) == FVM_OK &&
        fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 3, 1, &ib) == FVM_OK &&
        fvm_graphics_buffer_upload_elements(device, ib, 0, 3, indices, sizeof(indices)) == FVM_OK &&
        /* EN: Bind xyzw to va0. Device owns the typed geometry.
         * RU: Связать xyzw с va0. Устройство владеет геометрией. */
        fvm_graphics_vertex_bind(device, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK &&
        fvm_graphics_program_create(device, &program) == FVM_OK && /* Allocate / Выделение. */
        fvm_graphics_program_upload(device, program, vertex, sizeof(vertex),
            fragment, sizeof(fragment)) == FVM_OK && /* Validate the AGAL pair / Проверить пару. */
        fvm_graphics_program_bind(device, program) == FVM_OK && /* Select / Выбрать. */
        fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, near_color, 4) == FVM_OK &&
        fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK; /* Near z=0.5 / Ближний. */
    /* EN: Change z from 0.5 to 0.75, then draw the farther red triangle.
     * RU: Изменить z с 0.5 на 0.75 и рисовать дальний красный треугольник. */
    for (i = 0; i < 3U; ++i)
    {
        positions[i * 16U + 10U] = 64U;
    }
    ok = ok && fvm_graphics_buffer_upload_elements(device, vb, 0, 3, positions, sizeof(positions)) == FVM_OK &&
        fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, far_color, 4) == FVM_OK &&
        fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK &&
        fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        depth[0] == 0 && depth[1] == 0 && depth[2] == 128 && depth[3] == 7 &&
        fvm_graphics_device_present(device) == FVM_OK && /* Publish back / Показать. */
        fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && /* Copy front / Копия. */
        memcmp(pixels, expected, sizeof(expected)) == 0; /* Exact expected result / Точный эталон. */
    if (ok)
    {
        printf("depth triangle RGBA: %u %u %u %u\n", (unsigned int)pixels[0],
            (unsigned int)pixels[1], (unsigned int)pixels[2], (unsigned int)pixels[3]); /* Pixel / Пиксель. */
        printf("D24S8: %u %u %u %u\n", (unsigned int)depth[0], (unsigned int)depth[1],
            (unsigned int)depth[2], (unsigned int)depth[3]);
    }
    /* EN: The same occluded triangle cannot color the pixel, but its depth
     * failure action increments stencil. No depth write or color change.
     * RU: Закрытый треугольник не пишет цвет, но отказ depth увеличивает stencil.
     * Записи depth или изменения цвета нет. */
    ok = ok && fvm_graphics_device_set_stencil_actions(device, FVM_GRAPHICS_CULL_FRONT_AND_BACK,
        FVM_GRAPHICS_COMPARE_ALWAYS, FVM_GRAPHICS_STENCIL_KEEP,
        FVM_GRAPHICS_STENCIL_INCREMENT_WRAP, FVM_GRAPHICS_STENCIL_KEEP) == FVM_OK &&
        fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK &&
        fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
        depth[0] == 0 && depth[1] == 0 && depth[2] == 128 && depth[3] == 8 &&
        fvm_graphics_device_present(device) == FVM_OK &&
        fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK &&
        memcmp(pixels, expected, sizeof(expected)) == 0;
    if (ok)
    {
        printf("depth-fail stencil: %u\n", (unsigned int)depth[3]);
    }
    else
    {
        fputs("Reference depth draw failed.\n", stderr); /* Error path / Ошибка. */
    }
    fvm_graphics_device_destroy(device); /* All tokens expire / Все токены истекают. */
    return ok ? 0 : 1; /* Process status / Статус. */
}
