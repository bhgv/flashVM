/* Copyright (c) 2026 bhgv
 * EN: NPOT rectangle layout, sampler and render-target transaction oracles.
 * RU: Эталоны разметки NPOT, семплера и транзакций render-to-texture.
 */
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_target.h"
#include "flashvm/graphics_stencil.h"
#include "flashvm/graphics_atf.h"
#include "../src/capi/graphics_device_internal.h"


/* EN: Wire an upper-left triangle and a tex shader with controllable flags.
 * RU: Записать левый верхний треугольник и tex-шейдер с заданными флагами. */
static int draw_resources(FVM_GraphicsDevice *device, FVM_GraphicsHandle *indices,
    FVM_GraphicsHandle *program, Movie *vertex)
{
    const Operand va0={AGAL_ATTRIBUTE,0,IDENTITY};
    const Operand unused={0,0,0};
    static const unsigned long pos[] = {
        0xbf800000UL,0x3f800000UL,0,0x3f800000UL,
        0x3f800000UL,0x3f800000UL,0,0x3f800000UL,
        0xbf800000UL,0xbf800000UL,0,0x3f800000UL};
    static const unsigned char idx[] = {0,0,1,0,2,0};
    unsigned char wire[48];
    unsigned int i,j;
    FVM_GraphicsHandle vb;
    for (i=0;i<12U;++i)
    {
        for (j=0;j<4U;++j)
        {
            wire[i*4U+j]=(unsigned char)(pos[i]>>(8U*j));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(device,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(device,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(device,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,indices)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(device,*indices,0,3,idx,sizeof(idx))==FVM_OK);
    CHECK(fvm_graphics_program_create(device,program)==FVM_OK);
    begin(vertex,0);
    emit(vertex,AGAL_MOV,AGAL_OUTPUT,0,15,va0,unused);
    emit(vertex,AGAL_MOV,AGAL_VARYING,0,3,va0,unused);
    return 1;
}


/* EN: Validate rectangle-specific restrictions before rendering / RU: Проверить ограничения до draw. */
static int render(FVM_GraphicsDevice *device,FVM_GraphicsHandle texture)
{
    const FVM_RasterColor blue={0,0,255,255};
    const Operand uv={AGAL_VARYING,0,IDENTITY};
    const unsigned char red[]={255,0,0,255};
    FVM_GraphicsHandle target,indices,program;
    Movie vertex,fragment;
    unsigned char before[24],after[24];
    unsigned int pass,w,h;
    CHECK(fvm_graphics_device_configure_reference_depth(device,2,2)==FVM_OK);
    CHECK(draw_resources(device,&indices,&program,&vertex));
    CHECK(fvm_graphics_texture_create_rectangle(device,3,2,&target)==FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(device,target,0,0)==FVM_OK);
    CHECK(fvm_graphics_device_render_size(device,&w,&h)==FVM_OK && w==3 && h==2);
    CHECK(fvm_graphics_device_clear(device,blue)==FVM_OK);
    CHECK(fvm_graphics_texture_read(device,target,0,0,before,sizeof(before))==FVM_OK);
    CHECK(fvm_graphics_texture_bind(device,0,texture)==FVM_OK);
    for (pass=0;pass<3;++pass)
    {
        begin(&fragment,1);
        emit_tex(&fragment,AGAL_OUTPUT,0,15,uv,0,0,0,pass==0,pass==1,0);
        CHECK(upload(device,program,&vertex,&fragment)==FVM_OK);
        CHECK(fvm_graphics_program_bind(device,program)==FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(device,indices,0,1)==(pass<2?FVM_INVALID_ARGUMENT:FVM_OK));
        CHECK(fvm_graphics_texture_read(device,target,0,0,after,sizeof(after))==FVM_OK);
        if (pass<2)
        {
            CHECK(!memcmp(before,after,sizeof(before)));
        }
        else
        {
            CHECK(!memcmp(after,red,4) && !memcmp(after+20,before+20,4));
        }
    }
    CHECK(fvm_graphics_texture_bind(device,0,target)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(device,indices,0,1)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_dispose(device,target)==FVM_OK);
    CHECK(fvm_graphics_device_render_size(device,&w,&h)==FVM_OK && w==2 && h==2);
    return 1;
}


/* EN: Exact NPOT storage, old POT contract, invalid calls and native render.
 * RU: Точное NPOT-хранилище, прежний POT-контракт, отказы и нативный render. */
static int run(FVM_GraphicsDevice *device,FVM_GraphicsDevice *other)
{
    FVM_GraphicsTextureInfo info,old;
    FVM_GraphicsAtfImage *image=NULL;
    FVM_GraphicsTextureLevel level;
    FVM_GraphicsSamplerState sampler;
    FVM_GraphicsHandle texture,pot,raw,unchanged;
    FVM_GraphicsDeviceInfo usage;
    unsigned char data[60],readback[60];
    static const unsigned char atf[]={'A','T','F',0,0,21,3,1,1,1,0,0,8,0,0xf8,0,0,0,0,0,0,0,0,0,0,0,0};
    float out[4];
    unsigned int i;
    int rectangle=7;
    memset(&info,0,sizeof(info));
    info.struct_size=sizeof(info);
    CHECK(fvm_graphics_texture_layout_rectangle(3,5,&info)==FVM_OK &&
        info.width==3 && info.height==5 && info.faces==1 && info.levels==1 && info.bytes==60);
    old=info;
    CHECK(fvm_graphics_texture_layout_rectangle(0,5,&info)==FVM_INVALID_ARGUMENT && !memcmp(&old,&info,sizeof(info)));
    CHECK(fvm_graphics_texture_layout_rectangle(2049,5,&info)==FVM_INVALID_ARGUMENT && !memcmp(&old,&info,sizeof(info)));
    CHECK(fvm_graphics_texture_layout_rectangle(2048,2048,&info)==FVM_OK && info.bytes==16777216UL);
    CHECK(fvm_graphics_texture_layout(3,5,1,1,&info)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_create_rectangle(device,3,5,&texture)==FVM_OK);
    unchanged=texture;
    CHECK(fvm_graphics_texture_create_rectangle(device,0,5,&unchanged)==FVM_INVALID_ARGUMENT && unchanged.token==texture.token);
    other->constrained_profile=1;
    CHECK(fvm_graphics_texture_create_rectangle(other,3,5,&unchanged)==FVM_UNSUPPORTED && unchanged.token==texture.token);
    CHECK(fvm_graphics_texture_create(device,2,2,1,1,&pot)==FVM_OK);
    CHECK(fvm_graphics_texture_is_rectangle(device,pot,&rectangle)==FVM_OK && rectangle==0);
    CHECK(fvm_graphics_texture_upload_atf(device,pot,atf,sizeof(atf),1024)==FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device,pot)==FVM_OK);
    CHECK(fvm_graphics_texture_create_rectangle(device,2,2,&pot)==FVM_OK);
    CHECK(fvm_graphics_texture_is_rectangle(device,pot,&rectangle)==FVM_OK && rectangle==1);
    /* A POT rectangle must reject ATF even if its dimensions match. */
    CHECK(fvm_graphics_texture_upload_atf(device,pot,atf,sizeof(atf),1024)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_atf_image_decode(atf,sizeof(atf),1024,&image)==FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image(device,pot,image,1024)==FVM_INVALID_ARGUMENT);
    fvm_graphics_atf_image_destroy(image);
    CHECK(fvm_graphics_buffer_create(device,16,&raw)==FVM_OK);
    CHECK(fvm_graphics_texture_is_rectangle(device,raw,&rectangle)==FVM_INVALID_ARGUMENT && rectangle==1);
    CHECK(fvm_graphics_texture_is_rectangle(other,texture,&rectangle)==FVM_INVALID_ARGUMENT && rectangle==1);
    CHECK(fvm_graphics_texture_info(device,texture,&info)==FVM_OK && info.bytes==60);
    level.struct_size=sizeof(level);
    CHECK(fvm_graphics_texture_level(device,texture,0,0,&level)==FVM_OK && level.width==3 && level.height==5 && level.offset==0);
    CHECK(fvm_graphics_texture_level(device,texture,0,1,&level)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device,texture,0,0,readback,sizeof(readback))==FVM_OK);
    for (i=0;i<sizeof(data);i+=4)
    {
        CHECK(!readback[i] && !readback[i+1] && !readback[i+2] && !readback[i+3]);
        data[i]=255;data[i+1]=0;data[i+2]=0;data[i+3]=255;
    }
    CHECK(fvm_graphics_texture_upload(device,texture,0,0,data,sizeof(data))==FVM_OK);
    CHECK(fvm_graphics_texture_upload(device,texture,0,1,data,sizeof(data))==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_sampler_init(&sampler)==FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,-1,2,0,&sampler,out)==FVM_OK && out[0]==1 && out[1]==0);
    sampler.address_v=FVM_GRAPHICS_TEXTURE_REPEAT;
    out[0]=7;
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0,0,0,&sampler,out)==FVM_INVALID_ARGUMENT && out[0]==7);
    sampler.address_v=FVM_GRAPHICS_TEXTURE_CLAMP;
    sampler.mip=FVM_GRAPHICS_MIP_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0,0,0,&sampler,out)==FVM_INVALID_ARGUMENT && out[0]==7);
    sampler.mip=FVM_GRAPHICS_MIP_NONE;
    sampler.filter=FVM_GRAPHICS_TEXTURE_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out)==FVM_OK && out[0]==1);
    CHECK(render(device,texture));
    CHECK(fvm_graphics_texture_dispose(device,texture)==FVM_OK);
    CHECK(fvm_graphics_texture_is_rectangle(device,texture,&rectangle)==FVM_INVALID_ARGUMENT && rectangle==1);
    usage.struct_size=sizeof(usage);
    CHECK(fvm_graphics_device_lose(device)==FVM_OK && fvm_graphics_device_info(device,&usage)==FVM_OK && !usage.used_bytes);
    return 1;
}


/* EN: Exact byte/slot boundary, unchanged handle and recovery after free.
 * RU: Точная граница байтов/слотов, неизменный токен и восстановление после free. */
static int budget(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device=NULL;
    FVM_GraphicsHandle a,b;
    FVM_GraphicsDeviceInfo usage;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    config.byte_limit=60;
    config.buffer_limit=1;
    CHECK(fvm_graphics_device_create_cpu(&config,&device)==FVM_OK);
    CHECK(fvm_graphics_texture_create_rectangle(device,3,5,&a)==FVM_OK);
    b=a;
    CHECK(fvm_graphics_texture_create_rectangle(device,1,1,&b)==FVM_OUT_OF_MEMORY && b.token==a.token);
    usage.struct_size=sizeof(usage);
    CHECK(fvm_graphics_device_info(device,&usage)==FVM_OK && usage.used_bytes==60 && usage.buffers==1);
    CHECK(fvm_graphics_texture_dispose(device,a)==FVM_OK);
    CHECK(fvm_graphics_texture_create_rectangle(device,4,4,&b)==FVM_OUT_OF_MEMORY && b.token==a.token);
    CHECK(fvm_graphics_texture_create_rectangle(device,1,1,&b)==FVM_OK && b.token!=a.token);
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN/RU: Independent executable / Независимый тест. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device=NULL,*other=NULL;
    int ok=fvm_graphics_device_config_init(&config)==FVM_OK &&
        fvm_graphics_device_create_cpu(&config,&device)==FVM_OK &&
        fvm_graphics_device_create_cpu(&config,&other)==FVM_OK && run(device,other) && budget();
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    if (ok) puts("Rectangle texture NPOT, format, clamp/no-mip, draw rollback, target and lifecycle: PASS");
    return ok?0:1;
}
