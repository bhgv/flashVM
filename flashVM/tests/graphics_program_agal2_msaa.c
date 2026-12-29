/* Copyright (c) 2026 bhgv
 * EN: Independent same-sample AGAL2 derivative oracle for CPU 2/4/8x MSAA.
 * RU: Независимый эталон производных AGAL2 для одинаковых проб CPU 2/4/8x.
 */
#include "graphics_program_fixture.h"
#include "flashvm/graphics_multisample.h"
#include "flashvm/graphics_depth.h"
#include <stdlib.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va0={0,0,228}; /* Position / Позиция. */
static const Operand uv={4,0,228}; /* Varying / Интерполянт. */
static const Operand ux={4,0,0}; /* Varying x / X интерполянта. */
static const Operand t0={2,0,228}; /* Derivative vector / Вектор производных. */
static const Operand tx={2,0,0}; /* X derivative / X производная. */
static const Operand ty={2,0,85}; /* Y derivative / Y производная. */
static const Operand t1x={2,1,0}; /* Kill value / Значение kill. */
static const Operand fc0={1,0,228}; /* Bias plus B/A / Смещение и B/A. */
static const Operand fc0x={1,0,0}; /* Half / Половина. */
static const Operand fc1x={1,1,0}; /* Threshold and od / Порог и od. */
static const float constants[]={.5f,.5f,0,1,.25f,0,0,0};
/* EN: Independent explicit fractional sample positions, not runtime helper.
 * RU: Независимые явные позиции проб, не функция исполнения. */
static const double xy[3][8][2]={
    {{.25,.25},{.75,.75}},
    {{.375,.125},{.875,.375},{.125,.625},{.625,.875}},
    {{.0625,.6875},{.1875,.1875},{.3125,.9375},{.4375,.4375},
     {.5625,.5625},{.6875,.0625},{.8125,.8125},{.9375,.3125}}
};


/* EN: Full-cover triangle at interpolated depth .75; od must override it.
 * RU: Полноэкранный треугольник глубины .75; od должен её заменить. */
static int geometry(FVM_GraphicsDevice *d,FVM_GraphicsHandle *ib)
{
    const unsigned long pos[]={0xbf800000UL,0xbf800000UL,0x3f400000UL,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0x3f400000UL,0x3f800000UL,0xbf800000UL,0x40400000UL,0x3f400000UL,0x3f800000UL};
    const unsigned char idx[]={0,0,1,0,2,0};
    unsigned char wire[48];
    FVM_GraphicsHandle vb;
    unsigned int i,j;
    for (i=0;i<12;++i)
    {
        for (j=0;j<4;++j)
        {
            wire[i*4+j]=(unsigned char)(pos[i]>>(8*j));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,*ib,0,3,idx,sizeof(idx))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    return 1;
}


/* EN: Squared coordinates ensure gradients depend on subpixel offsets.
 * Optional KIL after the final derivative affects individual samples.
 * RU: Квадраты координат зависят от субпиксельных смещений; KIL после
 * последней производной затрагивает отдельные пробы. */
static int shader(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,int kill)
{
    Movie v,f;
    begin(&v,0);
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit(&v,0,3,0,15,va0,zero);
    emit(&v,0,4,0,15,va0,zero);
    emit(&f,3,2,0,3,uv,uv);
    emit(&f,26,2,0,1,tx,zero);
    emit(&f,27,2,0,2,ty,zero);
    emit(&f,3,2,0,3,t0,fc0x);
    emit(&f,1,3,0,3,t0,fc0);
    emit(&f,0,3,0,12,fc0,zero);
    emit(&f,0,6,0,1,fc1x,zero);
    if (kill)
    {
        emit(&f,2,2,1,1,ux,fc1x);
        emit(&f,39,0,0,0,t1x,zero);
    }
    CHECK(fvm_graphics_program_upload_options(d,h,v.data,v.size,f.data,f.size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,2,constants,8)==FVM_OK);
    return 1;
}


/* EN: Sum independently quantized subpixel colors and verify each sample
 * of the private CPU oracle, then compare public resolved color and depth.
 * RU: Суммировать независимо округлённые цвета проб, проверить частный CPU
 * эталон каждой пробы, затем публичный resolve и depth. */
static int verify(FVM_GraphicsDevice *d,unsigned int count,int scoped,int kill,
    FVM_GraphicsHandle texture)
{
    unsigned char colors[64],depth[512];
    const unsigned char *samples=scoped?d->target.colors:d->reference_colors;
    const unsigned int pattern=count==2?0U:count==4?1U:2U;
    unsigned int y,x,s,c;
    CHECK(samples!=NULL);
    CHECK(fvm_graphics_device_read_reference_depth(d,depth,64U*count)==FVM_OK);
    CHECK((scoped?fvm_graphics_texture_read(d,texture,0,0,colors,64):
        fvm_graphics_device_copy_render_target(d,colors,4,4,16,64,0))==FVM_OK);
    for (y=0;y<4;++y)
    {
        for (x=0;x<4;++x)
        {
            unsigned int sum[4]={0,0,0,0};
            for (s=0;s<count;++s)
            {
                const double sx=xy[pattern][s][0],sy=xy[pattern][s][1];
                const double left=-1.0+((x&~1U)+sx)*0.5;
                const double bottom=1.0-((y|1U)+sy)*0.5;
                const double realx=-1.0+(x+sx)*0.5;
                const int discarded=kill && realx<.25;
                const size_t at=((size_t)y*4+x)*count*4+s*4;
                unsigned char expected[4];
                expected[0]=discarded?0:(unsigned char)((0.5+0.5*(left+.25))*255+.5);
                expected[1]=discarded?0:(unsigned char)((0.5+0.5*(bottom+.25))*255+.5);
                expected[2]=0;
                expected[3]=discarded?0:255;
                CHECK(!memcmp(samples+at,expected,4));
                CHECK(depth[at]==0 && depth[at+1]==0 && depth[at+2]==(discarded?128:64) &&
                    depth[at+3]==(discarded?7:42));
                for (c=0;c<4;++c)
                {
                    sum[c]+=expected[c];
                }
            }
            for (c=0;c<4;++c)
            {
                CHECK(colors[(y*4+x)*4+c]==(sum[c]+count/2)/count);
            }
        }
    }
    return 1;
}


/* EN: Bound work and reject final partial raster/resolve. RU: Ограничить работу,
 * отклонить частичную растеризацию/resolve. */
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


/* EN: One backbuffer or texture scope with rollback of samples and depth.
 * RU: Backbuffer или область текстуры с откатом проб и глубины. */
static int run(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,FVM_GraphicsHandle ib,
    unsigned int count,int scoped)
{
    FVM_GraphicsHandle texture={NULL,0};
    FVM_RasterColor black={0,0,0,0};
    unsigned char original[512],saved_depth[512],depth[512];
    const unsigned char *samples;
    unsigned int mode;
    size_t budget,used;
    CHECK(fvm_graphics_device_configure_reference_multisample(d,4,4,count,1)==FVM_OK);
    if (scoped)
    {
        CHECK(fvm_graphics_texture_create(d,4,4,1,1,&texture)==FVM_OK);
        CHECK(fvm_graphics_device_set_render_texture_multisample(d,texture,0,count,1)==FVM_OK);
    }
    CHECK(fvm_graphics_device_set_depth_state(d,1,1,FVM_GRAPHICS_COMPARE_LESS)==FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(d,42,255,255)==FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(d,FVM_GRAPHICS_CULL_FRONT_AND_BACK,
        FVM_GRAPHICS_COMPARE_ALWAYS,FVM_GRAPHICS_STENCIL_SET,FVM_GRAPHICS_STENCIL_KEEP,
        FVM_GRAPHICS_STENCIL_KEEP)==FVM_OK);
    for (mode=0;mode<2;++mode)
    {
        CHECK(shader(d,h,(int)mode));
        CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,black,.5,7)==FVM_OK);
        budget=100000;
        CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_OK);
        used=100000-budget;
        CHECK(used>=16U*count*28U && verify(d,count,scoped,(int)mode,texture));
        CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,black,.5,7)==FVM_OK);
        samples=scoped?d->target.colors:d->reference_colors;
        memcpy(original,samples,64U*count);
        CHECK(fvm_graphics_device_read_reference_depth(d,saved_depth,64U*count)==FVM_OK);
        budget=used-1U;
        CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_ERROR);
        samples=scoped?d->target.colors:d->reference_colors;
        CHECK(!memcmp(original,samples,64U*count));
        CHECK(fvm_graphics_device_read_reference_depth(d,depth,64U*count)==FVM_OK &&
            !memcmp(saved_depth,depth,64U*count));
        budget=used;
        CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_OK && !budget);
        CHECK(verify(d,count,scoped,(int)mode,texture));
    }
    if (scoped)
    {
        CHECK(fvm_graphics_device_set_render_back(d)==FVM_OK);
        CHECK(fvm_graphics_texture_dispose(d,texture)==FVM_OK);
    }
    return 1;
}


#include "graphics_half_scope.inc"


/* EN: Check both kinds of target, all admitted counts. RU: Обе цели, все числа проб. */
static int test(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h,ib;
    unsigned int n;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(geometry(d,&ib) && fvm_graphics_program_create(d,&h)==FVM_OK);
    for (n=2;n<=8;n*=2)
    {
        CHECK(run(d,h,ib,n,0) && run(d,h,ib,n,1) && half_scope(d,h,ib,n));
    }
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 same-sample MSAA derivatives 2/4/8, per-sample od/KIL, both targets, atomic budget rollback");
    return 1;
}


/* EN/RU: Test entry / Вход теста. */
int main(void)
{
    return test()?EXIT_SUCCESS:EXIT_FAILURE;
}
