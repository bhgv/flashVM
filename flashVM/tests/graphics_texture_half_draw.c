/* Copyright (c) 2026 bhgv
 * EN: Finite binary16 stores, mixed MRT transaction and late rollback.
 * RU: Запись конечного binary16, смешанная транзакция MRT и поздний откат.
 */
#include "flashvm/graphics_render_mrt.h"
#include "flashvm/graphics_texture_half.h"
#include "../src/capi/graphics_half_private.h"
#include "graphics_program_fixture.h"
#include <math.h>

static const Operand zero={0,0,0}; /* Unused operand / Пустой операнд. */
static const Operand va0={0,0,228}; /* Position / Позиция. */


/* EN: Exhaustively round-trip all finite binary16 words (exact -0 -> +0).
 * Also verify rounding thresholds and atomic masked overflow rejection.
 * RU: Перебрать все конечные слова (точный -0 -> +0), пороги округления
 * и атомарный отказ при переполнении включённого канала. */
static int conversion(void)
{
    unsigned char wire[8],out[8],saved[8];
    double src[4];
    double decoded[4];
    unsigned int w,i;
    for (w=0;w<65536U;++w)
    {
        if ((w&0x7c00U)==0x7c00U)
        {
            continue;
        }
        for (i=0;i<4U;++i)
        {
            wire[2*i]=(unsigned char)w;
            wire[2*i+1]=(unsigned char)(w>>8);
        }
        CHECK(fvm_graphics_half_texel(wire,decoded)==FVM_OK);
        for (i=0;i<4U;++i)
        {
            src[i]=decoded[i];
        }
        memset(out,0,sizeof(out));
        CHECK(fvm_graphics_half_write(out,src,15U)==FVM_OK);
        if (w==0x8000U)
        {
            memset(wire,0,sizeof(wire));
        }
        CHECK(!memcmp(out,wire,sizeof(out)));
    }
    src[0]=1.0f+(float)ldexp(1.0,-11);
    src[1]=1.0f+3.0f*(float)ldexp(1.0,-11);
    src[2]=-(float)ldexp(1.0,-25);
    src[3]=(float)(ldexp(1.0,-14)-ldexp(1.0,-25));
    CHECK(fvm_graphics_half_write(out,src,15U)==FVM_OK);
    CHECK(out[0]==0 && out[1]==0x3c && out[2]==2 && out[3]==0x3c &&
        out[4]==0 && out[5]==0x80 && out[6]==0 && out[7]==4);
    memcpy(saved,out,8);
    src[0]=-2.0f;
    src[1]=65536.0f;
    CHECK(fvm_graphics_half_write(out,src,3U)==FVM_INVALID_ARGUMENT && !memcmp(out,saved,8));
    CHECK(fvm_graphics_half_write(out,src,1U)==FVM_OK && out[0]==0 && out[1]==0xc0 &&
        !memcmp(out+2,saved+2,6));
    return 1;
}


/* EN: Full-screen triangle, then an invalid index for rollback after raster.
 * RU: Полноэкранный треугольник, затем неверный индекс для позднего отката. */
static int geometry(FVM_GraphicsDevice *d,FVM_GraphicsHandle *ib)
{
    const unsigned long pos[]={0xbf800000UL,0xbf800000UL,0x3f400000UL,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0x3f400000UL,0x3f800000UL,0xbf800000UL,0x40400000UL,0x3f400000UL,0x3f800000UL};
    const unsigned char idx[]={0,0,1,0,2,0,0,0,1,0,9,0};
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
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,6,1,ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,*ib,0,6,idx,sizeof(idx))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    return 1;
}


/* EN: Three color outputs and explicit depth. RU: Три цвета и явная глубина. */
static int shader(FVM_GraphicsDevice *d,FVM_GraphicsHandle *h)
{
    Movie v,f;
    unsigned int i;
    Operand fc={1,0,228};
    begin(&v,0);
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit(&v,0,3,0,15,va0,zero);
    for (i=0;i<3U;++i)
    {
        fc.reg=(unsigned char)i;
        emit(&f,0,3,i,15,fc,zero);
    }
    fc.reg=3;
    fc.swizzle=0;
    emit(&f,0,6,0,1,fc,zero);
    CHECK(fvm_graphics_program_create(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_upload_options(d,*h,v.data,v.size,f.data,f.size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,*h)==FVM_OK);
    return 1;
}

static const unsigned char initial_half[8]={0,0x80,0,0x38,1,0,0,0x3c}; /* -0,.5,sub,1 / Начальный цвет. */
static const unsigned char initial_byte[4]={11,21,31,41}; /* Original byte color / Исходный байтовый цвет. */
static const unsigned char result_half0[8]={0,0xc0,0,0x38,0,0x80,0,0x3c}; /* -2,.5,-0,1 / Результат. */
static const unsigned char result_half2[8]={0xff,0x7b,0,0x38,2,0x3c,0,0x3c}; /* Max,.5,tie,1 / Результат. */
static const unsigned char result_byte[4]={128,21,255,41}; /* Masked normalized channels / Нормированные каналы. */


/* EN: Reset all selected levels and D24S8. RU: Сбросить выбранные уровни и D24S8. */
static int reset(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,unsigned char *depth)
{
    unsigned char half[128],byte[64];
    unsigned int i;
    for (i=0;i<16U;++i)
    {
        memcpy(half+i*8U,initial_half,8U);
        memcpy(byte+i*4U,initial_byte,4U);
        depth[4U*i]=0;
        depth[4U*i+1U]=0;
        depth[4U*i+2U]=128;
        depth[4U*i+3U]=9;
    }
    CHECK(fvm_graphics_texture_upload_half(d,a->color[0].texture,0,1,half,128)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,a->color[1].texture,0,1,byte,64)==FVM_OK);
    CHECK(fvm_graphics_texture_upload_half(d,a->color[2].texture,5,1,half,128)==FVM_OK);
    return 1;
}


/* EN: Verify every pixel, untouched adjacent mip and shared depth.
 * RU: Проверить каждый пиксель, неизменный соседний mip и общую глубину. */
static int verify(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,const unsigned char *depth,int drawn)
{
    unsigned char half0[128],half2[128],byte[64],other[32];
    unsigned int i;
    CHECK(fvm_graphics_texture_read_half(d,a->color[0].texture,0,1,half0,128)==FVM_OK);
    CHECK(fvm_graphics_texture_read(d,a->color[1].texture,0,1,byte,64)==FVM_OK);
    CHECK(fvm_graphics_texture_read_half(d,a->color[2].texture,5,1,half2,128)==FVM_OK);
    CHECK(fvm_graphics_texture_read_half(d,a->color[2].texture,5,2,other,32)==FVM_OK);
    for (i=0;i<32U;++i)
    {
        CHECK(other[i]==0);
    }
    for (i=0;i<16U;++i)
    {
        CHECK(!memcmp(half0+i*8U,drawn?result_half0:initial_half,8));
        CHECK(!memcmp(byte+i*4U,drawn?result_byte:initial_byte,4));
        CHECK(!memcmp(half2+i*8U,drawn?result_half2:initial_half,8));
        CHECK(depth[4U*i]==0 && depth[4U*i+1U]==0 && depth[4U*i+2U]==(drawn?64:128) && depth[4U*i+3U]==9);
    }
    return 1;
}


/* EN: Count charged work and fail atomically at an exact limit.
 * RU: Считать работу и атомарно отказать на точном лимите. */
static FVM_Result charge(void *state,size_t units)
{
    size_t *left=(size_t *)state;
    if (units>*left)
    {
        return FVM_UNSUPPORTED;
    }
    *left-=units;
    return FVM_OK;
}


#include "graphics_half_blend.inc"
#include "graphics_half_mrt_msaa.inc"
#include "graphics_scoped_mrt.inc"


/* EN: Mixed color/half MRT and shared depth, errors, per-slot stride and sampling.
 * RU: Смешанный MRT с half и общей глубиной, ошибки, шаг цели и выборка. */
static int run(FVM_GraphicsDevice *d)
{
    FVM_GraphicsMrtAttachments2 a;
    FVM_GraphicsHandle ib,h;
    FVM_GraphicsPipelineState state;
    FVM_GraphicsSamplerState sampler;
    float c[]={-2,65536,0,65536,.5f,-1,2,1,65504,65536,0,65536,.25f,0,0,0};
    float sampled[4];
    unsigned char depth[64];
    size_t left,spent;
    memset(&a,0,sizeof(a));
    a.struct_size=sizeof(a);
    CHECK(geometry(d,&ib) && shader(d,&h));
    CHECK(fvm_graphics_texture_create_encoded(d,8,8,1,0,FVM_GRAPHICS_TEXTURE_RGBA16F,&a.color[0].texture)==FVM_OK);
    CHECK(fvm_graphics_texture_create(d,8,8,1,0,&a.color[1].texture)==FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(d,8,8,6,0,FVM_GRAPHICS_TEXTURE_RGBA16F,&a.color[2].texture)==FVM_OK);
    a.color[0].level=a.color[1].level=a.color[2].level=1;
    a.color[2].face=5;
    CHECK(mixed_msaa(d,&a,ib,2) && mixed_msaa(d,&a,ib,4) && mixed_msaa(d,&a,ib,8));
    CHECK(scratch_cap(d,ib));
    CHECK(scoped_mrt(d,&a,ib));
    CHECK(factor_pairs(d,&a,ib) && blend_edges(d,&a,ib));
    c[2]=-(float)ldexp(1.0,-25);
    c[10]=1.0f+3.0f*(float)ldexp(1.0,-11);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,c,16)==FVM_OK);
    CHECK(fvm_graphics_pipeline_init(&state,4,4)==FVM_OK);
    state.depth_test=state.depth_write=1;
    state.compare=FVM_GRAPHICS_COMPARE_LESS;
    state.color_mask=FVM_GRAPHICS_WRITE_RED|FVM_GRAPHICS_WRITE_BLUE;
    CHECK(reset(d,&a,depth));
    left=1000000U;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,NULL,depth,64,charge,&left)==FVM_OK);
    spent=1000000U-left;
    CHECK(spent>10 && verify(d,&a,depth,1));
    CHECK(fvm_graphics_sampler_init(&sampler)==FVM_OK);
    sampler.mip=FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_texture_sample_face(d,a.color[0].texture,0,.5,.5,1,&sampler,sampled)==FVM_OK &&
        sampled[0]==-2.0f && sampled[1]==.5f && sampled[2]==0.0f && sampled[3]==1.0f);
    CHECK(reset(d,&a,depth));
    left=spent-1U;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,NULL,depth,64,charge,&left)==FVM_UNSUPPORTED &&
        verify(d,&a,depth,0));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,2,&state,NULL,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT &&
        verify(d,&a,depth,0));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,NULL,depth,128,NULL,NULL)==FVM_INVALID_ARGUMENT &&
        verify(d,&a,depth,0));
    state.blend=FVM_GRAPHICS_BLEND_SOURCE_OVER;
    /* Both half outputs carry invalid opacity / Недопустимая альфа обоих half. */
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,NULL,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT &&
        verify(d,&a,depth,0));
    state.blend=FVM_GRAPHICS_BLEND_REPLACE;
    c[10]=65536.0f; /* Overflow in last half slot after writing earlier scratch targets / Поздний отказ. */
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,c,16)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,NULL,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT &&
        verify(d,&a,depth,0));
    return 1;
}


/* EN: Export the exact bound AGAL2 shader to desktop GLSL for Mesa oracle.
 * RU: Экспортировать тот же AGAL2 в desktop GLSL для независимой проверки. */
static int emit_glsl(FVM_GraphicsDevice *d,int argc,char **argv)
{
    FVM_GraphicsHandle h;
    unsigned int i;
    CHECK(argc==1 || argc==3);
    if (argc==1)
    {
        return 1;
    }
    CHECK(fvm_graphics_program_get_bound(d,&h)==FVM_OK);
    for (i=0;i<2U;++i)
    {
        char source[8192];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,i?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes)==FVM_OK);
        file=fopen(argv[i+1U],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    return 1;
}


/* EN: Standalone source-only test. RU: Самостоятельный тест из исходников. */
int main(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig c;
    FVM_GraphicsDevice *d=NULL;
    int passed;
    if (!conversion() || fvm_graphics_device_config_init(&c)!=FVM_OK)
    {
        return 1;
    }
    c.byte_limit=FVM_GRAPHICS_DEVICE_MAX_BYTES;
    if (fvm_graphics_device_create_cpu(&c,&d)!=FVM_OK)
    {
        return 1;
    }
    passed=run(d) && emit_glsl(d,argc,argv);
    fvm_graphics_device_destroy(d);
    if (!passed)
    {
        return 1;
    }
    puts("PASS exhaustive finite half round-trip, mixed MRT, independent blend/masks, retained 2/4/8x, D24S8 and rollback");
    return 0;
}
