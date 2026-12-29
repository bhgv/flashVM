/* Copyright (c) 2026 bhgv
 * EN: Mixed sample arrays, independent masks, blend state, resolve and rollback.
 * RU: Смешанные пробы, отдельные маски, смешивание, усреднение и откат.
 */
#include "flashvm/graphics_render_mrt_ex.h"


/* EN: Alternate passing and failing D24 values, retaining distinct stencil.
 * RU: Чередовать проходящие и непроходящие D24 с разными значениями S8. */
static void alternating_depth(unsigned char *depth, unsigned int n)
{
    unsigned int i;
    for (i=0;i<16*n;++i)
    {
        depth[4*i]=0;
        depth[4*i+1]=0;
        depth[4*i+2]=i%2?128:0;
        depth[4*i+3]=(unsigned char)i;
    }
}


/* EN: Verify every resolved texel after the first or second half draw.
 * RU: Сверить все итоговые тексели после первой или второй отрисовки. */
static int mixed_result(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,
    double red,unsigned int green,double blue)
{
    unsigned char first[128],second[64],third[128];
    double pixel[4];
    unsigned int i;
    CHECK(fvm_graphics_texture_read_half(d,a->color[0].texture,0,1,first,128)==FVM_OK);
    CHECK(fvm_graphics_texture_read(d,a->color[1].texture,0,1,second,64)==FVM_OK);
    CHECK(fvm_graphics_texture_read_half(d,a->color[2].texture,5,1,third,128)==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(fvm_graphics_half_texel(first+8*i,pixel)==FVM_OK);
        CHECK(pixel[0]==red && pixel[1]==.5 && pixel[3]==1);
        CHECK(second[4*i]==11 && second[4*i+1]==green && second[4*i+2]==31 && second[4*i+3]==41);
        CHECK(fvm_graphics_half_texel(third+8*i,pixel)==FVM_OK);
        CHECK(pixel[0]==0 && pixel[1]==.5 && pixel[2]==blue && pixel[3]==1);
    }
    return 1;
}


/* EN: Shader emits three colors plus od. Use per-slot overrides on the first
 * two and the common blue mask on the third. Compare public sample storage,
 * depth, and the final textures. Force the last resolve callback to fail.
 * RU: Три цвета и od. Первые две маски отдельные, третья общая синяя.
 * Сверить массивы, глубину и текстуры. Отклонить последний callback. */
static int mixed_msaa(FVM_GraphicsDevice *d,const FVM_GraphicsMrtAttachments2 *a,
    FVM_GraphicsHandle ib,unsigned int n)
{
    const float color[]={-2,3,4,1, 1,1,1,1, 3,4,2,1, .25f,0,0,0};
    FVM_GraphicsMrtOptions opts,bad;
    FVM_GraphicsPipelineState state;
    unsigned char depth[512],saved_depth[512],first[1024],second[512],third[1024];
    unsigned char saved_first[1024],saved_second[512],saved_third[1024];
    double pixel[4];
    unsigned int i;
    size_t units,cost;
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,color,16)==FVM_OK);
    CHECK(fvm_graphics_pipeline_init(&state,4,4)==FVM_OK);
    state.depth_test=state.depth_write=1;
    state.compare=FVM_GRAPHICS_COMPARE_LESS;
    state.color_mask=FVM_GRAPHICS_WRITE_BLUE;
    memset(&opts,0,sizeof(opts));
    opts.struct_size=sizeof(opts);
    opts.samples=n;
    opts.overrides=3;
    opts.color[0].blend=(FVM_GraphicsBlend)(FVM_GRAPHICS_BLEND_FACTORS_BASE+
        FVM_GRAPHICS_FACTOR_ONE*FVM_GRAPHICS_FACTOR_COUNT+FVM_GRAPHICS_FACTOR_ONE);
    opts.color[0].color_mask=FVM_GRAPHICS_WRITE_RED;
    opts.color[1].color_mask=FVM_GRAPHICS_WRITE_GREEN;
    opts.color[0].samples=first;
    opts.color[1].samples=second;
    opts.color[2].samples=third;
    opts.color[0].sample_bytes=opts.color[2].sample_bytes=128*n;
    opts.color[1].sample_bytes=64*n;
    CHECK(reset(d,a,depth));
    alternating_depth(depth,n);
    units=1000000;
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,a,&opts,ib,0,1,&state,NULL,depth,64*n,charge,&units)==FVM_OK);
    cost=1000000-units;
    CHECK(mixed_result(d,a,-1,138,1));
    for (i=0;i<16*n;++i)
    {
        CHECK(fvm_graphics_half_texel(first+8*i,pixel)==FVM_OK);
        CHECK(pixel[0]==(i%2?-2:0) && pixel[1]==.5 && pixel[3]==1);
        CHECK(second[4*i+1]==(i%2?255:21));
        CHECK(fvm_graphics_half_texel(third+8*i,pixel)==FVM_OK);
        CHECK(pixel[2]==(i%2?2:ldexp(1.0,-24)));
        CHECK(depth[4*i+2]==(i%2?64:0) && depth[4*i+3]==i);
    }
    for (i=0;i<3;++i)
    {
        opts.color[i].load_samples=1;
    }
    alternating_depth(depth,n);
    memcpy(saved_depth,depth,64*n);
    memcpy(saved_first,first,128*n);
    memcpy(saved_second,second,64*n);
    memcpy(saved_third,third,128*n);
    units=cost-1;
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,a,&opts,ib,0,1,&state,NULL,depth,64*n,charge,&units)==FVM_UNSUPPORTED);
    CHECK(units==16*n-1 && mixed_result(d,a,-1,138,1));
    CHECK(!memcmp(depth,saved_depth,64*n) && !memcmp(first,saved_first,128*n) &&
        !memcmp(second,saved_second,64*n) && !memcmp(third,saved_third,128*n));
    third[128*n-1]=0x7c;
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,a,&opts,ib,0,1,&state,NULL,depth,64*n,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(third[128*n-1]==0x7c && !memcmp(depth,saved_depth,64*n) && mixed_result(d,a,-1,138,1));
    memcpy(third,saved_third,128*n);
    units=cost;
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,a,&opts,ib,0,1,&state,NULL,depth,64*n,charge,&units)==FVM_OK && !units);
    CHECK(mixed_result(d,a,-2,138,1));
    for (i=0;i<16*n;++i)
    {
        CHECK(fvm_graphics_half_texel(first+8*i,pixel)==FVM_OK && pixel[0]==(i%2?-4:0));
    }
    for (i=0;i<10;++i)
    {
        bad=opts;
        switch (i)
        {
            case 0: --bad.struct_size; break;
            case 1: bad.samples=3; break;
            case 2: bad.overrides|=8; break;
            case 3: bad.color[2].color_mask=1; break;
            case 4: bad.color[0].color_mask=16; break;
            case 5: --bad.color[1].sample_bytes; break;
            case 6: bad.color[1].samples=NULL; break;
            case 7: bad.color[2].load_samples=2; break;
            case 8: bad.color[1].blend=(FVM_GraphicsBlend)102; break;
            default: bad.samples=1; break;
        }
        CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,a,&bad,ib,0,0,NULL,NULL,NULL,0,NULL,NULL)==FVM_INVALID_ARGUMENT);
    }
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,a,&opts,ib,0,1,&state,NULL,depth,64,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(mixed_result(d,a,-2,138,1));
    memset(opts.color,0,sizeof(opts.color));
    opts.overrides=0;
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,a,&opts,ib,0,1,NULL,NULL,NULL,0,NULL,NULL)==FVM_OK);
    CHECK(fvm_graphics_texture_read_half(d,a->color[0].texture,0,1,first,128)==FVM_OK);
    CHECK(fvm_graphics_half_texel(first,pixel)==FVM_OK && pixel[0]==-2 && pixel[1]==3 && pixel[2]==4);
    return 1;
}


/* EN: A 2048-square half level fits the device. At 8x its sample storage
 * fills the whole transient cap, leaving no room for resolve. No draw needed.
 * RU: Уровень half 2048 помещается в устройство. При 8x пробы исчерпывают
 * весь лимит без места для resolve. Проверка не требует рисования. */
static int scratch_cap(FVM_GraphicsDevice *d,FVM_GraphicsHandle ib)
{
    FVM_GraphicsMrtAttachments2 a;
    FVM_GraphicsMrtOptions o;
    memset(&a,0,sizeof(a));
    memset(&o,0,sizeof(o));
    a.struct_size=sizeof(a);
    o.struct_size=sizeof(o);
    CHECK(fvm_graphics_texture_create_encoded(d,2048,2048,1,1,FVM_GRAPHICS_TEXTURE_RGBA16F,&a.color[0].texture)==FVM_OK);
    o.samples=4;
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,&a,&o,ib,0,0,NULL,NULL,NULL,0,NULL,NULL)==FVM_OK);
    o.samples=8;
    CHECK(fvm_graphics_device_draw_triangles_mrt_ex(d,&a,&o,ib,0,0,NULL,NULL,NULL,0,NULL,NULL)==FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_dispose(d,a.color[0].texture)==FVM_OK);
    return 1;
}
