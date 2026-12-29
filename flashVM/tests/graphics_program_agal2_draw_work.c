/* Copyright (c) 2026 bhgv
 * EN: Static AGAL2 draw accounting, exact boundaries and atomic rollback.
 * RU: Статический учёт отрисовки AGAL2, точные границы и атомарный откат.
 */
#include "graphics_tex_wire_fixture.h"
#include "../src/capi/graphics_draw_private.h"
#include "flashvm/graphics_multisample.h"
#include <stdlib.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va={0,0,228}; /* Position / Позиция. */
static const Operand vc={1,0,228}; /* Constant / Константа. */
static const Operand cx={1,0,0}; /* Scalar condition / Скалярное условие. */
static const Operand uv={4,0,228}; /* Coordinates / Координаты. */
static const Operand temp={2,0,228}; /* Intermediate / Промежуточный. */


/* EN: Refuse units that exceed the remaining caller work without subtracting.
 * RU: Отказ при превышении остатка работы вызывающего, без вычитания. */
static FVM_Result charge(void *state,size_t units)
{
    size_t *left=(size_t *)state;
    if (units>*left)
    {
        return FVM_ERROR;
    }
    *left-=units;
    return FVM_OK;
}


/* EN: Exact arithmetic at both internal caps including helper visits.
 * The actual draw path uses this same pre-execution gate.
 * RU: Точная арифметика обоих внутренних пределов, включая соседей.
 * Та же проверка до исполнения работает в настоящем draw. */
static int limits(void)
{
    FvmDrawTarget target;
    unsigned long i;
    size_t budget=7;
    memset(&target,0,sizeof(target));
    target.shader_steps_left=FVM_GRAPHICS_DRAW_MAX_AGAL2_STEPS;
    target.texture_reads_left=FVM_GRAPHICS_DRAW_MAX_TEXEL_READS;
    CHECK(target.shader_steps_left==16777216UL);
    for (i=0;i<16384UL;++i)
    {
        CHECK(fvm_draw_charge_shader(&target,1024,0,0)==FVM_OK);
    }
    CHECK(!target.shader_steps_left);
    CHECK(fvm_draw_charge_shader(&target,1,0,0)==FVM_UNSUPPORTED);
    CHECK(fvm_draw_charge_shader(&target,0,2,3)==FVM_OK); /* Legacy helpers / Старые соседи. */
    target.shader_steps_left=9;
    target.texture_reads_left=5;
    target.work=charge;
    target.work_state=&budget;
    CHECK(fvm_draw_charge_shader(&target,4,6,0)==FVM_UNSUPPORTED && budget==7);
    CHECK(fvm_draw_charge_shader(&target,1,0,6)==FVM_UNSUPPORTED && budget==7);
    CHECK(fvm_draw_charge_shader(&target,3,3,2)==FVM_ERROR && budget==7);
    CHECK(target.shader_steps_left==9 && target.texture_reads_left==5);
    CHECK(fvm_draw_charge_shader(&target,3,3,1)==FVM_OK && !budget);
    CHECK(target.shader_steps_left==3 && target.texture_reads_left==4);
    return 1;
}


/* EN: Create two indexed triangles covering the same 4x4 square.
 * RU: Создать два индексных треугольника, заполняющих квадрат 4x4. */
static int geometry(FVM_GraphicsDevice *d,FVM_GraphicsHandle *ib)
{
    const unsigned long words[]={0xbf800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,
        0x3f800000UL,0x3f800000UL,0x3f000000UL,0x3f800000UL,
        0x3f800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL,
        0xbf800000UL,0xbf800000UL,0x3f000000UL,0x3f800000UL};
    const unsigned char indices[]={0,0,1,0,2,0,0,0,2,0,3,0};
    unsigned char wire[64];
    FVM_GraphicsHandle vb;
    unsigned int i,b;
    for (i=0;i<16;++i)
    {
        for (b=0;b<4;++b)
        {
            wire[i*4+b]=(unsigned char)(words[i]>>(8*b));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,4,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,6,1,ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,4,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,*ib,0,6,indices,sizeof(indices))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    return 1;
}


/* EN: Generate versions independently. Both stages repeat harmless moves;
 * for flow use a five-record conditional with both arms counted statically.
 * RU: Создать независимые версии; обе стадии повторяют mov. В flow —
 * пять команд условия с учётом обеих ветвей. */
static int pair(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,
    unsigned int vv,unsigned int fv,unsigned int count,int flow,int mip)
{
    Movie v,f;
    unsigned int i;
    begin(&v,0);
    begin(&f,1);
    v.data[1]=(unsigned char)vv;
    f.data[1]=(unsigned char)fv;
    emit(&v,0,3,0,15,va,zero);
    emit(&v,0,4,0,15,vc,zero);
    if (mip)
    {
        emit(&f,0,2,0,15,uv,zero);
        emit_tex(&f,3,0,15,temp,0,0,0,0,1,0);
    }
    else if (flow)
    {
        emit(&f,28,0,0,0,cx,cx);
        emit(&f,0,3,0,15,vc,zero);
        emit(&f,32,0,0,0,zero,zero);
        emit(&f,0,3,0,15,vc,zero);
        emit(&f,33,0,0,0,zero,zero);
    }
    else
    {
        for (i=0;i<count;++i)
        {
            emit(&f,0,3,0,15,vc,zero);
        }
    }
    CHECK(fvm_graphics_program_upload_options(d,h,v.data,v.size,f.data,f.size,
        FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    return 1;
}


/* EN: Verify every resolved pixel on the active backbuffer or texture.
 * RU: Проверить все разрешённые пиксели активного backbuffer или texture. */
static int pixels(FVM_GraphicsDevice *d,unsigned int w,unsigned int h,int red)
{
    unsigned char *rgba=(unsigned char *)malloc((size_t)w*h*4);
    unsigned int i;
    int ok=rgba!=NULL;
    if (ok)
    {
        ok=fvm_graphics_device_copy_render_target(d,rgba,w,h,w*4,(size_t)w*h*4,0)==FVM_OK;
        for (i=0;ok && i<w*h;++i)
        {
            ok=rgba[4*i]==(red?255:0) && !rgba[4*i+1] && rgba[4*i+2]==(red?0:255) && rgba[4*i+3]==255;
        }
    }
    free(rgba);
    CHECK(ok);
    return 1;
}


/* EN: Fail one unit before exact total, fully roll back, then pass exactly.
 * RU: Отказать на единицу меньше полного бюджета, откатить, затем пройти точно. */
static int counted(FVM_GraphicsDevice *d,FVM_GraphicsHandle ib,size_t exact)
{
    const FVM_RasterColor blue={0,0,255,255};
    size_t budget=exact-1;
    CHECK(fvm_graphics_device_clear(d,blue)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,2,charge,&budget)==FVM_ERROR);
    CHECK(pixels(d,4,4,0));
    budget=exact;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,2,charge,&budget)==FVM_OK && !budget);
    CHECK(pixels(d,4,4,1));
    return 1;
}


/* EN: Test pair versions, branch upper bound, mip helper cost, RTT and MSAA.
 * RU: Проверить версии пары, оценку ветвей, mip-помощников, RTT и MSAA. */
static int draw(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,FVM_GraphicsHandle ib)
{
    const float color[]={1,0,0,1};
    const unsigned char red[]={255,0,0,255};
    FVM_GraphicsHandle tex,rt;
    unsigned int vv,fv;
    CHECK(fvm_graphics_device_configure(d,4,4)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,1,color,4)==FVM_OK);
    for (vv=1;vv<=2;++vv)
    {
        for (fv=1;fv<=2;++fv)
        {
            CHECK(pair(d,h,vv,fv,5,0,0));
            /* 36 base + 6*2 vertex + 16*5 center / База плюс команды. */
            CHECK(counted(d,ib,(vv==1 && fv==1)?36U:128U));
        }
    }
    CHECK(pair(d,h,1,2,5,1,0) && counted(d,ib,128U));
    CHECK(fvm_graphics_texture_create(d,1,1,1,0,&tex)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,tex,0,0,red,4)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,0,tex)==FVM_OK);
    CHECK(pair(d,h,1,2,2,0,1));
    /* 36 + 12 + 16*(2 center +4 helper +3 reads) = 192. */
    CHECK(counted(d,ib,192));
    CHECK(fvm_graphics_texture_create(d,4,4,1,1,&rt)==FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(d,rt,0,0)==FVM_OK);
    CHECK(pair(d,h,2,1,5,0,0) && counted(d,ib,128U));
    CHECK(fvm_graphics_device_set_render_back(d)==FVM_OK);
    CHECK(fvm_graphics_device_configure_reference_multisample(d,4,4,2,0)==FVM_OK);
    /* 2 copies + 2 triangles + 64 bbox +32 resolve +12 vertex +32*5. */
    CHECK(counted(d,ib,272U));
    return 1;
}


/* EN: Real uncounted 1024-token draw crosses the hard bound by 12 records.
 * A late denial must discard all earlier fragments; no callback required.
 * RU: Реальный draw 1024 команд без callback превышает предел на 12 команд.
 * Поздний отказ должен отбросить все предыдущие фрагменты. */
static int hard_draw(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,FVM_GraphicsHandle ib)
{
    const FVM_RasterColor blue={0,0,255,255};
    CHECK(fvm_graphics_device_configure(d,128,128)==FVM_OK);
    CHECK(pair(d,h,1,2,1024,0,0));
    CHECK(fvm_graphics_device_clear(d,blue)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,2)==FVM_UNSUPPORTED);
    CHECK(pixels(d,128,128,0));
    CHECK(fvm_graphics_device_set_scissor_rect(d,1,0,0,1,1)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,2)==FVM_OK);
    return 1;
}


/* EN: Run exact budget probes and real indexed CPU draws.
 * RU: Выполнить точные проверки бюджета и настоящие индексные draw CPU. */
static int test(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h,ib;
    CHECK(limits());
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(geometry(d,&ib));
    CHECK(draw(d,h,ib) && hard_draw(d,h,ib));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 static vertex/fragment/helper work, exact cap, RTT/MSAA, 1024-record rollback");
    return 1;
}


/* EN: Exit success only after every probe passes.
 * RU: Успех только после прохождения всех проверок. */
int main(void)
{
    return test()?EXIT_SUCCESS:EXIT_FAILURE;
}
