/* Copyright (c) 2026 bhgv
 * EN: AGAL2 vertex constant admission, safe explicit/bound reads, draw and loss.
 * RU: Допуск констант вершин AGAL2, безопасное чтение, вывод и потеря.
 */
#include "flashvm/graphics_draw.h"
#include "graphics_relative_wire_fixture.h"
#include <stdlib.h>


static const Operand zero = {0, 0, 0};     /* Unused operand / Не используется. */
static const Operand va = {0, 0, 228};     /* Position / Позиция. */
static const Operand fc = {1, 0, 228};     /* Color / Цвет. */


/* EN: Upload a pair using the native opt-in. The device retains its own IR.
 * RU: Загрузить пару с нативным флагом; устройство сохраняет свой IR. */
static FVM_Result admit(FVM_GraphicsDevice *d, FVM_GraphicsHandle h,
    const Movie *vertex, const Movie *fragment)
{
    return fvm_graphics_program_upload_options(d, h, vertex->data, vertex->size,
        fragment->data, fragment->size, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}


/* EN: Encode one exact version and source register in a vertex stage.
 * RU: Кодировать точную версию и регистр источника в стадии вершины. */
static void vertex(Movie *m, unsigned int version, unsigned int reg)
{
    Operand c = {1, 0, 228};
    c.reg = (unsigned char)reg;
    begin(m, 0);
    m->data[1] = (unsigned char)version;
    emit(m, 0, 3, 0, 15, c, zero);
}


/* EN: Run the wire-index/profile matrix with independent numeric limits.
 * Verify old record bounds and unchanged result if the supplied bank is short.
 * RU: Матрица wire-индексов и профилей с независимыми пределами;
 * проверить границы старой записи и сохранение результата при отказе. */
static int matrix(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, const Movie *fragment)
{
    Movie vert;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output, saved;
    FVM_GraphicsShaderConstantBank bank;
    unsigned int version, i;
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    memset(&bank, 0, sizeof(bank));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    bank.struct_size = sizeof(bank);
    for (i = 0; i < 250; ++i)
    {
        bank.rows[i][0] = (float)i + 1;
    }
    for (i = 0; i < 128; ++i)
    {
        input.constants[i][0] = (float)i + 2;
    }
    for (version = 1; version <= 2; ++version)
    {
        for (i = 0; i <= 250; ++i)
        {
            FVM_Result expected = i < (version == 1 ? 128U : 250U) ? FVM_OK : FVM_INVALID_ARGUMENT;
            vertex(&vert, 1, 0);
            CHECK(upload(d, h, &vert, fragment) == FVM_OK);
            vertex(&vert, version, i);
            CHECK(admit(d, h, &vert, fragment) == expected);
            CHECK(fvm_graphics_program_run_extended(d, h, FVM_GRAPHICS_SHADER_VERTEX,
                &input, &bank, &output) == FVM_OK);
            CHECK(output.output[0] == (expected == FVM_OK ? (float)i + 1 : 1));
            saved = output;
            if (expected == FVM_OK && i >= 128)
            {
                CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_VERTEX,
                    &input, &output) == FVM_INVALID_ARGUMENT && !memcmp(&saved, &output, sizeof(output)));
            }
            else
            {
                CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_VERTEX,
                    &input, &output) == FVM_OK && output.output[0] == (expected == FVM_OK ? (float)i + 2 : 2));
            }
        }
    }
    /* EN: A struct_size mismatch is transactional. / Неверный размер транзакционен. */
    saved = output;
    bank.struct_size = sizeof(bank) - 1;
    CHECK(fvm_graphics_program_run_extended(d, h, FVM_GRAPHICS_SHADER_VERTEX,
        &input, &bank, &output) == FVM_INVALID_ARGUMENT && !memcmp(&saved, &output, sizeof(output)));
    CHECK(fvm_graphics_program_run_extended(d, h, FVM_GRAPHICS_SHADER_VERTEX,
        &input, NULL, &output) == FVM_INVALID_ARGUMENT && !memcmp(&saved, &output, sizeof(output)));
    return 1;
}


/* EN: Verify indirect address gate, per-row matrix bounds and high-index GLSL.
 * RU: Проверить косвенный допуск, границы строк матрицы и GLSL. */
static int relative_cases(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, const Movie *fragment)
{
    Movie vert;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output, saved;
    FVM_GraphicsShaderConstantBank bank;
    unsigned int i, ver;
    char source[8192];
    size_t n;
    Operand row = {1, 246, 228};
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    memset(&bank, 0, sizeof(bank));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    bank.struct_size = sizeof(bank);
    for (i = 0; i < 250; ++i)
    {
        bank.rows[i][0] = (float)i;
    }
    input.attributes[0][0] = 2;
    begin(&vert, 0);
    vert.data[1] = 2;
    emit(&vert, 24, 3, 0, 15, va, row);
    CHECK(admit(d, h, &vert, fragment) == FVM_OK);
    vert.data[7 + 16] = 247;
    CHECK(admit(d, h, &vert, fragment) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_run_extended(d, h, FVM_GRAPHICS_SHADER_VERTEX,
        &input, &bank, &output) == FVM_OK && output.output[0] == 492 && output.output[3] == 498);
    CHECK(fvm_graphics_program_glsl(d, h, FVM_GRAPHICS_SHADER_VERTEX, FVM_GRAPHICS_GLSL_120,
        source, sizeof(source), &n) == FVM_OK && strstr(source, "fvm_vc249") != NULL);
    for (ver = 1; ver <= 2; ++ver)
    {
        begin(&vert, 0);
        vert.data[1] = (unsigned char)ver;
        emit(&vert, 0, 3, 0, 15, fc, zero);
        relative(&vert, 0, 0, 0, 0, 1);
        CHECK(admit(d, h, &vert, fragment) == FVM_OK);
        for (i = 126; i <= 249; ++i)
        {
            input.attributes[0][0] = (float)i + 0.75f;
            saved = output;
            CHECK(fvm_graphics_program_run_extended(d, h, FVM_GRAPHICS_SHADER_VERTEX, &input,
                &bank, &output) == (i + 1 < (ver == 1 ? 128U : 250U) ? FVM_OK : FVM_INVALID_ARGUMENT));
            if (i + 1 < (ver == 1 ? 128U : 250U))
            {
                CHECK(output.output[0] == (float)(i + 1));
            }
            else
            {
                CHECK(!memcmp(&saved, &output, sizeof(output)));
            }
            saved = output;
            if (i >= 127)
            {
                CHECK(fvm_graphics_program_run(d, h, FVM_GRAPHICS_SHADER_VERTEX,
                    &input, &output) == FVM_INVALID_ARGUMENT && !memcmp(&saved, &output, sizeof(output)));
            }
        }
        CHECK(fvm_graphics_program_glsl(d, h, FVM_GRAPHICS_SHADER_VERTEX, FVM_GRAPHICS_ESSL_100,
            source, sizeof(source), &n) == FVM_OK &&
            strstr(source, ver == 1 ? "fvm_vc[128]" : "fvm_vc[250]") != NULL);
    }
    return 1;
}


/* EN: Verify high vc bank in the actual indexed CPU draw path.
 * RU: Проверить высокий банк vc при настоящем индексированном выводе CPU. */
static int draw(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, const Movie *fragment)
{
    const unsigned long words[] = {0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char indices[] = {0,0,1,0,2,0};
    const float color[] = {0.25f,0.5f,0.75f,1};
    const float scale[] = {1,1,1,1};
    Operand high = {1, 249, 228};
    Movie vert;
    unsigned char wire[48], pixels[64];
    FVM_GraphicsHandle vb, ib;
    FVM_RasterColor black = {0,0,0,0};
    unsigned int i,b;
    begin(&vert, 0);
    vert.data[1] = 2;
    emit(&vert, 3, 3, 0, 15, va, high);
    CHECK(admit(d, h, &vert, fragment) == FVM_OK && fvm_graphics_program_bind(d, h) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants_options(d, FVM_GRAPHICS_SHADER_VERTEX, 249, 1,
        scale, 4, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d, FVM_GRAPHICS_SHADER_FRAGMENT, 0, 1, color, 4) == FVM_OK);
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


/* EN: Exercise bound bank extension, previous setter gate and context lifetime.
 * RU: Проверить расширенный связанный банк, прежний setter и жизненный цикл. */
static int test(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d = NULL;
    FVM_GraphicsHandle h;
    Movie vert, frag;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    const float values[] = {1,2,3,4};
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &d) == FVM_OK);
    CHECK(fvm_graphics_program_create(d, &h) == FVM_OK);
    begin(&frag, 1);
    emit(&frag, 0, 3, 0, 15, fc, zero);
    CHECK(matrix(d, h, &frag) && relative_cases(d, h, &frag) && draw(d, h, &frag));
    vertex(&vert, 2, 249);
    CHECK(admit(d, h, &vert, &frag) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants_options(d, FVM_GRAPHICS_SHADER_VERTEX, 249, 1,
        values, 4, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants_options(d, FVM_GRAPHICS_SHADER_VERTEX, 250, 0,
        NULL, 0, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants_options(d, FVM_GRAPHICS_SHADER_VERTEX, 250, 1,
        values, 4, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_set_constants(d, FVM_GRAPHICS_SHADER_VERTEX, 249, 1, values, 4) == FVM_INVALID_ARGUMENT);
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    CHECK(fvm_graphics_program_run_bound(d, FVM_GRAPHICS_SHADER_VERTEX, &input, &output) == FVM_OK &&
        !memcmp(output.output, values, sizeof(values)));
    CHECK(fvm_graphics_device_lose(d) == FVM_OK && fvm_graphics_device_restore(d) == FVM_OK);
    CHECK(fvm_graphics_program_create(d, &h) == FVM_OK && admit(d, h, &vert, &frag) == FVM_OK);
    CHECK(fvm_graphics_program_bind(d, h) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound(d, FVM_GRAPHICS_SHADER_VERTEX, &input, &output) == FVM_OK &&
        output.output[0] == 0 && output.output[3] == 0);
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 502 version/register cases, 248 relative cases, matrix rows, legacy storage, draw and loss");
    return 1;
}


int main(void)
{
    return test() ? EXIT_SUCCESS : EXIT_FAILURE;
}
