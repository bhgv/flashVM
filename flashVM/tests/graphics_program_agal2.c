/* Copyright (c) 2026 bhgv
 * EN: Native AGAL2 temporary banks, version gates and transactional rollback.
 * RU: Нативные временные банки AGAL2, допуск версии и транзакционный откат.
 */
#include "graphics_tex_wire_fixture.h"
#include "graphics_relative_wire_fixture.h"
#include <stdlib.h>

static const Operand zero = {0, 0, 0};
static const Operand va = {0, 0, 228};
static const Operand fc = {1, 0, 228};
static const Operand v = {4, 0, 228};

/* EN: Wire facts are independent of the decoder bank and version constants.
 * RU: Поля формата независимы от констант декодера. */
static void stage(Movie *m, unsigned int id, unsigned int version, unsigned int reg, unsigned int mask)
{
    Operand temp = {2, 0, 228};
    temp.reg = (unsigned char)reg;
    begin(m, id);
    m->data[1] = (unsigned char)version;
    emit(m, 0, 2, reg, mask, id ? fc : va, zero);
    emit(m, 0, 3, 0, 15, temp, zero);
}

static FVM_Result admit(FVM_GraphicsDevice *d, FVM_GraphicsHandle h,
    const Movie *vertex, const Movie *fragment)
{
    return fvm_graphics_program_upload_options(d, h, vertex->data, vertex->size,
        fragment->data, fragment->size, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}

static int check_output(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, unsigned int id)
{
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    unsigned int lane;
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    for (lane = 0; lane < 4; ++lane)
    {
        input.attributes[0][lane] = (float)(lane + 1U);
        input.constants[0][lane] = (float)(lane + 5U);
    }
    CHECK(fvm_graphics_program_run(d, h, (FVM_GraphicsShaderStage)id, &input, &output) == FVM_OK);
    for (lane = 0; lane < 4; ++lane)
    {
        CHECK(output.output[lane] == (float)(lane + (id ? 5U : 1U)));
    }
    return 1;
}

static int matrix(FVM_GraphicsDevice *d, FVM_GraphicsHandle h)
{
    Movie movies[2];
    unsigned int id, version, reg;
    for (id = 0; id < 2; ++id)
    {
        for (version = 1; version <= 3; ++version)
        {
            for (reg = 0; reg <= 26; ++reg)
            {
                FVM_Result expected;
                stage(&movies[0], 0, 1, 0, 15);
                stage(&movies[1], 1, 1, 0, 15);
                CHECK(upload(d, h, &movies[0], &movies[1]) == FVM_OK);
                stage(&movies[id], id, version, reg, 15);
                expected = version == 3 ? FVM_UNSUPPORTED :
                    (reg >= (version == 1 ? 8U : 26U) ? FVM_INVALID_ARGUMENT : FVM_OK);
                CHECK(admit(d, h, &movies[0], &movies[1]) == expected);
                CHECK(check_output(d, h, id));
                CHECK(upload(d, h, &movies[0], &movies[1]) ==
                    (version == 1 ? expected : FVM_UNSUPPORTED));
                CHECK(check_output(d, h, id));
                if (version == 2 && reg < 26)
                {
                    /* One unwritten lane is rejected even on a formerly valid pair.
                     * Одна незаписанная компонента отклоняется. */
                    stage(&movies[id], id, version, reg, 7);
                    CHECK(admit(d, h, &movies[0], &movies[1]) == FVM_INVALID_ARGUMENT);
                    CHECK(check_output(d, h, id));
                }
            }
        }
    }
    return 1;
}

static int emit_source(FVM_GraphicsDevice *d, FVM_GraphicsHandle h,
    unsigned int stage_id, FVM_GraphicsShaderDialect dialect, const char *path)
{
    char *source;
    size_t count = 0, actual = 0;
    FILE *file;
    CHECK(fvm_graphics_program_glsl(d, h, (FVM_GraphicsShaderStage)stage_id, dialect,
        NULL, 0, &count) == FVM_OK);
    source = (char *)malloc(count);
    CHECK(source != NULL);
    CHECK(fvm_graphics_program_glsl(d, h, (FVM_GraphicsShaderStage)stage_id, dialect,
        source, count, &actual) == FVM_OK && actual == count);
    CHECK(strstr(source, "fvm_t25") != NULL && strstr(source, "fvm_t26") == NULL);
    if (path)
    {
        file = fopen(path, "wb");
        CHECK(file != NULL && fwrite(source, 1, count - 1, file) == count - 1);
        CHECK(fclose(file) == 0);
    }
    free(source);
    return 1;
}

/* EN: Use high vt as a relative index and high ft as a texture coordinate.
 * The existing independent Mesa pixel oracle can draw this shader pair.
 * RU: Высокий vt — индекс vc, высокий ft — координата текстуры.
 * Прежний независимый эталон Mesa может отрисовать эту пару. */
static int render_pair(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, int argc, char **argv)
{
    static const Operand high = {2, 25, 228};
    static const Operand extended = {1, 63, 228};
    static const Operand index = {1, 245, 228};
    static const Operand index_w = {1, 245, 255};
    static const Operand index_x = {1, 245, 0};
    static const Operand row = {1, 246, 228};
    Movie vertex, fragment, bad;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    FVM_GraphicsShaderConstantBank bank;
    FVM_GraphicsHandle texture;
    unsigned int mode, i;
    const unsigned char pixels[] = {17,19,23,255,64,96,128,255,31,37,41,255,43,47,53,255};
    begin(&vertex, 0);
    vertex.data[1] = 2;
    emit(&vertex, 0, 2, 25, 8, index, zero);
    emit(&vertex, 24, 3, 0, 15, va, fc);
    relative(&vertex, 1, 2, 25, 3, 0);
    emit(&vertex, 30, 0, 0, 0, index_w, index_x);
    emit(&vertex, 1, 4, 0, 15, fc, fc);
    /* Add vc1, which remains zero in both CPU and Mesa. */
    vertex.data[vertex.size - 8] = 1;
    emit(&vertex, 32, 0, 0, 0, zero, zero);
    emit(&vertex, 0, 4, 0, 15, row, zero);
    emit(&vertex, 33, 0, 0, 0, zero, zero);
    begin(&fragment, 1);
    fragment.data[1] = 2;
    emit(&fragment, 1, 2, 25, 15, v, extended);
    emit_tex(&fragment, 3, 0, 15, high, 0, 0, 0, 0, 0, 0);
    CHECK(admit(d, h, &vertex, &fragment) == FVM_OK);
    bad = vertex;
    bad.data[7 + 24 + 16] = 26;
    CHECK(admit(d, h, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = fragment;
    bad.data[7 + 24] = 34; /* Reserved opcode / Зарезервированный код. */
    CHECK(admit(d, h, &vertex, &bad) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_create(d, 2, 2, 1, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(d, texture, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(d, 0, texture) == FVM_OK);
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    input.attributes[0][3] = 1;
    input.constants[0][0] = 0.75f;
    input.constants[0][1] = 0.25f;
    input.constants[0][3] = 1;
    input.constants[63][0] = -0.5f;
    memset(&bank, 0, sizeof(bank));
    bank.struct_size = sizeof(bank);
    memcpy(bank.rows[0], input.constants[0], sizeof(bank.rows[0]));
    bank.rows[245][3] = 246;
    for (i = 0; i < 4; ++i)
    {
        bank.rows[246 + i][i] = 1;
    }
    CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_VERTEX, &input, &output) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_run_extended(d, h, FVM_GRAPHICS_SHADER_VERTEX, &input, &bank, &output) == FVM_OK);
    CHECK(output.output[3] == 1);
    memcpy(input.varyings, output.varyings, sizeof(input.varyings));
    CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK);
    for (i = 0; i < 4; ++i)
    {
        CHECK((int)(output.output[i] * 255.0f + 0.5f) == pixels[i]);
    }
    /* Change only the comparison; preserve the relative matrix index.
     * Меняем только сравнение, не индекс матрицы. */
    bank.rows[245][0] = 247;
    CHECK(fvm_graphics_program_run_extended(d, h, FVM_GRAPHICS_SHADER_VERTEX, &input, &bank, &output) == FVM_OK);
    memcpy(input.varyings, output.varyings, sizeof(input.varyings));
    CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK);
    for (i = 0; i < 4; ++i)
    {
        CHECK((int)(output.output[i] * 255.0f + 0.5f) == pixels[4+i]);
    }
    for (mode = 0; mode < 2; ++mode)
    {
        FVM_GraphicsShaderDialect dialect = mode ? FVM_GRAPHICS_ESSL_100 : FVM_GRAPHICS_GLSL_120;
        CHECK(emit_source(d, h, 0, dialect, argc == 5 ? argv[1 + mode * 2] : NULL));
        CHECK(emit_source(d, h, 1, dialect, argc == 5 ? argv[2 + mode * 2] : NULL));
    }
    return 1;
}

static int test(int argc, char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d = NULL;
    FVM_GraphicsHandle h;
    Movie vertex, fragment;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &d) == FVM_OK);
    CHECK(fvm_graphics_program_create(d, &h) == FVM_OK);
    CHECK(matrix(d, h));
    CHECK(render_pair(d, h, argc, argv));
    fvm_graphics_device_destroy(d);
    CHECK(fvm_graphics_device_create_cpu(&config, &d) == FVM_OK);
    d->constrained_profile = 1;
    CHECK(fvm_graphics_program_create(d, &h) == FVM_OK);
    stage(&vertex, 0, 1, 0, 15);
    stage(&fragment, 1, 1, 0, 15);
    CHECK(upload(d, h, &vertex, &fragment) == FVM_OK);
    stage(&vertex, 0, 2, 0, 15);
    CHECK(admit(d, h, &vertex, &fragment) == FVM_UNSUPPORTED);
    CHECK(check_output(d, h, 0));
    stage(&vertex, 0, 1, 0, 15);
    stage(&fragment, 1, 2, 0, 15);
    CHECK(admit(d, h, &vertex, &fragment) == FVM_UNSUPPORTED);
    CHECK(check_output(d, h, 1));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 162 version/register cases, 52 lane failures, high relative/tex CPU and GLSL, constrained rollback");
    return 1;
}

int main(int argc, char **argv)
{
    return (argc == 1 || argc == 5) && test(argc, argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
