/* Copyright (c) 2026 bhgv
 * EN: Verify exact GLSL text sizing and emit optional independent shader fixtures.
 * RU: Проверить точный размер GLSL и выдать необязательные независимые тестовые шейдеры.
 */
#include "graphics_tex_wire_fixture.h"
#include "graphics_relative_wire_fixture.h"
#include <stdlib.h>


static const Operand VA0 = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex input / Атрибут. */
static const Operand FC0 = {AGAL_CONSTANT, 0, IDENTITY}; /* Base constants / Константы. */
static const Operand FC1 = {AGAL_CONSTANT, 1, IDENTITY}; /* Second constants / Константы. */
static const Operand FT0 = {AGAL_TEMP, 0, IDENTITY}; /* Temporary / Временный. */
static const Operand V0 = {AGAL_VARYING, 0, IDENTITY}; /* Varying / Межстадийный. */
static const Operand UNUSED = {0, 0, 0}; /* Zero unused operand / Неиспользуемый. */


/* EN: Query precise size, reject insufficient destination, generate twice and
 * check deterministic NUL-terminated output. Optionally write a local fixture.
 * RU: Запросить точный размер, отклонить малый буфер, выдать дважды и проверить
 * детерминированный NUL. При наличии пути записать локальный тестовый шейдер. */
static int emit_text(FVM_GraphicsDevice *device, FVM_GraphicsHandle program,
    FVM_GraphicsShaderStage stage, FVM_GraphicsShaderDialect dialect, const char *path)
{
    size_t size = 0;
    size_t returned = 0;
    char *text;
    char *again;
    char small[2] = {'x', 'y'};
    FILE *file;
    CHECK(fvm_graphics_program_glsl(device, program, stage, dialect, NULL, 0, &size) == FVM_OK);
    CHECK(size > 40);
    CHECK(fvm_graphics_program_glsl(device, program, stage, dialect, small, sizeof(small), &returned) ==
        FVM_OUT_OF_MEMORY);
    CHECK(returned == size && small[0] == 'x' && small[1] == 'y');
    text = (char *)malloc(size);
    again = (char *)malloc(size);
    CHECK(text && again);
    CHECK(fvm_graphics_program_glsl(device, program, stage, dialect, text, size, &returned) == FVM_OK);
    CHECK(returned == size && strlen(text) + 1U == size);
    CHECK(fvm_graphics_program_glsl(device, program, stage, dialect, again, size, &returned) == FVM_OK);
    CHECK(!memcmp(text, again, size));
    CHECK(!strncmp(text, dialect == FVM_GRAPHICS_GLSL_120 ? "#version 120\n" : "#version 100\n", 13));
    CHECK(strstr(text, "fvm_value") != NULL);
    CHECK(strstr(text, stage == FVM_GRAPHICS_SHADER_VERTEX ? "gl_Position" : "gl_FragColor") != NULL);
    if (path)
    {
        file = fopen(path, "wb");
        CHECK(file && fwrite(text, 1, size - 1U, file) == size - 1U);
        CHECK(fclose(file) == 0);
    }
    free(again);
    free(text);
    return 1;
}


/* EN: Emit a renderable pair, then a fragment shader containing every direct opcode.
 * RU: Выдать пару для отрисовки, затем фрагментный шейдер всех прямых операций. */
static int test(int argc, char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle program;
    FVM_GraphicsHandle texture;
    const unsigned char texels[] = {17,19,23,255,64,96,128,255,31,37,41,255,43,47,53,255};
    Movie vertex;
    Movie fragment;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    unsigned int op;
    unsigned int mask;
    size_t untouched = 777;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_VERTEX,
        FVM_GRAPHICS_GLSL_120, NULL, 0, &untouched) == FVM_ERROR && untouched == 777);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VA0, UNUSED);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, AGAL_ALL, FC0, UNUSED);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, AGAL_ALL, V0, 0, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 1, &texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, texture, 0, 0, texels, sizeof(texels)) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 0, texture) == FVM_OK);
    /* EN: CPU oracle for the same constant color as the EGL pbuffer test.
     * RU: Эталон CPU для того же цвета, что проверяется через EGL. */
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    input.constants[0][0] = 0.75f;
    input.constants[0][1] = 0.25f;
    input.constants[0][2] = 0.0f;
    input.constants[0][3] = 1.0f;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &input, &output) == FVM_OK);
    memcpy(input.varyings, output.varyings, sizeof(input.varyings));
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK);
    CHECK((int)(output.output[0] * 255.0f + 0.5f) == 64 &&
        (int)(output.output[1] * 255.0f + 0.5f) == 96 &&
        (int)(output.output[2] * 255.0f + 0.5f) == 128 && output.output[3] == 1.0f);
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_VERTEX, FVM_GRAPHICS_GLSL_120, argc >= 7 ? argv[1] : NULL));
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, FVM_GRAPHICS_GLSL_120, argc >= 7 ? argv[2] : NULL));
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_VERTEX, FVM_GRAPHICS_ESSL_100, argc >= 7 ? argv[4] : NULL));
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, FVM_GRAPHICS_ESSL_100, argc >= 7 ? argv[5] : NULL));
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_TEMP, 0, AGAL_ALL, FC0, UNUSED);
    for (op = 0; op <= AGAL_SNE; ++op)
    {
        if (op == AGAL_KIL)
        {
            emit(&fragment, op, 0, 0, 0, FC0, UNUSED);
        }
        else if (op == AGAL_TEX)
        {
            emit_tex(&fragment, AGAL_TEMP, 0, AGAL_ALL, FC0, 0, -4, 0, 0, 1, 1);
            emit_tex(&fragment, AGAL_TEMP, 0, AGAL_ALL, FC1, 1, 0, 1, 0, 0, 0);
        }
        else if ((op < AGAL_IFE || op > AGAL_EIF) && fvm_agal_arity(op))
        {
            mask = op == AGAL_NRM || op == AGAL_CRS || op == AGAL_M33 || op == AGAL_M34 ?
                AGAL_XYZ : AGAL_ALL;
            emit(&fragment, op, AGAL_TEMP, 0, mask, FT0,
                fvm_agal_arity(op) == 2U ? FC1 : UNUSED);
        }
    }
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, FT0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, FVM_GRAPHICS_GLSL_120, argc >= 7 ? argv[3] : NULL));
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, FVM_GRAPHICS_ESSL_100, argc >= 7 ? argv[6] : NULL));
    /* EN: Compile and render relative vc and matrix rows, including a direct constant.
     * RU: Компиляция и отрисовка косвенной vc и строк матрицы, включая прямую vc. */
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_TEMP, 0, 8, VA0, UNUSED);
    emit(&vertex, AGAL_M44, AGAL_OUTPUT, 0, AGAL_ALL, VA0, FC0);
    relative(&vertex, 1, AGAL_TEMP, 0, 3, 3);
    emit(&vertex, AGAL_ADD, AGAL_VARYING, 0, AGAL_ALL, FC0, FC1);
    relative(&vertex, 0, AGAL_TEMP, 0, 3, -1);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, AGAL_ALL, V0, 0, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    input.attributes[0][3] = 1.0f;
    for (op = 0; op < 4U; ++op)
    {
        input.constants[4 + op][op] = 1.0f;
    }
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &input, &output) == FVM_OK);
    memcpy(input.varyings, output.varyings, sizeof(input.varyings));
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK);
    CHECK((int)(output.output[0] * 255.0f + 0.5f) == 64 &&
        (int)(output.output[1] * 255.0f + 0.5f) == 96 &&
        (int)(output.output[2] * 255.0f + 0.5f) == 128 && output.output[3] == 1.0f);
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_VERTEX, FVM_GRAPHICS_GLSL_120, argc == 9 ? argv[7] : NULL));
    CHECK(emit_text(device, program, FVM_GRAPHICS_SHADER_VERTEX, FVM_GRAPHICS_ESSL_100, argc == 9 ? argv[8] : NULL));
    CHECK(fvm_graphics_program_dispose(device, program) == FVM_OK);
    fvm_graphics_device_destroy(device);
    puts("GraphicsProgram GLSL 120 and ESSL 100 exact size, rollback and deterministic text: PASS");
    return 1;
}


/* EN: Accept no arguments or six/eight ignored-output shader paths.
 * RU: Без аргументов либо шесть/восемь путей тестовых шейдеров вне Git. */
int main(int argc, char **argv)
{
    if (argc != 1 && argc != 7 && argc != 9)
    {
        return EXIT_FAILURE;
    }
    return test(argc, argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
