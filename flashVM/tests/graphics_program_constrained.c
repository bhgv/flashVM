/* Copyright (c) 2026 bhgv
 * EN: Boundary and transactional replacement tests for constrained AGAL1 plans.
 * RU: Границы и транзакционная замена планов ограниченного AGAL1.
 */
#include "graphics_tex_wire_fixture.h"

static const Operand Unused = {0, 0, 0}; /* No second operand / Нет второго операнда. */
static const Operand Va = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex input / Вершинный вход. */
static const Operand Fc = {AGAL_CONSTANT, 0, IDENTITY}; /* Fragment input / Константа фрагмента. */
static const Operand V = {AGAL_VARYING, 0, IDENTITY}; /* Texture coordinates / Координаты. */


/* EN: Produce a complete straight-line stage with exactly count MOVs.
 * RU: Собрать законченную прямолинейную стадию с count MOV. */
static void moves(Movie *movie, unsigned int stage, unsigned int count)
{
    unsigned int i;
    begin(movie, stage);
    for (i = 0; i < count; ++i)
    {
        emit(movie, AGAL_MOV, AGAL_OUTPUT, 0, 15, stage ? Fc : Va, Unused);
    }
}


/* EN: Verify that rejected replacement leaves the previous complete pair.
 * RU: Проверить сохранение прежней полной пары при отказе замены. */
static int retained(FVM_GraphicsDevice *device, FVM_GraphicsHandle program)
{
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    input.constants[0][0] = 0.25f;
    input.constants[0][3] = 1.0f;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK);
    CHECK(output.output[0] == 0.25f && output.output[3] == 1.0f);
    return 1;
}


/* EN: Compare identical input pairs on baseline and constrained devices,
 * including independent vertex/fragment budgets and sample boundary.
 * RU: Сравнить одинаковые пары baseline/constrained, в том числе
 * независимые лимиты вершин и фрагментов и границу выборок. */
static int run(FVM_GraphicsDevice *device, int constrained)
{
    FVM_GraphicsHandle program;
    Movie vertex, fragment;
    unsigned int i;
    const FVM_Result excess = constrained ? FVM_UNSUPPORTED : FVM_OK;
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    moves(&vertex, 0, 64);
    moves(&fragment, 1, 64);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    moves(&vertex, 0, 65);
    CHECK(upload(device, program, &vertex, &fragment) == excess && retained(device, program));
    moves(&vertex, 0, 1);
    moves(&fragment, 1, 65);
    CHECK(upload(device, program, &vertex, &fragment) == excess && retained(device, program));
    moves(&fragment, 1, 63);
    emit(&fragment, AGAL_SGE, AGAL_OUTPUT, 0, 15, Fc, Fc);
    CHECK(upload(device, program, &vertex, &fragment) == excess);
    moves(&fragment, 1, 61);
    emit(&fragment, AGAL_SGE, AGAL_OUTPUT, 0, 15, Fc, Fc);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    moves(&vertex, 0, 1);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, 15, Va, Unused);
    begin(&fragment, 1);
    for (i = 0; i < 4; ++i)
    {
        emit_tex(&fragment, AGAL_OUTPUT, 0, 15, V, 0, 0, 0, 0, 0, 0);
    }
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, V, 0, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == excess);
    CHECK(fvm_graphics_program_dispose(device, program) == FVM_OK);
    return 1;
}


/* EN: Use real native CPU contexts, the constrained flag is set only before use.
 * RU: Использовать настоящие CPU-контексты; устанавливать флаг до работы. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    int mode;
    int ok = 1;
    for (mode = 0; mode < 2; ++mode)
    {
        if (fvm_graphics_device_config_init(&config) != FVM_OK ||
            fvm_graphics_device_create_cpu(&config, &device) != FVM_OK)
        {
            return 1;
        }
        device->constrained_profile = mode;
        ok = run(device, mode) && ok;
        fvm_graphics_device_destroy(device);
    }
    printf("AGAL constrained limits and rejected replacement: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
