/* Copyright (c) 2026 bhgv
 * EN: Late failure and accounting for the internal Stage3D MRT path.
 * RU: Поздний отказ и учёт памяти во внутреннем пути MRT Stage3D.
 */
#include "../src/capi/graphics_target_private.h"
#include "flashvm/graphics_target.h"


/* EN: Borrow three existing base faces and a bound shader. Compare the
 * last rejected resolve against the exact previous colors, depth and samples.
 * RU: Заимствовать три грани и привязанный шейдер. Сравнить отказ последнего
 * усреднения с точными предыдущими цветами, глубиной и пробами. */
static int scoped_mrt(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,FVM_GraphicsHandle ib)
{
    const FVM_GraphicsHandle first=a->color[0].texture;
    const FVM_GraphicsHandle second=a->color[1].texture;
    const FVM_GraphicsHandle third=a->color[2].texture;
    const float color[]={-2,3,4,1, 1,1,1,1, 3,4,2,1, .25f,0,0,0};
    FVM_RasterColor clear={0,0,0,255};
    unsigned char depth[1024],main_samples[2048],aux_samples[1024],cube_samples[2048];
    unsigned char primary[512],secondary[256],cube[512],result[512];
    unsigned long retained,limit=d->config.byte_limit;
    size_t units,cost;
    CHECK(fvm_graphics_device_configure_reference_multisample(d,8,8,1,0)==FVM_OK);
    retained=d->info.used_bytes;
    CHECK(fvm_graphics_device_set_render_texture_multisample(d,first,0,4,1)==FVM_OK);
    CHECK(fvm_graphics_target_attach_color(d,1,second,0,4,1)==FVM_OK);
    CHECK(d->info.used_bytes==retained+4096UL);
    d->config.byte_limit=d->info.used_bytes+1023UL;
    CHECK(fvm_graphics_target_attach_color(d,1,third,5,4,1)==FVM_OUT_OF_MEMORY &&
        d->target.aux[0].texture.token==second.token && d->info.used_bytes==retained+4096UL);
    d->config.byte_limit=limit;
    CHECK(fvm_graphics_target_attach_color(d,1,third,5,4,1)==FVM_OK &&
        d->info.used_bytes==retained+5120UL);
    CHECK(fvm_graphics_target_attach_color(d,1,second,0,4,1)==FVM_OK &&
        fvm_graphics_target_attach_color(d,2,third,5,4,1)==FVM_OK && d->info.used_bytes==retained+6144UL);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,a,ib,0,1,NULL,NULL,NULL,0,NULL,NULL)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,color,16)==FVM_OK);
    CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,clear,1,7)==FVM_OK);
    units=1000000U;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&units)==FVM_OK);
    cost=1000000U-units;
    CHECK(cost>1 && !d->target.aux[1].dirty);
    CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,clear,1,7)==FVM_OK);
    CHECK(fvm_graphics_texture_read_half(d,first,0,0,primary,sizeof(primary))==FVM_OK &&
        fvm_graphics_texture_read(d,second,0,0,secondary,sizeof(secondary))==FVM_OK &&
        fvm_graphics_texture_read_half(d,third,5,0,cube,sizeof(cube))==FVM_OK);
    memcpy(depth,d->target.depth,sizeof(depth));
    memcpy(main_samples,d->target.colors,sizeof(main_samples));
    memcpy(aux_samples,d->target.aux[0].colors,sizeof(aux_samples));
    memcpy(cube_samples,d->target.aux[1].colors,sizeof(cube_samples));
    units=cost-1U;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&units)==FVM_UNSUPPORTED);
    CHECK(d->target.colors_dirty && d->target.aux[0].dirty && d->target.aux[1].dirty);
    CHECK(!memcmp(depth,d->target.depth,sizeof(depth)) &&
        !memcmp(main_samples,d->target.colors,sizeof(main_samples)) &&
        !memcmp(aux_samples,d->target.aux[0].colors,sizeof(aux_samples)) &&
        !memcmp(cube_samples,d->target.aux[1].colors,sizeof(cube_samples)));
    CHECK(fvm_graphics_texture_read_half(d,first,0,0,result,sizeof(primary))==FVM_OK &&
        !memcmp(result,primary,sizeof(primary)));
    CHECK(fvm_graphics_texture_read(d,second,0,0,result,sizeof(secondary))==FVM_OK &&
        !memcmp(result,secondary,sizeof(secondary)));
    CHECK(fvm_graphics_texture_read_half(d,third,5,0,result,sizeof(cube))==FVM_OK &&
        !memcmp(result,cube,sizeof(cube)));
    CHECK(fvm_graphics_device_configure_reference_multisample(d,8,8,1,0)==FVM_OK &&
        d->info.used_bytes==retained && !d->target.aux_mask);
    return 1;
}
