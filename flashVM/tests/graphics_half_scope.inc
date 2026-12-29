/* Copyright (c) 2026 bhgv
 * EN: Independent half-color and per-sample depth checks using the MSAA fixture.
 * RU: Независимая проверка half и глубины каждой пробы на стенде MSAA.
 */
#include "flashvm/graphics_texture_half.h"
#include "../src/capi/graphics_half_private.h"


/* EN: Compare each retained sample and the resolved image against explicit
 * quad gradients. Killed samples keep the uploaded HDR values and original S8.
 * RU: Сверить пробы и итог с явными градиентами. Отброшенные пробы
 * сохраняют исходные значения HDR и S8. */
static int half_samples(FVM_GraphicsDevice *d, FVM_GraphicsHandle t, unsigned int n)
{
    unsigned char resolved[128], depth[512], rgba[80];
    unsigned int x,y,s,lane;
    const unsigned int pattern=n==2?0U:n==4?1U:2U;
    CHECK(fvm_graphics_texture_read_half(d,t,4,0,resolved,sizeof(resolved))==FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(d,depth,64*n)==FVM_OK);
    memset(rgba,0xcd,sizeof(rgba));
    CHECK(fvm_graphics_device_copy_render_target(d,rgba,4,4,20,sizeof(rgba),0)==FVM_OK);
    for (y=0;y<4;++y)
    {
        for (x=0;x<4;++x)
        {
            double sum[4]={0,0,0,0};
            double value[4];
            unsigned int p=y*4+x;
            for (s=0;s<n;++s)
            {
                const double sx=xy[pattern][s][0],sy=xy[pattern][s][1];
                const int killed=-1+(x+sx)*.5<.25;
                const size_t k=p*n+s;
                CHECK(fvm_graphics_half_texel(d->target.colors+8*k,value)==FVM_OK);
                CHECK(value[0]==(killed?-2:.5+.5*(-1+((x&~1U)+sx)*.5+.25)));
                CHECK(value[1]==(killed?3:.5+.5*(1-((y|1U)+sy)*.5+.25)));
                CHECK(value[2]==0 && value[3]==(killed?.5:1));
                CHECK(depth[k*4]==0 && depth[k*4+1]==0 && depth[k*4+2]==(killed?128:64) &&
                    depth[k*4+3]==(killed?7:42));
                for (lane=0;lane<4;++lane)
                {
                    sum[lane]+=value[lane];
                }
            }
            CHECK(fvm_graphics_half_texel(resolved+p*8,value)==FVM_OK);
            for (lane=0;lane<4;++lane)
            {
                const double v=sum[lane]/n;
                const unsigned char expected=v<=0?0:v>=1?255:(unsigned char)(v*255+.5);
                CHECK(value[lane]==v && rgba[y*20+x*4+lane]==expected);
            }
            if (x<2)
            {
                CHECK(resolved[p*8+5]==0x80);
            }
        }
        CHECK(rgba[y*20+16]==0xcd && rgba[y*20+19]==0xcd);
    }
    return 1;
}


/* EN: Select a half cube face with N samples. Check accounting, clear, dirty
 * re-expansion, exact work failure, retained colors, D24S8 and scope cleanup.
 * RU: Выбрать грань half с N пробами. Проверить бюджет, очистку, повторное
 * разворачивание, отказ, сохранение цветов, D24S8 и удаление области. */
static int half_scope(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,FVM_GraphicsHandle ib,unsigned int n)
{
    FVM_GraphicsHandle t;
    FVM_GraphicsDeviceInfo before,after;
    FVM_RasterColor clear={37,64,192,10};
    const unsigned char initial[8]={0,0xc0,0,0x42,0,0x80,0,0x38};
    unsigned char pixels[128],saved[1024],depth[512],bytes[64],other[128];
    size_t i,budget,cost;
    CHECK(fvm_graphics_device_configure(d,4,4)==FVM_OK);
    CHECK(shader(d,h,1));
    CHECK(fvm_graphics_texture_create_encoded(d,4,4,6,0,FVM_GRAPHICS_TEXTURE_RGBA16F,&t)==FVM_OK);
    before.struct_size=after.struct_size=sizeof(before);
    CHECK(fvm_graphics_device_info(d,&before)==FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture_multisample(d,t,4,n,1)==FVM_OK);
    CHECK(fvm_graphics_device_info(d,&after)==FVM_OK && after.used_bytes==before.used_bytes+192*n);
    CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,clear,.5,7)==FVM_OK);
    CHECK(fvm_graphics_device_copy_render_target(d,bytes,4,4,16,64,0)==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(bytes[4*i]==37 && bytes[4*i+1]==64 && bytes[4*i+2]==192 && bytes[4*i+3]==10);
        memcpy(pixels+8*i,initial,8);
    }
    CHECK(fvm_graphics_device_set_depth_state(d,1,1,FVM_GRAPHICS_COMPARE_LESS)==FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_reference(d,42,255,255)==FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(d,FVM_GRAPHICS_CULL_FRONT_AND_BACK,
        FVM_GRAPHICS_COMPARE_ALWAYS,FVM_GRAPHICS_STENCIL_SET,FVM_GRAPHICS_STENCIL_KEEP,
        FVM_GRAPHICS_STENCIL_KEEP)==FVM_OK);
    CHECK(fvm_graphics_texture_upload_half(d,t,4,0,pixels,sizeof(pixels))==FVM_OK);
    budget=100000;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_OK);
    cost=100000-budget;
    CHECK(!d->target.colors_dirty && half_samples(d,t,n));
    CHECK(fvm_graphics_texture_upload_half(d,t,3,0,pixels,sizeof(pixels))==FVM_OK && !d->target.colors_dirty);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK && half_samples(d,t,n));
    CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH |
        FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL,clear,.5,7)==FVM_OK);
    CHECK(fvm_graphics_texture_upload_half(d,t,4,0,pixels,sizeof(pixels))==FVM_OK && d->target.colors_dirty);
    memcpy(saved,d->target.colors,128*n);
    memcpy(depth,d->target.depth,64*n);
    budget=cost-1;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_ERROR);
    CHECK(d->target.colors_dirty && !memcmp(saved,d->target.colors,128*n) && !memcmp(depth,d->target.depth,64*n));
    CHECK(fvm_graphics_texture_read_half(d,t,4,0,other,128)==FVM_OK && !memcmp(other,pixels,128));
    budget=cost;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_OK && !budget);
    CHECK(half_samples(d,t,n));
    CHECK(fvm_graphics_texture_read_half(d,t,3,0,other,128)==FVM_OK && !memcmp(other,pixels,128));
    CHECK(fvm_graphics_device_set_render_back(d)==FVM_OK);
    CHECK(fvm_graphics_device_info(d,&after)==FVM_OK && after.used_bytes==before.used_bytes);
    CHECK(fvm_graphics_texture_dispose(d,t)==FVM_OK);
    return 1;
}
