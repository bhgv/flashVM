/* Copyright (c) 2026 bhgv
 * EN: AGAL2 fragment constant boundaries, bank isolation, draw and context loss.
 * RU: Границы констант фрагмента AGAL2, изоляция банков, вывод и потеря.
 */
#include "flashvm/graphics_draw.h"
#include "graphics_program_fixture.h"
#include <float.h>
#include <stdlib.h>

static const Operand zero = {0, 0, 0};
static const Operand va = {0, 0, 228};

static FVM_Result admit(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, const Movie *vertex, const Movie *fragment)
{
    return fvm_graphics_program_upload_options(d, h, vertex->data, vertex->size,
        fragment->data, fragment->size, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}

static FVM_Result write_fc(FVM_GraphicsDevice *d, unsigned int first, unsigned int count,
    const float *values, size_t n)
{
    return fvm_graphics_program_set_constants_options(d, FVM_GRAPHICS_SHADER_FRAGMENT,
        first, count, values, n, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}

static void fragment(Movie *m, unsigned int version, unsigned int reg)
{
    Operand c = {1, 0, 228};
    c.reg = (unsigned char)reg;
    begin(m, 1);
    m->data[1] = (unsigned char)version;
    emit(m, 0, 3, 0, 15, c, zero);
}

static int cases(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, const Movie *vertex)
{
    Movie frag;
    unsigned int version, i;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    for (i = 0; i < 65; ++i)
    {
        input.constants[i][0] = (float)i;
    }
    for (version = 1; version <= 2; ++version)
    {
        for (i = 0; i < 65; ++i)
        {
            FVM_Result expected = i < (version == 1 ? 28U : 64U) ?
                FVM_OK : FVM_INVALID_ARGUMENT;
            fragment(&frag, 1, 0);
            CHECK(upload(d, h, vertex, &frag) == FVM_OK);
            fragment(&frag, version, i);
            CHECK(admit(d, h, vertex, &frag) == expected);
            CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK &&
                output.output[0] == (expected == FVM_OK ? (float)i : 0));
        }
    }
    /* EN: Matrix base 60 has four rows, base 61 crosses the bank.
     * RU: Матрица с 60 имеет четыре строки, с 61 выходит за банк. */
    {
        const Operand c0 = {1, 0, 228};
        Operand row = {1, 60, 228};
        begin(&frag, 1);
        frag.data[1] = 2;
        emit(&frag, 24, 3, 0, 15, c0, row);
        CHECK(admit(d, h, vertex, &frag) == FVM_OK);
        frag.data[7 + 16] = 61;
        CHECK(admit(d, h, vertex, &frag) == FVM_INVALID_ARGUMENT);
        input.constants[0][0] = 2;
        CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK &&
            output.output[0] == 120 && output.output[3] == 126);
    }
    return 1;
}

static int output_is(FVM_GraphicsDevice *d, const float *expected)
{
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    input.constants[63][0] = 99; /* Bound bank, not caller value / Банк, не вход. */
    CHECK(fvm_graphics_program_run_bound(d, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK);
    CHECK(memcmp(expected, output.output, 4 * sizeof(float)) == 0);
    return 1;
}

/* EN: Full viewport clip-space triangle, little-endian binary32.
 * RU: Треугольник на весь viewport, little-endian binary32. */
static int draw(FVM_GraphicsDevice *d)
{
    const unsigned long words[] = {0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char indices[] = {0,0,1,0,2,0};
    unsigned char wire[48], pixels[64];
    FVM_GraphicsHandle vb, ib;
    FVM_RasterColor black = {0,0,0,0};
    unsigned int i, b;
    for (i = 0; i < 12; ++i)
    {
        for (b = 0; b < 4; ++b)
        {
            wire[i * 4 + b] = (unsigned char)(words[i] >> (8 * b));
        }
    }
    CHECK(fvm_graphics_device_configure(d, 4, 4) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 4, &vb) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d, FVM_GRAPHICS_BUFFER_INDEX_U16, 3, 1, &ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d, vb, 0, 3, wire, sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d, ib, 0, 3, indices, sizeof(indices)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d, 0, vb, 0, FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_device_clear(d, black) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d, ib, 0, 1) == FVM_OK);
    CHECK(fvm_graphics_device_present(d) == FVM_OK);
    CHECK(fvm_graphics_device_readback(d, pixels, sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); i += 4)
    {
        CHECK(pixels[i] == 64 && pixels[i+1] == 128 && pixels[i+2] == 191 && pixels[i+3] == 255);
    }
    return 1;
}

static int test(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d = NULL;
    FVM_GraphicsHandle h;
    Movie vertex, frag;
    float values[] = {0.25f,0.5f,0.75f,1.0f};
    float zeros[] = {0,0,0,0};
    float bad[] = {0.5f,0.5f,0.5f,0.5f,1,1,1,1};
    volatile float overflow = FLT_MAX;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &d) == FVM_OK);
    CHECK(fvm_graphics_program_create(d, &h) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, 0, 3, 0, 15, va, zero);
    CHECK(cases(d, h, &vertex));
    fragment(&frag, 2, 63);
    /* Write before bind. / Запись до привязки. */
    CHECK(write_fc(d, 63, 1, values, 4) == FVM_OK);
    CHECK(write_fc(d, 64, 0, NULL, 0) == FVM_OK);
    CHECK(write_fc(d, 64, 1, values, 4) == FVM_INVALID_ARGUMENT);
    CHECK(write_fc(d, 63, 2, bad, 8) == FVM_INVALID_ARGUMENT);
    CHECK(write_fc(d, 63, 1, values, 3) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_set_constants(d, FVM_GRAPHICS_SHADER_FRAGMENT, 63, 1, zeros, 4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_set_constants_options(d, FVM_GRAPHICS_SHADER_FRAGMENT, 63, 1,
        zeros, 4, FVM_GRAPHICS_PROGRAM_FP13_WRAP) == FVM_INVALID_ARGUMENT);
    CHECK(admit(d, h, &vertex, &frag) == FVM_OK && fvm_graphics_program_bind(d, h) == FVM_OK);
    CHECK(output_is(d, values));
    overflow += overflow;
    bad[7] = overflow;
    CHECK(write_fc(d, 62, 2, bad, 8) == FVM_INVALID_ARGUMENT && output_is(d, values));
    fragment(&frag, 2, 62);
    CHECK(admit(d, h, &vertex, &frag) == FVM_OK && output_is(d, zeros));
    /* Rebind a legacy shader, then revert: extended bank remains private.
     * Переключение на старый шейдер не стирает расширенный банк. */
    fragment(&frag, 1, 27);
    CHECK(upload(d, h, &vertex, &frag) == FVM_OK && output_is(d, zeros));
    fragment(&frag, 2, 63);
    CHECK(admit(d, h, &vertex, &frag) == FVM_OK && output_is(d, values));
    CHECK(draw(d));
    CHECK(fvm_graphics_device_lose(d) == FVM_OK && write_fc(d, 63, 1, values, 4) == FVM_ERROR);
    CHECK(fvm_graphics_device_restore(d) == FVM_OK && fvm_graphics_program_create(d, &h) == FVM_OK);
    CHECK(admit(d, h, &vertex, &frag) == FVM_OK && fvm_graphics_program_bind(d, h) == FVM_OK && output_is(d, zeros));
    fvm_graphics_device_destroy(d);
    CHECK(fvm_graphics_device_create_cpu(&config, &d) == FVM_OK);
    d->constrained_profile = 1;
    CHECK(write_fc(d, 63, 1, values, 4) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_set_constants(d, FVM_GRAPHICS_SHADER_FRAGMENT, 27, 1, values, 4) == FVM_OK);
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 fc0..63: 130 version/register cases, matrix rows, bank bounds/rollback, raster pixels and loss");
    return 1;
}

int main(void)
{
    return test() ? EXIT_SUCCESS : EXIT_FAILURE;
}
