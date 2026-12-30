/* Copyright (c) 2026 bhgv
 * EN: Drive GLES through the common indexed draw API. Check orientation, uniforms,
 * effective sampler state, replacement uploads, stale handles and draw counters.
 * RU: Вызвать GLES через общий индексный API. Проверить ориентацию, константы,
 * режимы семплера, повторную загрузку, устаревшие токены и счётчики вызовов.
 */
extern "C"
{
#include "../src/capi/graphics_acceleration.h"
}
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_target.h"
#include <cfloat>
#include <cstdlib>
#include <cstdio>
#include <cstring>


namespace
{

const Operand position = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex position / Позиция. */
const Operand uv = {AGAL_ATTRIBUTE, 1, IDENTITY};       /* Vertex UV / UV вершины. */
const Operand coordinate = {AGAL_CONSTANT, 2, IDENTITY}; /* Vertex constant vc2 / Константа vc2. */
const Operand varying = {AGAL_VARYING, 0, IDENTITY};    /* Stage link v0 / Связь v0. */
const Operand color = {AGAL_CONSTANT, 1, IDENTITY};     /* Fragment color fc1 / Цвет fc1. */
const Operand unused = {0, 0, 0};                      /* Padding / Заполнитель. */


/* EN: Bind the device's four position/UV vertices and fill the output index handle.
 * RU: Привязать четыре вершины с UV на устройстве и вернуть индексный буфер. */
bool square(FVM_GraphicsDevice *device, FVM_GraphicsHandle &indices)
{
    const unsigned long words[] = {
        0xbf800000UL, 0x3f800000UL, 0x3f000000UL, 0x3f800000UL, 0, 0,
        0x3f800000UL, 0x3f800000UL, 0x3f000000UL, 0x3f800000UL, 0x3f800000UL, 0,
        0x3f800000UL, 0xbf800000UL, 0x3f000000UL, 0x3f800000UL, 0x3f800000UL, 0x3f800000UL,
        0xbf800000UL, 0xbf800000UL, 0x3f000000UL, 0x3f800000UL, 0, 0x3f800000UL
    };
    const unsigned char order[] = {0, 0, 1, 0, 2, 0, 0, 0, 2, 0, 3, 0};
    unsigned char wire[sizeof(words) / sizeof(words[0]) * 4U];
    for (size_t byte = 0; byte < sizeof(wire); ++byte)
    {
        wire[byte] = static_cast<unsigned char>(words[byte / 4U] >> ((byte % 4U) * 8U));
    }
    FVM_GraphicsHandle vertices;
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 4, 6, &vertices) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, vertices, 0, 4, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 6, 1, &indices) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, indices, 0, 6, order, sizeof(order)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 0, vertices, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 1, vertices, 4, FVM_GRAPHICS_VERTEX_FLOAT_2) == FVM_OK);
    return true;
}


/* EN: Draw the square and compare every channel with the expected repeated color
 * or complete image. Allow one rounding step only when testing linear filtering.
 * RU: Нарисовать квадрат и сравнить каналы с заданным цветом либо полным кадром.
 * Допустить шаг округления только при проверке линейной фильтрации. */
bool frame(FVM_GraphicsDevice *device, FVM_GraphicsHandle indices,
    const unsigned char *expected, bool image = false, int tolerance = 0)
{
    unsigned char pixels[16];
    const unsigned long before = device->renderer.gles_draws;
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 2) == FVM_OK);
    CHECK(device->renderer.gles_draws == before + 1U);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (size_t byte = 0; byte < sizeof(pixels); ++byte)
    {
        const int difference = pixels[byte] - expected[image ? byte : byte % 4U];
        CHECK(std::abs(difference) <= tolerance);
    }
    return true;
}


/* EN: Debit units from the borrowed remainder. Deny a batch over the budget.
 * RU: Вычесть units из заимствованного остатка. При превышении отменить пакет. */
FVM_Result charge(void *state, size_t units)
{
    size_t &left = *static_cast<size_t *>(state);
    if (units > left)
    {
        return FVM_ERROR;
    }
    left -= units;
    return FVM_OK;
}


/* EN: Draw from an odd index offset to a new texture, then sample that texture
 * into a cleared backbuffer. The invalid prefix and cancelled batch must leave
 * the texture and counters unchanged. Expected contains the complete 2x2 image.
 * RU: Нарисовать с нечётного смещения индексов в новую текстуру и прочитать её
 * шейдером в очищенный буфер. Неверный префикс и отмена не меняют текстуру и
 * счётчики. В expected хранится весь кадр 2x2. */
bool renderTexture(FVM_GraphicsDevice *device, FVM_GraphicsHandle indices,
    const unsigned char *expected)
{
    const unsigned char order[] = {255,255, 0,0,1,0,2,0, 0,0,2,0,3,0};
    const unsigned char blank[16] = {};
    const FVM_RasterColor background = {17, 91, 23, 255};
    const unsigned long accelerated = device->renderer.gles_draws;
    const unsigned long fallback = device->renderer.cpu_draws;
    FVM_GraphicsHandle padded;
    FVM_GraphicsHandle target;
    unsigned char result[sizeof(blank)];
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 7, 1, &padded) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, padded, 0, 7, order, sizeof(order)) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 1, &target) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(device, target, 0, 0) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, padded, 0, 2) == FVM_INVALID_ARGUMENT);
    size_t budget = 2U;
    CHECK(fvm_graphics_device_draw_triangles_counted(device, padded, 1, 2, charge, &budget) == FVM_ERROR);
    CHECK(budget == 0U);
    CHECK(fvm_graphics_texture_read(device, target, 0, 0, result, sizeof(result)) == FVM_OK);
    CHECK(!std::memcmp(result, blank, sizeof(result)));
    CHECK(device->renderer.gles_draws == accelerated && device->renderer.cpu_draws == fallback);

    CHECK(fvm_graphics_device_draw_triangles(device, padded, 1, 2) == FVM_OK);
    CHECK(device->renderer.gles_draws == accelerated + 1U);
    CHECK(fvm_graphics_texture_bind(device, 0, target) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device, target, 0, 0, result, sizeof(result)) == FVM_OK);
    CHECK(!std::memcmp(result, expected, sizeof(result)));
    CHECK(fvm_graphics_device_set_render_back(device) == FVM_OK);
    CHECK(fvm_graphics_device_clear(device, background) == FVM_OK);
    CHECK(frame(device, indices, expected, true));
    CHECK(device->renderer.gles_draws == accelerated + 2U && device->renderer.cpu_draws == fallback);
    CHECK(fvm_graphics_texture_dispose(device, target) == FVM_OK);
    return true;
}


/* EN: The reference shader rejects this draw. Check that the backbuffer
 * retains the expected color and that neither counter advances.
 * RU: Эталонный шейдер отклоняет вызов. Перед следующим рисованием проверить
 * исходный цвет expected в буфере и оба счётчика. */
bool rejected(FVM_GraphicsDevice *device, FVM_GraphicsHandle indices, const unsigned char *expected)
{
    const unsigned long accelerated = device->renderer.gles_draws;
    const unsigned long fallback = device->renderer.cpu_draws;
    const FVM_RasterColor background = {expected[0], expected[1], expected[2], expected[3]};
    CHECK(fvm_graphics_device_clear(device, background) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 2) == FVM_INVALID_ARGUMENT);
    CHECK(device->renderer.gles_draws == accelerated && device->renderer.cpu_draws == fallback);
    unsigned char pixels[16];
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (size_t byte = 0; byte < sizeof(pixels); ++byte)
    {
        CHECK(pixels[byte] == expected[byte % 4U]);
    }
    return true;
}


/* EN: Reuse the compiled shader with new uniforms. Overflow must reject even
 * an intermediate result hidden behind SAT. A safe repeat resumes on GLES.
 * RU: Сменить константы скомпилированного шейдера. Даже промежуточное
 * переполнение до SAT должно отменять вызов. Исправленная пара идёт на GLES. */
bool arithmetic(FVM_GraphicsDevice *device, FVM_GraphicsHandle program, FVM_GraphicsHandle indices)
{
    const Operand temp = {AGAL_TEMP, 0, IDENTITY};
    const unsigned char background[] = {7, 47, 127, 255};
    const unsigned char red[] = {255, 0, 0, 255};
    const float safe[] = {2, 0, 0, 1};
    const float large[] = {1e30f, 0, 0, 1};
    const float maximum[] = {FLT_MAX, 0, 0, 1};
    Movie vertex;
    Movie fragment;
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, unused);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MUL, AGAL_TEMP, 0, AGAL_ALL, color, color);
    emit(&fragment, AGAL_SAT, AGAL_OUTPUT, 0, AGAL_ALL, temp, unused);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 1, 1, safe, 4) == FVM_OK);
    CHECK(frame(device, indices, red));
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 1, 1, large, 4) == FVM_OK);
    CHECK(rejected(device, indices, background));
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 1, 1, safe, 4) == FVM_OK);
    CHECK(frame(device, indices, red));
    begin(&fragment, 1);
    emit(&fragment, AGAL_ADD, AGAL_OUTPUT, 0, AGAL_ALL, color, color);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 1, 1, maximum, 4) == FVM_OK);
    CHECK(rejected(device, indices, background));
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_TEMP, 0, AGAL_ALL, color, unused);
    emit(&fragment, AGAL_DP3, AGAL_OUTPUT, 0, AGAL_ALL, temp, temp);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(rejected(device, indices, background));
    return true;
}


/* EN: A cross-face linear cube sample requires CPU face clamping. Switch to
 * nearest on the same program and check that GLES resumes on the next batch.
 * RU: Для линейной выборки из куба нужно ограничение по грани на CPU. Переключить
 * тот же шейдер на ближайший тексель и проверить возврат GLES в следующем пакете. */
bool cube(FVM_GraphicsDevice *device, FVM_GraphicsHandle program, FVM_GraphicsHandle indices)
{
    const unsigned char red[] = {255, 0, 0, 255};
    const float direction[] = {1, 0, 0, 1};
    const unsigned long accelerated = device->renderer.gles_draws;
    const unsigned long fallback = device->renderer.cpu_draws;
    FVM_GraphicsHandle texture;
    CHECK(fvm_graphics_texture_create(device, 1, 1, FVM_GRAPHICS_TEXTURE_CUBE, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, FVM_GRAPHICS_CUBE_POSITIVE_X, 0, red, sizeof(red)) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 2, texture) == FVM_OK);
    Movie vertex;
    Movie fragment;
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, unused);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, AGAL_XYZ, coordinate, unused);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, AGAL_ALL, varying, 2, 0, 1, 0, 0, 1);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 2, 1, direction, 4) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 2) == FVM_OK);
    CHECK(device->renderer.cpu_draws == fallback + 1U && device->renderer.gles_draws == accelerated);
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    unsigned char pixels[16];
    CHECK(fvm_graphics_device_readback(device, pixels, sizeof(pixels)) == FVM_OK);
    for (size_t offset = 0; offset < sizeof(pixels); offset += sizeof(red))
    {
        CHECK(!std::memcmp(pixels + offset, red, sizeof(red)));
    }
    FVM_GraphicsSamplerState state;
    CHECK(fvm_graphics_sampler_init(&state) == FVM_OK);
    CHECK(fvm_graphics_program_set_sampler_state(device, 2, &state) == FVM_OK);
    const unsigned char green[] = {0, 255, 0, 255};
    CHECK(fvm_graphics_texture_upload(device, texture, FVM_GRAPHICS_CUBE_POSITIVE_X, 0, green, sizeof(green)) == FVM_OK);
    CHECK(frame(device, indices, green));
    CHECK(device->renderer.cpu_draws == fallback + 1U);

    /* EN: A nonzero W cannot certify XYZ. Check a cache hit and an operand
     * that swizzles away the only nonzero component of a valid direction.
     * RU: Ненулевой W не гарантирует направление XYZ. Проверить тот же шейдер
     * и swizzle, исключающий единственную ненулевую компоненту. */
    const float zero[] = {0, 0, 0, 1};
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 2, 1, zero, 4) == FVM_OK);
    CHECK(rejected(device, indices, red));
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 2, 1, direction, 4) == FVM_OK);
    CHECK(frame(device, indices, green));
    const Operand yyyy = {AGAL_VARYING, 0, 85U};
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, AGAL_ALL, yyyy, 2, 0, 1, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(rejected(device, indices, red));
    return true;
}


/* EN: Replace stages and sampler contents on the same tokens. Require the device
 * to observe each edit without dropping accelerated execution.
 * RU: Заменить стадии и данные семплера на тех же токенах. Устройство должно
 * учитывать каждое изменение, сохраняя ускоренный режим. */
bool exercise(FVM_GraphicsDevice *device)
{
    const unsigned char pixels[] = {0,255,255,255, 0,0,255,255, 0,255,0,255, 255,0,0,255};
    const unsigned char yellow[] = {255,255,0,255, 255,255,0,255, 255,255,0,255, 255,255,0,255};
    const unsigned char average[] = {64,128,128,255};
    const float outside[] = {1.25f, 0.75f, 0, 1};
    const float center[] = {0.5f, 0.5f, 0, 1};
    const float cyan[] = {0, 1, 1, 1};
    const float blue[] = {0, 0, 1, 1};
    FVM_GraphicsHandle indices;
    FVM_GraphicsHandle texture;
    FVM_GraphicsHandle program;
    Movie vertex;
    Movie fragment;
    CHECK(square(device, indices));
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 0, texture) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, unused);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, AGAL_XY, uv, unused);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, AGAL_ALL, varying, 0, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(frame(device, indices, pixels, true));
    CHECK(renderTexture(device, indices, pixels));

    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, position, unused);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, AGAL_XY, coordinate, unused);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, AGAL_ALL, varying, 2, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 2, texture) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 2, 1, outside, 4) == FVM_OK);
    CHECK(frame(device, indices, pixels + 12));
    FVM_GraphicsSamplerState state;
    CHECK(fvm_graphics_sampler_init(&state) == FVM_OK);
    state.address_u = FVM_GRAPHICS_TEXTURE_REPEAT;
    CHECK(fvm_graphics_program_set_sampler_state(device, 2, &state) == FVM_OK);
    CHECK(frame(device, indices, pixels + 8));
    state.filter = FVM_GRAPHICS_TEXTURE_LINEAR;
    CHECK(fvm_graphics_program_set_sampler_state(device, 2, &state) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 2, 1, center, 4) == FVM_OK);
    CHECK(frame(device, indices, average, false, 1));
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 0, yellow, sizeof(yellow)) == FVM_OK);
    CHECK(frame(device, indices, yellow));
    CHECK(fvm_graphics_texture_dispose(device, texture) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device, indices, 0, 2) == FVM_NOT_FOUND);
    CHECK(device->renderer.gles_draws == 7U);
    unsigned char saved[sizeof(yellow)];
    CHECK(fvm_graphics_device_present(device) == FVM_OK);
    CHECK(fvm_graphics_device_readback(device, saved, sizeof(saved)) == FVM_OK);
    CHECK(!std::memcmp(saved, yellow, sizeof(saved)));

    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, color, unused);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 1, 1, cyan, 4) == FVM_OK);
    CHECK(frame(device, indices, pixels));
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 1, 1, blue, 4) == FVM_OK);
    CHECK(frame(device, indices, pixels + 4));
    CHECK(device->renderer.cpu_draws == 0U);
    return arithmetic(device, program, indices) && cube(device, program, indices);
}

}


/* EN: Admit software GLES for this test only. Skip if no verified provider.
 * RU: Допустить программный GLES в этом тесте. Пропустить без проверенного драйвера. */
int main()
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    if (fvm_graphics_device_config_init(&config) != FVM_OK ||
        fvm_graphics_device_create_cpu(&config, &device) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    fvm_graphics_accelerate(device, FVM_STAGE3D_ALLOW_SOFTWARE_GL);
    if (!device->renderer.gles)
    {
        std::printf("SKIP GLES sampler: %s\n", device->renderer.status);
        fvm_graphics_device_destroy(device);
        return 77;
    }
    const bool success = exercise(device);
    std::printf("%s GLES sampler: %s, %lu GLES, %lu CPU\n", success ? "PASS" : "FAIL",
        device->renderer.renderer, device->renderer.gles_draws, device->renderer.cpu_draws);
    if (!success)
    {
        std::fprintf(stderr, "%s\n", device->renderer.status);
    }
    fvm_graphics_device_destroy(device);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
