/* Copyright (c) 2026 bhgv
 * EN: Four-target reference raster transaction, shared depth and rollback.
 * RU: Эталонная транзакция четырёх целей, общая глубина и откат.
 */
#include "flashvm/graphics_render_mrt.h"
#include "flashvm/graphics_target.h"
#include "graphics_program_fixture.h"
#include <stdlib.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va0={0,0,228}; /* Position / Позиция. */
static const Operand fc4x={1,4,0}; /* Depth / Глубина. */
static const Operand fc5={1,5,228}; /* Kill / Отбрасывание. */
static const Operand vx={4,0,0}; /* Varying x / X varying. */
static const float constants[]={1,0,0,1,0,1,0,1,0,0,1,1,1,1,0,1,.25f,0,0,0,-1,-1,-1,-1};
static const unsigned char expected[4][4]={{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,0,255}};
static const unsigned char initial[4][4]={{11,21,31,41},{12,22,32,42},{13,23,33,43},{14,24,34,44}};


/* EN: Full-screen triangle, then an invalid second triangle for late failure.
 * RU: Полноэкранный треугольник и ошибочный второй для позднего отказа. */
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


/* EN: Four output shader; optional sparse mask, kill, derivatives or feedback.
 * RU: Шейдер четырёх выходов, разреженность, kill, производная или feedback. */
static int shader(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,unsigned int mode)
{
    Movie v,f;
    unsigned int i;
    Operand fc={1,0,228};
    begin(&v,0);
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit(&v,0,3,0,15,va0,zero);
    emit(&v,0,4,0,15,va0,zero);
    for (i=0;i<4;++i)
    {
        if (mode==1 && i!=0 && i!=3)
        {
            continue;
        }
        fc.reg=(unsigned char)i;
        emit(&f,0,3,i,15,fc,zero);
    }
    emit(&f,0,6,0,1,fc4x,zero);
    if (mode==2)
    {
        emit(&f,39,0,0,0,fc5,zero);
    }
    else if (mode==3)
    {
        emit(&f,26,3,3,1,vx,zero);
    }
    else if (mode==4)
    {
        const Operand fs={5,0,0};
        emit(&f,40,3,0,15,vx,fs);
    }
    CHECK(fvm_graphics_program_upload_options(d,h,v.data,v.size,f.data,f.size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,6,constants,24)==FVM_OK);
    return 1;
}


/* EN: Fill each target and depth with independently identifiable bytes.
 * RU: Заполнить цели и глубину различимыми байтами. */
static int reset(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,unsigned char *depth)
{
    unsigned char bytes[64];
    unsigned int i,j;
    for (i=0;i<4;++i)
    {
        for (j=0;j<16;++j)
        {
            memcpy(bytes+4*j,initial[i],4);
        }
        CHECK(fvm_graphics_texture_upload(d,a->color[i].texture,a->color[i].face,a->color[i].level,bytes,64)==FVM_OK);
    }
    for (j=0;j<16;++j)
    {
        depth[4*j]=0;
        depth[4*j+1]=0;
        depth[4*j+2]=128;
        depth[4*j+3]=9;
    }
    return 1;
}


/* EN: All sixteen pixels of all attachment levels and common D24S8.
 * RU: Все 16 пикселей всех уровней целей и общей D24S8. */
static int verify(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,
    const unsigned char *depth,unsigned int mask,unsigned int depth_changed,int derivative)
{
    unsigned int i,j;
    unsigned char bytes[64],wanted[4];
    for (i=0;i<4;++i)
    {
        CHECK(fvm_graphics_texture_read(d,a->color[i].texture,a->color[i].face,a->color[i].level,bytes,64)==FVM_OK);
        memcpy(wanted,mask&(1U<<i)?expected[i]:initial[i],4);
        if (i==3 && derivative)
        {
            wanted[0]=128;
        }
        for (j=0;j<16;++j)
        {
            CHECK(!memcmp(bytes+4*j,wanted,4));
        }
    }
    for (j=0;j<16;++j)
    {
        CHECK(depth[4*j]==0 && depth[4*j+1]==0 && depth[4*j+2]==(depth_changed?64:128) &&
            depth[4*j+3]==(depth_changed?42:9));
    }
    return 1;
}


/* EN: Add a fixed red amount to each independent destination; the common
 * write mask preserves the other three channels. No depth attachment.
 * RU: Прибавить красный к каждой независимой цели; общая маска сохраняет
 * остальные каналы. Без буфера глубины. */
static int masked_blend(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,
    FVM_GraphicsHandle ib)
{
    FVM_GraphicsPipelineState state;
    float colors[16];
    unsigned char bytes[64],wanted[4];
    unsigned int i,j;
    memcpy(colors,constants,sizeof(colors));
    for (i=0;i<4;++i)
    {
        colors[i*4]=0.125f;
    }
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,colors,16)==FVM_OK);
    CHECK(fvm_graphics_pipeline_init(&state,4,4)==FVM_OK);
    state.color_mask=FVM_GRAPHICS_WRITE_RED;
    state.blend=(FVM_GraphicsBlend)(FVM_GRAPHICS_BLEND_FACTORS_BASE+
        FVM_GRAPHICS_FACTOR_ONE*FVM_GRAPHICS_FACTOR_COUNT+FVM_GRAPHICS_FACTOR_ONE);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,a,ib,0,1,&state,NULL,NULL,0,NULL,NULL)==FVM_OK);
    for (i=0;i<4;++i)
    {
        CHECK(fvm_graphics_texture_read(d,a->color[i].texture,a->color[i].face,a->color[i].level,bytes,64)==FVM_OK);
        memcpy(wanted,initial[i],4);
        wanted[0]=(unsigned char)(wanted[0]+32);
        for (j=0;j<16;++j)
        {
            CHECK(!memcmp(bytes+4*j,wanted,4));
        }
        CHECK(fvm_graphics_texture_read(d,a->color[i].texture,a->color[i].face,2,bytes,16)==FVM_OK);
        for (j=0;j<16;++j)
        {
            CHECK(!bytes[j]);
        }
    }
    return 1;
}


/* EN: Exact bounded work, including attachment copies and shader visits.
 * RU: Точный ограниченный учёт, включая копии целей и команды шейдера. */
typedef struct Budget
{
    size_t left;
    size_t spent;
} Budget;


/* EN: Fail before spending beyond budget. RU: Отказ до превышения бюджета. */
static FVM_Result charge(void *state,size_t units)
{
    Budget *b=(Budget *)state;
    if (units>b->left)
    {
        return FVM_UNSUPPORTED;
    }
    b->left-=units;
    b->spent+=units;
    return FVM_OK;
}


/* EN: Check complete transaction with optional depth, extra outputs and failures.
 * RU: Проверить всю транзакцию с глубиной, дополнительными выходами и отказами. */
static int run(FVM_GraphicsDevice *d)
{
    FVM_GraphicsMrtAttachments2 a,other;
    FVM_GraphicsHandle ib,h;
    FVM_GraphicsPipelineState state;
    FVM_GraphicsStencilState stencil;
    FVM_GraphicsDeviceInfo before,after;
    unsigned char depth[64];
    unsigned int i;
    size_t spent;
    Budget b;
    memset(&a,0,sizeof(a));
    a.struct_size=sizeof(a);
    CHECK(geometry(d,&ib));
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    for (i=0;i<4;++i)
    {
        /* EN: Exercise 2D and cube mip layout. RU: Проверить 2D и mip куба. */
        CHECK(fvm_graphics_texture_create(d,8,8,i==3?6:1,0,&a.color[i].texture)==FVM_OK);
        a.color[i].face=i==3?5:0;
        a.color[i].level=1;
    }
    CHECK(fvm_graphics_pipeline_init(&state,4,4)==FVM_OK);
    state.depth_test=state.depth_write=1;
    state.compare=FVM_GRAPHICS_COMPARE_LESS;
    memset(&stencil,0,sizeof(stencil));
    stencil.struct_size=sizeof(stencil);
    stencil.reference=42;
    stencil.read_mask=stencil.write_mask=255;
    stencil.front.compare=FVM_GRAPHICS_COMPARE_ALWAYS;
    stencil.front.both_pass=FVM_GRAPHICS_STENCIL_SET;
    stencil.back=stencil.front;
    CHECK(shader(d,h,0) && reset(d,&a,depth));
    before.struct_size=sizeof(before);
    after.struct_size=sizeof(after);
    CHECK(fvm_graphics_device_info(d,&before)==FVM_OK && !before.width);
    b.left=1000000;
    b.spent=0;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,64,charge,&b)==FVM_OK);
    CHECK(verify(d,&a,depth,15,1,0));
    spent=b.spent;
    CHECK(spent>10);
    CHECK(fvm_graphics_device_info(d,&after)==FVM_OK && before.used_bytes==after.used_bytes && !after.width);
    CHECK(reset(d,&a,depth));
    b.left=spent-1;
    b.spent=0;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,64,charge,&b)==FVM_UNSUPPORTED);
    CHECK(b.spent>10 && verify(d,&a,depth,0,0,0));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,2,&state,&stencil,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(verify(d,&a,depth,0,0,0));
    other=a;
    other.color[1]=other.color[0];
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&other,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT);
    other=a;
    other.color[1].level=0;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&other,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT);
    other=a;
    memset(other.color+1,0,sizeof(other.color[1])*2);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&other,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_UNSUPPORTED);
    CHECK(verify(d,&a,depth,0,0,0));
    CHECK(shader(d,h,1));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&other,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_OK);
    CHECK(verify(d,&a,depth,9,1,0));
    CHECK(reset(d,&a,depth) && shader(d,h,2));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_OK);
    CHECK(verify(d,&a,depth,0,0,0));
    CHECK(shader(d,h,3));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_OK);
    CHECK(verify(d,&a,depth,15,1,1));
    CHECK(reset(d,&a,depth) && shader(d,h,4));
    CHECK(fvm_graphics_texture_bind2(d,0,a.color[2].texture)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(verify(d,&a,depth,0,0,0));
    CHECK(shader(d,h,0));
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,0,&state,&stencil,depth,64,NULL,NULL)==FVM_OK);
    CHECK(verify(d,&a,depth,0,0,0));
    other=a;
    --other.struct_size;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&other,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,63,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,NULL,NULL,0,NULL,NULL)==FVM_UNSUPPORTED);
    CHECK(verify(d,&a,depth,0,0,0));
    CHECK(masked_blend(d,&a,ib));
    CHECK(reset(d,&a,depth));
    CHECK(fvm_graphics_device_configure(d,4,4)==FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(d,a.color[0].texture,0,0)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_UNSUPPORTED);
    CHECK(verify(d,&a,depth,0,0,0));
    CHECK(fvm_graphics_device_set_render_back(d)==FVM_OK);
    CHECK(fvm_graphics_device_lose(d)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,&a,ib,0,1,&state,&stencil,depth,64,NULL,NULL)==FVM_ERROR);
    return 1;
}


/* EN: Isolated CPU device, no backbuffer. RU: Отдельное CPU-устройство без backbuffer. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    int passed;
    if (fvm_graphics_device_config_init(&config)!=FVM_OK ||
        fvm_graphics_device_create_cpu(&config,&d)!=FVM_OK)
    {
        return EXIT_FAILURE;
    }
    passed=run(d);
    fvm_graphics_device_destroy(d);
    if (passed)
    {
        puts("PASS AGAL2 MRT four/sparse mip targets, shared late D24/S8, discard, derivative, feedback and atomic rollback");
    }
    return passed?EXIT_SUCCESS:EXIT_FAILURE;
}
