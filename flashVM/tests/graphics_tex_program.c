/* Copyright (c) 2026 bhgv
 * EN: AGAL1 sampler wire validation, bound textures, masked writes and rollback.
 * RU: Проверка wire AGAL1 sampler, привязок текстур, масок записи и отката.
 */
#include "graphics_program_fixture.h"
#include "flashvm/graphics_sampler.h"
#include <math.h>
#include <stdlib.h>


static const Operand Position = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex position / Позиция. */
static const Operand UV = {AGAL_VARYING, 0, IDENTITY}; /* Texture coordinate / Координаты. */
static const Operand Unused = {0, 0, 0}; /* Zero second source / Нулевой источник. */
static const Operand FS7 = {AGAL_SAMPLER, 7, 0}; /* Distinct sampler operand / Источник sampler. */


/* EN: Emit a linked pair whose vertex stage writes only the XY sampled lanes.
 * The sampler source uses the distinct AGAL1 wire fields, not source swizzle.
 * RU: Выдать связанную пару; вершина пишет только XY для выборки.
 * Источник sampler использует отдельные wire-поля AGAL1, не swizzle. */
static void pair(Movie *vertex, Movie *fragment, unsigned char wrap, unsigned char filter)
{
    begin(vertex, 0);
    emit(vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, Position, Unused);
    emit(vertex, AGAL_MOV, AGAL_VARYING, 0, 3U, Position, Unused);
    begin(fragment, 1);
    emit(fragment, AGAL_TEX, AGAL_OUTPUT, 0, AGAL_ALL, UV, FS7);
    fragment->data[AGAL_HEADER_BYTES + 22U] = (unsigned char)(wrap << 4);
    fragment->data[AGAL_HEADER_BYTES + 23U] = (unsigned char)(filter << 4);
}


/* EN: Compare all lanes in byte-scale units with binary32 rounding tolerance.
 * RU: Сверить четыре компоненты в шкале байта с допуском binary32. */
static int color(const FVM_GraphicsShaderOutputs *out, double r, double g, double b, double a)
{
    CHECK(!out->discarded);
    CHECK(fabs(out->output[0] * 255.0 - r) < 0.0001);
    CHECK(fabs(out->output[1] * 255.0 - g) < 0.0001);
    CHECK(fabs(out->output[2] * 255.0 - b) < 0.0001);
    CHECK(fabs(out->output[3] * 255.0 - a) < 0.0001);
    return 1;
}


/* EN: Exercise same-device binding and shader sampling, including failures.
 * Devices are borrowed; the caller destroys everything on any exit.
 * RU: Проверить привязку своего устройства и выборку шейдера, включая ошибки.
 * Устройства заимствованы; вызывающий освобождает всё при любом исходе. */
static int run(FVM_GraphicsDevice *device, FVM_GraphicsDevice *other)
{
    FVM_GraphicsHandle program;
    FVM_GraphicsHandle texture;
    FVM_GraphicsHandle cube;
    FVM_GraphicsHandle raw;
    FVM_GraphicsHandle got;
    FVM_GraphicsHandle none = {NULL, 0};
    FVM_GraphicsShaderInputs in;
    FVM_GraphicsShaderOutputs out;
    FVM_GraphicsShaderOutputs before;
    Movie vertex;
    Movie fragment;
    Movie bad;
    unsigned int i;
    char glsl[8] = "keep";
    size_t required = 123U;
    const unsigned char pixels[16] = {255,0,0,255, 0,255,0,64, 0,0,255,128, 255,255,255,0};
    const unsigned char mip[] = {99,77,55,33};
    const unsigned int fields[] = {18U, 21U, 22U, 23U, 23U};
    const unsigned char options[] = {1U, 32U, 1U, 1U, 32U};
    memset(&in, 0, sizeof(in));
    memset(&out, 0, sizeof(out));
    in.struct_size = sizeof(in);
    out.struct_size = sizeof(out);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 1, mip, sizeof(mip)) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 1, &cube) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 4, &raw) == FVM_OK);
    pair(&vertex, &fragment, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    before = out;
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_NOT_FOUND);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    CHECK(fvm_graphics_texture_bind(device, 7, texture) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 8, texture) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_bind(device, 7, raw) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_bind(other, 7, texture) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_get_binding(device, 7, &got) == FVM_OK);
    CHECK(got.owner == texture.owner && got.token == texture.token);
    in.varyings[0][0] = 0.75f;
    in.varyings[0][1] = 0.25f;
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(color(&out, 0, 255, 0, 64));
    CHECK(fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_FRAGMENT,
        FVM_GRAPHICS_GLSL_120, glsl, sizeof(glsl), &required) == FVM_UNSUPPORTED);
    CHECK(required == 123U && strcmp(glsl, "keep") == 0);
    for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        bad = fragment;
        bad.data[AGAL_HEADER_BYTES + fields[i]] = options[i];
        CHECK(upload(device, program, &vertex, &bad) == FVM_UNSUPPORTED);
    }
    bad = fragment;
    bad.data[AGAL_HEADER_BYTES + 16U] = 8U;
    CHECK(upload(device, program, &vertex, &bad) == FVM_INVALID_ARGUMENT);
    bad = fragment;
    bad.data[AGAL_HEADER_BYTES + 11U] = REVERSE;
    CHECK(upload(device, program, &vertex, &bad) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(color(&out, 0, 255, 0, 64));
    pair(&vertex, &fragment, 1, 1);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    in.varyings[0][0] = -1.0f;
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(color(&out, 127.5, 127.5, 0, 159.5));
    before = out;
    CHECK(fvm_graphics_texture_bind(device, 7, cube) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    pair(&vertex, &fragment, 0, 0);
    fragment.data[AGAL_HEADER_BYTES + 21U] = 16U;
    /* EN: Cube reads XYZ, whereas the old vertex only supplied XY.
     * RU: Cube читает XYZ, старая вершина задала только XY. */
    CHECK(upload(device, program, &vertex, &fragment) == FVM_INVALID_ARGUMENT);
    vertex.data[AGAL_HEADER_BYTES + AGAL_RECORD_BYTES + 6U] = AGAL_XYZ;
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, cube, 5, 0, pixels, sizeof(pixels)) == FVM_OK);
    in.varyings[0][0] = 0.5f;
    in.varyings[0][1] = 0.5f;
    in.varyings[0][2] = -1.0f;
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(color(&out, 255, 0, 0, 255));
    before = out;
    CHECK(fvm_graphics_texture_bind(device, 7, texture) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    CHECK(fvm_graphics_texture_bind(device, 7, cube) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 0, cube) == FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device, cube) == FVM_OK);
    CHECK(fvm_graphics_texture_get_binding(device, 7, &got) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_get_binding(device, 0, &got) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_bind(device, 7, cube) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_bind(device, 7, texture) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 7, none) == FVM_OK);
    CHECK(fvm_graphics_texture_get_binding(device, 7, &got) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_bind(device, 7, texture) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_texture_get_binding(device, 7, &got) == FVM_ERROR);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_texture_get_binding(device, 7, &got) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_bind(device, 7, texture) == FVM_INVALID_ARGUMENT);
    puts("GraphicsTexProgram AGAL1 sampler wire, live binding, exact samples and rollback: PASS");
    return 1;
}


/* EN: Run the fixture with independent owner devices, clean all resources.
 * RU: Выполнить тест с независимыми устройствами; освободить все ресурсы. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    int ok = fvm_graphics_device_config_init(&config) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &other) == FVM_OK && run(device, other);
    if (device)
    {
        fvm_graphics_device_destroy(device);
    }
    if (other)
    {
        fvm_graphics_device_destroy(other);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
