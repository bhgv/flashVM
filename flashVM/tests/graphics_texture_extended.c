/* Copyright (c) 2026 bhgv
 * EN: Extended reference allocation, mip boundaries and transactional budget.
 * RU: Расширенное выделение, границы mip и транзакционный бюджет.
 */
#include "flashvm/graphics_texture.h"
#include "flashvm/graphics_target.h"
#include "flashvm/graphics_sampler.h"
#include "../src/capi/graphics_device_internal.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"extended texture:%d: %s\n",__LINE__,#x); return 1; } } while (0)

int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsTextureInfo info;
    FVM_GraphicsTextureLevel level;
    FVM_GraphicsSamplerState sampler;
    float sampled[4];
    FVM_GraphicsHandle texture, rectangle, refused;
    const unsigned char pixel[4]={13,27,51,255};
    unsigned char actual[4];
    int is_rect=0;
    unsigned int w,h;
    const FVM_RasterColor green={0,255,0,255};
    info.struct_size=sizeof(info);
    CHECK(fvm_graphics_texture_layout_extended(4096,4096,0,0,&info)==FVM_OK &&
        info.width==4096 && info.height==4096 && info.faces==1 && info.levels==13 && info.bytes==89478484UL);
    CHECK(fvm_graphics_texture_layout(4096,4096,1,0,&info)==FVM_INVALID_ARGUMENT && info.levels==13);
    CHECK(fvm_graphics_texture_layout_extended(4097,1,0,0,&info)==FVM_INVALID_ARGUMENT && info.levels==13);
    CHECK(fvm_graphics_texture_layout_extended(4095,3,1,1,&info)==FVM_OK && info.bytes==4095UL*3*4);
    CHECK(fvm_graphics_texture_layout_extended(4095,3,0,1,&info)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_layout_extended(4096,4096,14,0,&info)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    config.byte_limit=96UL*1024UL*1024UL;
    CHECK(fvm_graphics_device_create_cpu(&config,&device)==FVM_OK);
    CHECK(fvm_graphics_texture_create_extended(device,4096,4096,0,0,&texture)==FVM_OK);
    level.struct_size=sizeof(level);
    CHECK(fvm_graphics_texture_level(device,texture,0,0,&level)==FVM_OK && level.bytes==67108864UL);
    CHECK(fvm_graphics_texture_level(device,texture,0,12,&level)==FVM_OK &&
        level.width==1 && level.height==1 && level.offset==89478480UL && level.bytes==4);
    CHECK(fvm_graphics_texture_upload(device,texture,0,12,pixel,sizeof(pixel))==FVM_OK);
    CHECK(fvm_graphics_texture_read(device,texture,0,12,actual,sizeof(actual))==FVM_OK &&
        actual[0]==13 && actual[1]==27 && actual[2]==51 && actual[3]==255);
    CHECK(fvm_graphics_sampler_init(&sampler)==FVM_OK);
    sampler.mip=FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5f,0.5f,12.0f,&sampler,sampled)==FVM_OK &&
        sampled[0]>0.050f && sampled[0]<0.052f && sampled[3]==1.0f);
    refused=texture;
    CHECK(fvm_graphics_texture_create_extended(device,4096,4096,1,0,&refused)!=FVM_OK &&
        refused.owner==texture.owner && refused.token==texture.token);
    CHECK(fvm_graphics_texture_create_extended(device,4095,3,1,1,&rectangle)==FVM_OK);
    CHECK(fvm_graphics_texture_is_rectangle(device,rectangle,&is_rect)==FVM_OK && is_rect==1);
    CHECK(fvm_graphics_device_configure_reference_depth(device,2,2)==FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(device,rectangle,0,0)==FVM_OK);
    CHECK(fvm_graphics_device_render_size(device,&w,&h)==FVM_OK && w==4095 && h==3);
    CHECK(fvm_graphics_device_clear(device,green)==FVM_OK);
    CHECK(fvm_graphics_device_set_render_back(device)==FVM_OK);
    sampler.mip=FVM_GRAPHICS_MIP_NONE;
    CHECK(fvm_graphics_texture_sample_face(device,rectangle,0,1.0f,1.0f,0.0f,&sampler,sampled)==FVM_OK &&
        sampled[0]==0.0f && sampled[1]==1.0f && sampled[2]==0.0f && sampled[3]==1.0f);
    CHECK(fvm_graphics_texture_dispose(device,rectangle)==FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device,texture)==FVM_OK);
    device->constrained_profile=1;
    CHECK(fvm_graphics_texture_create_extended(device,4096,1,0,0,&refused)==FVM_UNSUPPORTED);
    fvm_graphics_device_destroy(device);
    puts("extended texture 4096 allocation, mip and rectangle target PASS");
    return 0;
}
