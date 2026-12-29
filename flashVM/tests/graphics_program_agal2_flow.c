/* Copyright (c) 2026 bhgv
 * EN: Independent wire fixtures for AGAL2 forward structured flow.
 * RU: Независимые рецепты формата для структурных переходов AGAL2.
 */
#include "graphics_tex_wire_fixture.h"
#include "../src/capi/agal_flow_decode.h"
#include <stdlib.h>

static const Operand zero = {0, 0, 0};
static const Operand cx = {1, 0, 0};
static const Operand cy = {1, 0, 85};
static const Operand cz = {1, 0, 170};
static const Operand first = {1, 1, 228};
static const Operand second = {1, 2, 228};
static const Operand temp = {2, 25, 228};
static const Operand varying = {4, 0, 228};

static void start(Movie *m, unsigned int stage)
{
    begin(m, stage);
    m->data[1] = 2;
}

static void cond(Movie *m, unsigned int op, Operand a, Operand b)
{
    emit(m, op, 0, 0, 0, a, b);
}

static void marker(Movie *m, unsigned int op)
{
    cond(m, op, zero, zero);
}

static void copy(Movie *m, unsigned int type, unsigned int reg, unsigned int mask, Operand operand_value)
{
    emit(m, 0, type, reg, mask, operand_value, zero);
}

static FVM_Result admit(FVM_GraphicsDevice *d, FVM_GraphicsHandle h,
    const Movie *vertex, const Movie *fragment)
{
    return fvm_graphics_program_upload_options(d, h, vertex->data, vertex->size,
        fragment->data, fragment->size, FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}

/* EN: Each comparison meets less/equal/greater; use both stages and
 * swizzles other than x. The unselected arm must have no effects.
 * RU: Каждое сравнение получает меньше/равно/больше в обеих стадиях и
 * компоненты кроме x. Невыбранная ветвь не имеет эффектов. */
static int comparisons(FVM_GraphicsDevice *d, FVM_GraphicsHandle h)
{
    Movie m[2];
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs out;
    unsigned int stage, op, relation, lane;
    memset(&input, 0, sizeof(input));
    memset(&out, 0, sizeof(out));
    input.struct_size = sizeof(input);
    out.struct_size = sizeof(out);
    for (lane = 0; lane < 4; ++lane)
    {
        input.constants[1][lane] = (float)(lane + 1U);
        input.constants[2][lane] = (float)(lane + 5U);
    }
    input.constants[0][1] = 10;
    input.constants[0][2] = 10;
    for (stage = 0; stage < 2; ++stage)
    {
        for (op = 28; op <= 31; ++op)
        {
            for (relation = 0; relation < 3; ++relation)
            {
                unsigned int take = op == 28 ? relation == 1 :
                    op == 29 ? relation != 1 : op == 30 ? relation >= 1 : relation < 1;
                start(&m[1-stage], 1-stage);
                copy(&m[1-stage], 3, 0, 15, first);
                start(&m[stage], stage);
                cond(&m[stage], op, cy, cz);
                copy(&m[stage], 2, 25, 15, first);
                marker(&m[stage], 32);
                copy(&m[stage], 2, 25, 15, second);
                marker(&m[stage], 33);
                copy(&m[stage], 3, 0, 15, temp);
                CHECK(admit(d, h, &m[0], &m[1]) == FVM_OK);
                input.constants[0][1] = (float)(9U + relation);
                CHECK(fvm_graphics_program_run(d, h, (FVM_GraphicsShaderStage)stage, &input, &out) == FVM_OK);
                for (lane = 0; lane < 4; ++lane)
                {
                    CHECK(out.output[lane] == input.constants[take ? 1 : 2][lane]);
                }
            }
        }
    }
    return 1;
}

/* EN: The nested invalid division executes only on its selected path.
 * RU: Вложенное недопустимое деление исполняется только на выбранном пути. */
static int nested(FVM_GraphicsDevice *d, FVM_GraphicsHandle h)
{
    Movie v, f;
    FVM_GraphicsShaderInputs in;
    FVM_GraphicsShaderOutputs out, old;
    start(&v, 0);
    copy(&v, 3, 0, 15, first);
    start(&f, 1);
    copy(&f, 2, 25, 15, second);
    cond(&f, 28, cx, cy);
    cond(&f, 29, cy, cz);
    emit(&f, 4, 2, 25, 15, first, cx);
    marker(&f, 32);
    copy(&f, 2, 25, 15, first);
    marker(&f, 33);
    marker(&f, 33);
    copy(&f, 3, 0, 15, temp);
    CHECK(admit(d, h, &v, &f) == FVM_OK);
    memset(&in, 0, sizeof(in));
    memset(&out, 0, sizeof(out));
    in.struct_size = sizeof(in);
    out.struct_size = sizeof(out);
    in.constants[0][1] = 1;
    in.constants[1][0] = 7;
    in.constants[2][0] = 9;
    CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out) == FVM_OK);
    CHECK(out.output[0] == 9);
    in.constants[0][1] = 0;
    CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out) == FVM_OK);
    CHECK(out.output[0] == 7);
    old = out;
    in.constants[0][2] = 1;
    CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&out, &old, sizeof(out)));
    return 1;
}

/* EN: Invalid forward structure, incomplete branch assignments, reserved
 * fields, legacy gate, mixed implicit texture and maximum nesting.
 * RU: Неверная структура, неполные записи, резервные поля, допуск версии,
 * смешивание с выборкой и максимальная глубина. */
static int validation(FVM_GraphicsDevice *d, FVM_GraphicsHandle h)
{
    Movie v, f, bad;
    AgalPlan plan;
    AgalInstruction code[AGAL_MAX_INSTRUCTIONS];
    unsigned int i;
    const unsigned int flag = FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET;
    start(&v, 0);
    copy(&v, 3, 0, 15, first);
    start(&f, 1);
    copy(&f, 3, 0, 15, first);
    CHECK(admit(d,h,&v,&f) == FVM_OK);
    for (i = 32; i <= 33; ++i)
    {
        bad = f;
        marker(&bad, i);
        CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    }
    bad = f;
    cond(&bad, 28, cx, cy);
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    marker(&bad, 32);
    marker(&bad, 32);
    marker(&bad, 33);
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    start(&bad, 1);
    cond(&bad, 28, cx, cy);
    copy(&bad, 3, 0, 15, first);
    marker(&bad, 33);
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    start(&bad, 1);
    cond(&bad, 28, cx, cy);
    copy(&bad, 2, 25, 15, first);
    marker(&bad, 32);
    copy(&bad, 2, 25, 7, second);
    marker(&bad, 33);
    copy(&bad, 3, 0, 15, temp);
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    bad = f;
    cond(&bad, 28, cx, cy);
    marker(&bad, 33);
    CHECK(admit(d,h,&v,&bad) == FVM_OK);
    bad.data[1] = 1;
    CHECK(admit(d,h,&v,&bad) == FVM_UNSUPPORTED);
    bad.data[1] = 2;
    bad.data[7+24+11] = 228; /* Non-scalar source / Нескалярный источник. */
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    bad.data[7+24+11] = 0;
    bad.data[7+24+6] = 1; /* Reserved destination / Резерв назначения. */
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    bad.data[7+24+6] = 0;
    bad.data[7+48+8] = 1; /* Marker operand / Операнд маркера. */
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    bad = f;
    cond(&bad, 28, cx, cy);
    marker(&bad, 33);
    emit_tex(&bad,3,0,15,first,0,0,0,0,1,0);
    CHECK(admit(d,h,&v,&bad) == FVM_OK);
    start(&bad, 1);
    emit_tex(&bad,3,0,15,first,0,0,0,0,1,0);
    cond(&bad, 28, cx, cy);
    marker(&bad, 33);
    CHECK(admit(d,h,&v,&bad) == FVM_OK);
    bad = f;
    cond(&bad, 28, cx, cy);
    emit_tex(&bad,3,0,15,first,0,0,0,0,1,0);
    marker(&bad, 33);
    CHECK(admit(d,h,&v,&bad) == FVM_UNSUPPORTED);
    for (i = AGAL_FLOW_MAX_DEPTH; i <= AGAL_FLOW_MAX_DEPTH + 1; ++i)
    {
        unsigned int j;
        bad = f;
        for (j = 0; j < i; ++j)
        {
            cond(&bad, 28, cx, cy);
        }
        for (j = 0; j < i; ++j)
        {
            marker(&bad, 33);
        }
        CHECK(fvm_agal_decode(bad.data,bad.size,1,flag,code,AGAL_MAX_INSTRUCTIONS,&plan) ==
            (i == AGAL_FLOW_MAX_DEPTH ? FVM_OK : FVM_UNSUPPORTED));
    }
    /* A varying written only conditionally may be declared but not linked.
     * Условно записанный varying объявляется, но не связывается. */
    cond(&v, 28, cx, cy);
    copy(&v, 4, 0, 15, first);
    marker(&v, 33);
    CHECK(admit(d,h,&v,&f) == FVM_OK);
    CHECK(fvm_agal_decode(v.data,v.size,0,flag,code,AGAL_MAX_INSTRUCTIONS,&plan) == FVM_OK);
    CHECK(plan.may_write[0] == 15 && plan.writes[0] == 0);
    start(&bad, 1);
    copy(&bad, 3, 0, 15, varying);
    CHECK(admit(d,h,&v,&bad) == FVM_INVALID_ARGUMENT);
    return 1;
}

/* EN: Draw both fragment arms using varyings that cross the threshold
 * within a primitive; compare exact RGBA8 pixels.
 * RU: Нарисовать обе ветви, varying пересекает порог внутри примитива;
 * сравнить точные пиксели RGBA8. */
static int draw(FVM_GraphicsDevice *d, FVM_GraphicsHandle h, int argc, char **argv)
{
    static const Operand va = {0, 0, 228};
    static const Operand vx = {4, 0, 0};
    const unsigned long words[] = {0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char indices[] = {0,0,1,0,2,0};
    const float constants[] = {0,0,0,0,1,0,0,1,0,1,0,1};
    unsigned char wire[48], pixels[64];
    FVM_GraphicsHandle vb, ib;
    FVM_RasterColor black = {0,0,0,0};
    Movie v, f;
    unsigned int i, b;
    start(&v, 0);
    copy(&v, 3, 0, 15, va);
    copy(&v, 4, 0, 15, va);
    start(&f, 1);
    cond(&f, 31, vx, cx);
    copy(&f, 3, 0, 15, first);
    marker(&f, 32);
    copy(&f, 3, 0, 15, second);
    marker(&f, 33);
    CHECK(admit(d,h,&v,&f) == FVM_OK && fvm_graphics_program_bind(d,h) == FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,3,constants,12) == FVM_OK);
    for (i = 0; i < 12; ++i)
    {
        for (b = 0; b < 4; ++b)
        {
            wire[i * 4 + b] = (unsigned char)(words[i] >> (8 * b));
        }
    }
    CHECK(fvm_graphics_device_configure(d,4,4) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb) == FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,&ib) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire)) == FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,ib,0,3,indices,sizeof(indices)) == FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4) == FVM_OK);
    CHECK(fvm_graphics_device_clear(d,black) == FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1) == FVM_OK);
    CHECK(fvm_graphics_device_present(d) == FVM_OK);
    CHECK(fvm_graphics_device_readback(d,pixels,sizeof(pixels)) == FVM_OK);
    for (i = 0; i < 16; ++i)
    {
        CHECK(pixels[i*4] == (i%4 < 2 ? 255 : 0));
        CHECK(pixels[i*4+1] == (i%4 < 2 ? 0 : 255));
        CHECK(pixels[i*4+2] == 0 && pixels[i*4+3] == 255);
    }
    for (i = 0; argc == 5 && i < 4; ++i)
    {
        char source[8192];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i % 2) ? FVM_GRAPHICS_SHADER_FRAGMENT : FVM_GRAPHICS_SHADER_VERTEX,
            i >= 2 ? FVM_GRAPHICS_ESSL_100 : FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes) == FVM_OK);
        CHECK(!(i % 2) || (strstr(source, "if ((") && strstr(source, "} else {")));
        file = fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file) == bytes-1);
        CHECK(fclose(file) == 0);
    }
    return 1;
}

/* EN: Test through the public program API as well as validated wire plans.
 * RU: Проверить через публичный API программы и проверенные планы формата. */
static int test(int argc, char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle program;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_program_create(device,&program) == FVM_OK);
    CHECK(comparisons(device,program));
    CHECK(nested(device,program));
    CHECK(validation(device,program));
    CHECK(draw(device,program,argc,argv));
    fvm_graphics_device_destroy(device);
    puts("PASS AGAL2 flow: 24 comparisons across stages, nested execution, path masks, malformed wire and split raster");
    return 1;
}

int main(int argc, char **argv)
{
    return (argc == 1 || argc == 5) && test(argc,argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
