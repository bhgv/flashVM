/* Copyright (c) 2026 bhgv
 * EN: Generate AGAL1 bytecode from readable operands and verify native programs.
 * RU: Генерировать AGAL1 из читаемых операндов и проверять нативные программы.
 */
#include "flashvm/graphics_program.h"
#include "flashvm/graphics_vertex.h"
#include "flashvm/graphics_texture.h"
#include "../src/capi/agal_private.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "graphics_relative_wire_fixture.h"

static const Operand VA0 = {AGAL_ATTRIBUTE, 0, IDENTITY}; /* Vertex input / Атрибут. */
static const Operand VC0 = {AGAL_CONSTANT, 0, IDENTITY}; /* Base constants / Константы. */
static const Operand VC1 = {AGAL_CONSTANT, 1, IDENTITY}; /* Second constants / Константы. */
static const Operand VT0 = {AGAL_TEMP, 0, IDENTITY}; /* Temp / Временный. */
static const Operand V0 = {AGAL_VARYING, 0, IDENTITY}; /* Varying / Межстадийный. */
static const Operand REV = {AGAL_ATTRIBUTE, 0, REVERSE}; /* Reverse / Обратный. */
static const Operand UNUSED = {0, 0, 0}; /* Unused zero operand / Неиспользуемый. */


/* EN: Initialize finite registers and exact ABI structure sizes.
 * RU: Инициализировать конечные регистры и точные размеры ABI. */
static void inputs_init(FVM_GraphicsShaderInputs *in, FVM_GraphicsShaderOutputs *out)
{
    unsigned int i;
    memset(in, 0, sizeof(*in));
    memset(out, 0, sizeof(*out));
    in->struct_size = sizeof(*in);
    out->struct_size = sizeof(*out);
    for (i = 0; i < 4U; ++i)
    {
        in->attributes[0][i] = 4.0f;
        in->constants[0][i] = 2.0f;
    }
}


/* EN: Exercise every admitted scalar/vector opcode with independent expectations.
 * RU: Проверить все принятые скалярные/векторные команды независимыми ожиданиями. */
static int arithmetic(FVM_GraphicsDevice *device, FVM_GraphicsHandle program)
{
    static const struct Case
    {
        unsigned int op;   /* Wire opcode / Код. */
        int binary;        /* Independent operand count / Число источников. */
        double expected;   /* Expected lane / Ожидание. */
    } cases[] = {
        {AGAL_MOV,0,4},{AGAL_ADD,1,6},{AGAL_SUB,1,2},{AGAL_MUL,1,8},
        {AGAL_DIV,1,2},{AGAL_RCP,0,0.25},{AGAL_MIN,1,2},{AGAL_MAX,1,4},
        {AGAL_FRC,0,0},{AGAL_SQT,0,2},{AGAL_RSQ,0,0.5},{AGAL_POW,1,16},
        {AGAL_LOG,0,2},{AGAL_EXP,0,16},{AGAL_SIN,0,-0.7568024953},
        {AGAL_COS,0,-0.6536436209},{AGAL_DP3,1,24},{AGAL_DP4,1,32},
        {AGAL_ABS,0,4},{AGAL_NEG,0,-4},{AGAL_SAT,0,1},{AGAL_SGE,1,1},
        {AGAL_SLT,1,0},{AGAL_SGN,0,1},{AGAL_SEQ,1,0},{AGAL_SNE,1,1}
    }; /* Exact numeric expectations for a=4, b=2 / Ожидания для 4 и 2. */
    Movie vertex;
    Movie fragment;
    FVM_GraphicsShaderInputs in;
    FVM_GraphicsShaderOutputs out;
    unsigned int i;
    unsigned int lane;
    inputs_init(&in, &out);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VC0, UNUSED);
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        begin(&vertex, 0);
        emit(&vertex, cases[i].op, AGAL_OUTPUT, 0, AGAL_ALL, VA0,
            cases[i].binary ? VC0 : UNUSED);
        CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
        CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
        for (lane = 0; lane < 4U; ++lane)
        {
            CHECK(fabs(out.output[lane] - cases[i].expected) < 0.00001);
        }
    }
    begin(&vertex, 0);
    emit(&vertex, AGAL_NRM, AGAL_OUTPUT, 0, AGAL_XYZ, VA0, UNUSED);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 8, VC0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(fabs(out.output[0] - 0.577350269) < 0.00001 && out.output[3] == 2.0f);
    in.attributes[0][0] = 1;
    in.attributes[0][1] = 0;
    in.attributes[0][2] = 0;
    in.constants[0][0] = 0;
    in.constants[0][1] = 1;
    in.constants[0][2] = 0;
    begin(&vertex, 0);
    emit(&vertex, AGAL_CRS, AGAL_OUTPUT, 0, AGAL_XYZ, VA0, VC0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 8, VC0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 0 && out.output[1] == 0 && out.output[2] == 1);
    for (i = 0; i < 4U; ++i)
    {
        memset(in.constants[i], 0, sizeof(in.constants[i]));
        in.constants[i][i] = 2.0f;
        in.attributes[0][i] = (float)(i + 1U);
    }
    for (i = AGAL_M33; i <= AGAL_M34; ++i)
    {
        begin(&vertex, 0);
        emit(&vertex, i, AGAL_OUTPUT, 0, i == AGAL_M44 ? AGAL_ALL : AGAL_XYZ, VA0, VC0);
        if (i != AGAL_M44)
        {
            emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 8, VA0, UNUSED);
        }
        CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
        CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
        CHECK(out.output[0] == 2 && out.output[1] == 4 && out.output[2] == 6 &&
            out.output[3] == (i == AGAL_M44 ? 8 : 4));
    }
    puts("GraphicsProgram AGAL1 direct ALU, vector and matrix arithmetic: PASS");
    return 1;
}


/* EN: Verify exact spans, stage, mask, initialization, link, rollback and discard.
 * RU: Проверить диапазоны, стадию, маски, инициализацию, связь, откат и discard. */
static int validation(FVM_GraphicsDevice *device, FVM_GraphicsHandle program)
{
    Movie vertex;
    Movie fragment;
    Movie bad;
    FVM_GraphicsShaderInputs in;
    FVM_GraphicsShaderOutputs out;
    FVM_GraphicsShaderOutputs before;
    unsigned int i;
    inputs_init(&in, &out);
    in.attributes[0][0] = 1;
    in.attributes[0][1] = 2;
    in.attributes[0][2] = 3;
    in.attributes[0][3] = 4;
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_TEMP, 0, AGAL_ALL, REV, UNUSED);
    emit(&vertex, AGAL_ADD, AGAL_TEMP, 0, 1, VT0, VC0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VT0, UNUSED);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, AGAL_ALL, VT0, UNUSED);
    begin(&fragment, 1);
    emit(&fragment, AGAL_KIL, 0, 0, 0, V0, UNUSED);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, V0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 6 && out.output[1] == 3 && out.output[2] == 2 && out.output[3] == 1);
    memcpy(in.varyings, out.varyings, sizeof(in.varyings));
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(!out.discarded && out.output[0] == 6);
    in.varyings[0][1] = -1;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(out.discarded && out.output[0] == 0);
    before = out;
    bad = vertex;
    --bad.size;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.data[1] = 2;
    CHECK(upload(device, program, &bad, &fragment) == FVM_UNSUPPORTED);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES] = AGAL_TEX;
    CHECK(upload(device, program, &bad, &fragment) == FVM_UNSUPPORTED);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 15U] = 128U;
    CHECK(upload(device, program, &bad, &fragment) == FVM_UNSUPPORTED);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 6U] = 1;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 7U] = 0;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.size -= AGAL_RECORD_BYTES;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    bad = vertex;
    bad.data[AGAL_HEADER_BYTES + 23U] = 1;
    CHECK(upload(device, program, &bad, &fragment) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 6);
    begin(&vertex, 0);
    emit(&vertex, AGAL_DIV, AGAL_OUTPUT, 0, AGAL_ALL, VA0, VC1);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VC0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    before = out;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MUL, AGAL_OUTPUT, 0, AGAL_ALL, VA0, VC0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    in.attributes[0][0] = FLT_MAX;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    in.attributes[0][0] = -1;
    begin(&vertex, 0);
    emit(&vertex, AGAL_POW, AGAL_OUTPUT, 0, AGAL_ALL, VA0, VC0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    in.attributes[0][0] = 1;
    begin(&vertex, 0);
    for (i = 0; i < AGAL_MAX_INSTRUCTIONS; ++i)
    {
        emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VA0, UNUSED);
    }
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 1);
    puts("GraphicsProgram AGAL1 masks, linking, malformed input, rollback and kill: PASS");
    return 1;
}


/* EN: Separate bound-token and constant-bank reference tests. No provider
 * state, caller-buffer lifetime or AS3 dependency is needed for these checks.
 * RU: Отдельные тесты токена и банков констант. Проверки не зависят
 * от состояния провайдера, жизни буфера вызывающего или AS3. */
static int bindings(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle program;
    FVM_GraphicsHandle foreign;
    FVM_GraphicsHandle empty;
    FVM_GraphicsHandle raw;
    FVM_GraphicsHandle selected;
    FVM_GraphicsHandle none;
    FVM_GraphicsShaderInputs in;
    FVM_GraphicsShaderOutputs out;
    FVM_GraphicsShaderOutputs saved;
    Movie vertex;
    Movie fragment;
    float vc[] = {1, 2, 3, 4, 5, 6, 7, 8};
    float fc[] = {9, 10, 11, 12};
    unsigned int lane;
    const Operand last_v = {AGAL_CONSTANT, 127, IDENTITY};
    const Operand last_f = {AGAL_CONSTANT, 27, IDENTITY};
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &empty) == FVM_OK);
    CHECK(fvm_graphics_program_create(other, &foreign) == FVM_OK);
    CHECK(fvm_graphics_buffer_create(device, 8, &raw) == FVM_OK);
    selected = raw;
    none.owner = NULL;
    none.token = 0;
    CHECK(fvm_graphics_program_get_bound(device, &selected) == FVM_NOT_FOUND);
    CHECK(selected.owner == raw.owner && selected.token == raw.token);
    begin(&vertex, 0);
    emit(&vertex, AGAL_ADD, AGAL_OUTPUT, 0, AGAL_ALL, VC0, last_v);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, last_f, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(upload(other, foreign, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, foreign) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_bind(device, empty) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_bind(device, raw) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_get_bound(device, &selected) == FVM_OK);
    CHECK(selected.owner == program.owner && selected.token == program.token);
    inputs_init(&in, &out);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 0 && out.output[3] == 0);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 0, 2, vc, 8) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 127, 1, vc + 4, 4) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 27, 1, fc, 4) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 128, 0, NULL, 0) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, 28, 1, fc, 4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 127, 2, vc, 8) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 0, 2, vc, 7) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_set_constants(device, (FVM_GraphicsShaderStage)2, 0, 1, vc, 4) == FVM_INVALID_ARGUMENT);
    /* EN: Modify the source after the copy; invalid late lane cannot alter
     * an earlier register. IEEE binary32 infinity avoids arithmetic traps.
     * RU: Изменить источник после копии; неконечная поздняя компонента
     * не меняет ранний регистр. Infinity IEEE binary32 без деления. */
    vc[0] = 100;
    if (sizeof(float) == 4U)
    {
        const unsigned short one = 1;
        const unsigned char inf_le[4] = {0, 0, 128, 127};
        const unsigned char inf_be[4] = {127, 128, 0, 0};
        memcpy(vc + 7, *(const unsigned char *)&one ? inf_le : inf_be, 4);
        CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 0, 2, vc, 8) == FVM_INVALID_ARGUMENT);
    }
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    for (lane = 0; lane < 4U; ++lane)
    {
        CHECK(out.output[lane] == (float)(6 + 2 * lane));
    }
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    for (lane = 0; lane < 4U; ++lane)
    {
        CHECK(out.output[lane] == fc[lane]);
    }
    CHECK(fvm_graphics_device_configure(device, 2, 2) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, none) == FVM_OK);
    saved = out;
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_NOT_FOUND);
    CHECK(memcmp(&out, &saved, sizeof(out)) == 0);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    /* EN: Reupload the same token; bank remains, new plan is selected.
     * RU: Перезагрузка токена сохраняет банк и выбирает новый план. */
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, last_v, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 5 && out.output[3] == 8);
    CHECK(fvm_graphics_program_dispose(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_get_bound(device, &selected) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 9);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_program_get_bound(device, &selected) == FVM_ERROR);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 0, 1, fc, 4) == FVM_ERROR);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_program_get_bound(device, &selected) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 0 && out.output[3] == 0);
    CHECK(fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &in, &out) == FVM_OK);
    CHECK(out.output[0] == 0 && out.output[3] == 0);
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    puts("GraphicsProgram bound token, independent banks, snapshots and loss: PASS");
    return 1;
}


/* EN: Check program type isolation, budgets, context loss and cleanup.
 * RU: Проверить изоляцию типа программы, бюджет, потерю контекста и очистку. */
static int run(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle program;
    FVM_GraphicsHandle extra;
    FVM_GraphicsDeviceInfo info;
    FVM_GraphicsShaderInputs in;
    FVM_GraphicsShaderOutputs out;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    config.buffer_limit = 1;
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && info.buffers == 1 && info.used_bytes > 0);
    CHECK(fvm_graphics_buffer_create(device, 1, &extra) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_program_dispose(other, program) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_dispose(device, program) == FVM_INVALID_ARGUMENT);
    inputs_init(&in, &out);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_VERTEX, &in, &out) == FVM_ERROR);
    CHECK(arithmetic(device, program) && validation(device, program));
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_device_info(device, &info) == FVM_OK && !info.buffers && !info.used_bytes);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_program_dispose(device, program) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_create(device, &extra) == FVM_OK && extra.token != program.token);
    CHECK(fvm_graphics_program_dispose(device, extra) == FVM_OK);
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    puts("GraphicsProgram lifecycle and common device storage: PASS");
    return 1;
}


/* EN: Fetch exactly the shader's admitted attribute slots, then evaluate
 * the selected vertex program and current vc bank. Reupload changes the mask.
 * RU: Читать ровно слоты принятой программы, вычислить выбранную вершинную
 * программу и текущий банк vc. Повторная загрузка меняет маску. */
static int vertex_invocation(void)
{
    const unsigned char positions[] = {
        0, 0, 128, 63, 0, 0, 0, 64,
        0, 0, 64, 64, 0, 0, 128, 64
    };
    const Operand va7 = {AGAL_ATTRIBUTE, 7, IDENTITY};
    const float constants[] = {1, 2, 3, 4};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle buffer;
    FVM_GraphicsHandle program;
    FVM_GraphicsShaderInputs inputs;
    FVM_GraphicsShaderOutputs out;
    Movie vertex;
    Movie fragment;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 2, 2, &buffer) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device, buffer, 0, 2, positions, sizeof(positions)) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_ADD, AGAL_OUTPUT, 0, AGAL_ALL, va7, VC0);
    begin(&fragment, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VC0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    inputs_init(&inputs, &out);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 1, &out) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_program_bind(device, program) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 1, &out) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_program_set_constants(device, FVM_GRAPHICS_SHADER_VERTEX, 0, 1, constants, 4) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device, 7, buffer, 0, FVM_GRAPHICS_VERTEX_FLOAT_2) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 1, &out) == FVM_OK);
    CHECK(out.output[0] == 4.0f && out.output[1] == 6.0f && out.output[2] == 3.0f && out.output[3] == 5.0f);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 2, &out) == FVM_INVALID_ARGUMENT && out.output[1] == 6.0f);
    CHECK(fvm_graphics_buffer_dispose(device, buffer) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 0, &out) == FVM_NOT_FOUND && out.output[1] == 6.0f);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, AGAL_ALL, VC0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run_bound_vertex(device, 0, &out) == FVM_OK);
    CHECK(out.output[0] == 1.0f && out.output[1] == 2.0f && out.output[3] == 4.0f);
    fvm_graphics_device_destroy(device);
    puts("GraphicsProgram bound geometry invocation and derived attribute mask: PASS");
    return 1;
}


#include "graphics_agal_texture_fixture.inc"
#include "graphics_indirect_fixture.inc"


/* EN: Nonzero process exit on any failed regression.
 * RU: Ненулевой код выхода при ошибке регрессии. */
int main(void)
{
    return run() && bindings() && vertex_invocation() && textures() && compressed_textures() && indirect_constants() ? EXIT_SUCCESS : EXIT_FAILURE;
}
