/* Copyright (c) 2026 bhgv
 * EN: Draw an indexed triangle, then sample a texture through AGAL tex.
 * RU: Нарисовать индексный треугольник, затем текстуру через AGAL tex.
 */
#include "flashvm/graphics_target.h" /* Scoped target / Область цели. */
#include "flashvm/graphics_render_texture_depth.h" /* Explicit D24S8 / Явная D24S8. */
#include "flashvm/graphics_draw.h" /* Indexed draw and device / Рисование и устройство. */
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
    const unsigned char positions[] = {
        0,0,128,191, 0,0,128,63, 0,0,0,63, 0,0,128,63,
        0,0,128,63, 0,0,128,63, 0,0,0,63, 0,0,128,63,
        0,0,128,191, 0,0,128,191, 0,0,0,63, 0,0,128,63
    };
    const unsigned char indices[] = {0,0, 1,0, 2,0}; /* Three uint16 / Три индекса. */
    const float color[] = {1,0.25f,0,1}; /* fc0 / Цвет. */
    const FVM_RasterColor clear = {0,0,0,0}; /* Transparent background / Прозрачный фон. */
    const unsigned char expected[] = {255,64,0,255, 0,0,0,0, 0,0,0,0, 0,0,0,0}; /* Oracle / Эталон. */
    FVM_GraphicsDeviceConfig config; /* Retained budget / Бюджет. */
    FVM_GraphicsDevice *device = NULL; /* Owner's device / Устройство владельца. */
    FVM_GraphicsHandle vb; /* Typed vertex token / Токен вершин. */
    FVM_GraphicsHandle ib; /* Typed index token / Токен индексов. */
    FVM_GraphicsHandle program; /* Program token / Токен программы. */
    FVM_GraphicsHandle texture; /* Device-owned RGBA8 token / Токен RGBA8. */
    FVM_GraphicsHandle target; /* Separate render target / Отдельная цель. */
    const float uv[] = {0.25f,0.25f,0,0}; /* Center of target top-left texel / Центр текселя. */
    const unsigned char texel[] = {23,69,103,255}; /* Packed texture / Тексель. */
    const unsigned char textured_expected[] = {23,69,103,255,0,0,0,0,0,0,0,0,0,0,0,0}; /* Oracle / Эталон. */
    unsigned char vertex[MOV_WIRE_BYTES]; /* Generated vertex stage / Стадия вершин. */
    unsigned char fragment[MOV_WIRE_BYTES]; /* Generated fragment stage / Стадия фрагментов. */
    unsigned char pixels[16]; /* Four packed RGBA8 pixels / Четыре пикселя. */
    int ok; /* Result code / Результат. */
    make_mov(vertex, FVM_GRAPHICS_SHADER_VERTEX); /* Build vertex recipe / Рецепт вершины. */
    make_mov(fragment, FVM_GRAPHICS_SHADER_FRAGMENT); /* Build fragment recipe / Рецепт фрагмента. */
    ok = fvm_graphics_device_config_init(&config) == FVM_OK && /* Default budget / Бюджет. */
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK && /* Reference provider / Эталон. */
        fvm_graphics_device_configure(device, 2, 2) == FVM_OK && /* Two surfaces / Две поверхности. */
        fvm_graphics_device_clear(device, clear) == FVM_OK && /* Clear back only / Очистка back. */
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
        fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, color, 4) == FVM_OK &&
        fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK && /* Real raster / Растер. */
        fvm_graphics_device_present(device) == FVM_OK && /* Publish back / Показать. */
        fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && /* Copy front / Копия. */
        memcmp(pixels, expected, sizeof(expected)) == 0; /* Exact expected result / Точный эталон. */
    if (ok)
    {
        printf("triangle RGBA: %u %u %u %u\n", (unsigned int)pixels[0],
            (unsigned int)pixels[1], (unsigned int)pixels[2], (unsigned int)pixels[3]); /* Pixel / Пиксель. */
    }
    if (ok) /* Reuse the same geometry, program handle and surfaces / Повторно использовать ресурсы. */
    {
        /* EN: Convert mov oc,fc0 into tex oc,fc0,fs0. fc0.xy is the
         * finite UV; 1x1 clamps to the only texel. All other flags zero.
         * RU: Преобразовать mov oc,fc0 в tex oc,fc0,fs0. fc0.xy —
         * конечный UV, 1x1 прижимается к единственному текселю. Остальные флаги ноль. */
        fragment[7] = 40; /* tex opcode / Код tex. */
        fragment[27] = 5; /* Second source fs register type / Тип fs. */
        ok = fvm_graphics_texture_create(device, 1, 1, FVM_GRAPHICS_TEXTURE_2D, 1, &texture) == FVM_OK && /* Allocate / Создать. */
            fvm_graphics_texture_upload(device, texture, 0, 0, texel, sizeof(texel)) == FVM_OK && /* Snapshot / Копия. */
            fvm_graphics_texture_bind(device, 0, texture) == FVM_OK && /* Select fs0 / Привязка. */
            fvm_graphics_program_upload(device, program, vertex, sizeof(vertex), fragment, sizeof(fragment)) == FVM_OK && /* Replace / Заменить. */
            fvm_graphics_device_clear(device, clear) == FVM_OK && /* Clear prior color / Очистить. */
            fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK && /* Sample during draw / Выборка. */
            fvm_graphics_device_present(device) == FVM_OK && /* Publish / Показать. */
            fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && /* Read / Читать. */
            memcmp(pixels, textured_expected, sizeof(textured_expected)) == 0; /* Exact expected result / Эталон. */
        if (ok) /* Confirm the second visible pixel / Проверить второй результат. */
        {
            printf("textured triangle RGBA: %u %u %u %u\n", (unsigned int)pixels[0],
                (unsigned int)pixels[1], (unsigned int)pixels[2], (unsigned int)pixels[3]); /* Pixel / Пиксель. */
        }
    }
    if (ok) /* Render one pass offscreen and sample the result / Вывод вне экрана и выборка. */
    {
        ok = fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_2D, 1, &target) == FVM_OK && /* Transparent target / Цель. */
            fvm_graphics_device_draw_triangles_to_texture(device, target, 0, 0, ib, 0, 1, NULL, NULL, NULL) == FVM_OK && /* Separate target / Отдельная цель. */
            fvm_graphics_texture_read(device, target, 0, 0, pixels, sizeof(pixels)) == FVM_OK && /* Verify result / Проверить. */
            memcmp(pixels, textured_expected, sizeof(textured_expected)) == 0 && /* Exact pixels / Пиксели. */
            fvm_graphics_texture_bind(device, 0, target) == FVM_OK && /* Sample new target / Выбирать новую цель. */
            fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, uv, 4) == FVM_OK && /* UV center / Центр UV. */
            fvm_graphics_device_clear(device, clear) == FVM_OK && /* Clear back / Очистить back. */
            fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK && /* Second pass / Второй проход. */
            fvm_graphics_device_present(device) == FVM_OK && /* Publish / Публикация. */
            fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK && /* Copy / Копия. */
            memcmp(pixels, textured_expected, sizeof(textured_expected)) == 0; /* Exact expected result / Эталон. */
        if (ok) /* Report actual RTT sampling / Вывести результат. */
        {
            printf("RTT second pass RGBA: %u %u %u %u\n", (unsigned int)pixels[0],
                (unsigned int)pixels[1], (unsigned int)pixels[2], (unsigned int)pixels[3]); /* Pixel / Пиксель. */
        }
    }
    if (ok)
    {
        /* EN: Reuse the texture and supply a caller-owned depth attachment;
         * each D24 starts at 1 and stencil at 0. No second framebuffer.
         * RU: Повторно использовать текстуру с D24S8 вызывающего;
         * D24 изначально 1, stencil 0. Без второй экранной поверхности. */
        unsigned char depth[] = {255,255,255,0,255,255,255,0,255,255,255,0,255,255,255,0};
        FVM_GraphicsPipelineState state;
        ok = fvm_graphics_pipeline_init(&state, 2, 2) == FVM_OK;
        if (ok)
        {
            state.depth_test = 1;
            state.depth_write = 1;
            state.compare = FVM_GRAPHICS_COMPARE_LESS;
            ok = fvm_graphics_texture_bind(device, 0, texture) == FVM_OK &&
                fvm_graphics_device_draw_triangles_to_texture_depth(device, target, 0, 0,
                    ib, 0, 1, &state, NULL, depth, sizeof(depth), NULL, NULL) == FVM_OK &&
                depth[0] == 0 && depth[1] == 0 && depth[2] == 128 && depth[3] == 0;
        }
        if (ok)
        {
            printf("RTT D24S8: %u %u %u %u\n", (unsigned int)depth[0],
                (unsigned int)depth[1], (unsigned int)depth[2], (unsigned int)depth[3]);
        }
    }
    if (ok) /* A persistent native target reuses the same draw / Постоянная цель. */
    {
        unsigned char depth[16];
        ok = fvm_graphics_device_set_render_texture(device, target, 0, 1) == FVM_OK &&
            fvm_graphics_device_clear_reference(device, FVM_GRAPHICS_REFERENCE_CLEAR_ALL, clear, 1, 0) == FVM_OK &&
            fvm_graphics_device_set_depth_state(device, 1, 1, FVM_GRAPHICS_COMPARE_LESS) == FVM_OK &&
            fvm_graphics_device_draw_triangles(device, ib, 0, 1) == FVM_OK &&
            fvm_graphics_device_read_reference_depth(device, depth, sizeof(depth)) == FVM_OK &&
            depth[2] == 128 &&
            fvm_graphics_device_copy_render_target(device, pixels, 2, 2, 8, sizeof(pixels), 0) == FVM_OK &&
            memcmp(pixels, textured_expected, sizeof(textured_expected)) == 0 &&
            fvm_graphics_device_set_render_back(device) == FVM_OK &&
            !fvm_graphics_device_has_reference_depth(device);
        if (ok)
        {
            puts("RTT scoped attachment: PASS");
            puts("RTT active color snapshot: PASS");
        }
    }
    if (!ok) /* Unified failure / Общий отказ. */
    {
        fputs("Reference draw failed.\n", stderr); /* Error path / Ошибка. */
    }
    fvm_graphics_device_destroy(device); /* All tokens expire / Все токены истекают. */
    return ok ? 0 : 1; /* Process status / Статус. */
}
