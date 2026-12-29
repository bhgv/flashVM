/* Copyright (c) 2026 bhgv
 * EN: Mixed-target blend oracle, included by graphics_texture_half_draw.c.
 * RU: Эталон смешивания разных целей для graphics_texture_half_draw.c.
 */


/* EN: Run every pair against one negative HDR source and a positive destination.
 * The dyadic values below are exactly representable even after blending.
 * RU: Проверить все пары с отрицательным HDR-источником и положительной целью.
 * Двоичные дроби остаются точно представимыми после смешивания. */
static int factor_pairs(FVM_GraphicsDevice *d, const FVM_GraphicsMrtAttachments2 *a, FVM_GraphicsHandle ib)
{
    const float color[] = {-2,3,1,.25f, .5f,.5f,.5f,.5f, -2,3,1,.25f, .25f,0,0,0};
    const double red[] = {0,1,-2,3,.25,.75,1.5,-.5,.5,.5};
    const double green[] = {0,1,3,-2,.25,.75,-1,2,.5,.5};
    const double alpha[] = {0,1,.25,.75,.25,.75,.5,.5,.5,.5};
    const unsigned char initial[] = {0,0x3e,0,0xbc,0,0x80,0,0x38};
    FVM_GraphicsPipelineState state;
    unsigned char data[128], actual[128], byte[64];
    unsigned int s, t, i;
    double pixel[4];
    CHECK(fvm_graphics_pipeline_init(&state,4,4)==FVM_OK);
    state.color_mask = FVM_GRAPHICS_WRITE_ALL & ~FVM_GRAPHICS_WRITE_BLUE;
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,color,16)==FVM_OK);
    for (i=0;i<16;++i)
    {
        memcpy(data+8*i,initial,8);
    }
    for (s=0;s<FVM_GRAPHICS_FACTOR_COUNT;++s)
    {
        for (t=0;t<FVM_GRAPHICS_FACTOR_COUNT;++t)
        {
            memset(byte,0,sizeof(byte));
            CHECK(fvm_graphics_texture_upload_half(d,a->color[0].texture,0,1,data,128)==FVM_OK);
            CHECK(fvm_graphics_texture_upload(d,a->color[1].texture,0,1,byte,64)==FVM_OK);
            CHECK(fvm_graphics_texture_upload_half(d,a->color[2].texture,5,1,data,128)==FVM_OK);
            state.blend=(FVM_GraphicsBlend)(FVM_GRAPHICS_BLEND_FACTORS_BASE+s*FVM_GRAPHICS_FACTOR_COUNT+t);
            CHECK(fvm_graphics_device_draw_triangles_mrt2(d,a,ib,0,1,&state,NULL,NULL,0,NULL,NULL)==FVM_OK);
            CHECK(fvm_graphics_texture_read_half(d,a->color[0].texture,0,1,actual,128)==FVM_OK);
            for (i=0;i<16;++i)
            {
                CHECK(fvm_graphics_half_texel(actual+i*8,pixel)==FVM_OK);
                CHECK(pixel[0]==-2*red[s]+1.5*red[t] && pixel[1]==3*green[s]-green[t]);
                CHECK(pixel[3]==.25*alpha[s]+.5*alpha[t]);
                CHECK(actual[i*8+4]==0 && actual[i*8+5]==0x80);
            }
            CHECK(fvm_graphics_texture_read_half(d,a->color[2].texture,5,1,byte,64)==FVM_INVALID_ARGUMENT);
            CHECK(fvm_graphics_texture_read_half(d,a->color[2].texture,5,1,data,128)==FVM_OK);
            CHECK(!memcmp(data,actual,128));
            for (i=0;i<16;++i)
            {
                memcpy(data+8*i,initial,8);
            }
        }
    }
    return 1;
}


/* EN: Straight alpha, transparent no-op and late factor overflow with rollback.
 * RU: Прямая альфа, прозрачный источник и позднее переполнение с откатом. */
static int blend_edges(FVM_GraphicsDevice *d, const FVM_GraphicsMrtAttachments2 *a, FVM_GraphicsHandle ib)
{
    float c[]={-2,3,0,.5f, .5f,.5f,.5f,.5f, 1,1,1,0, .25f,0,0,0};
    unsigned char depth[64], bytes[128];
    double pixel[4];
    FVM_GraphicsPipelineState state;
    CHECK(fvm_graphics_pipeline_init(&state,4,4)==FVM_OK && reset(d,a,depth));
    state.blend=FVM_GRAPHICS_BLEND_SOURCE_OVER;
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,c,16)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,a,ib,0,1,&state,NULL,NULL,0,NULL,NULL)==FVM_OK);
    CHECK(fvm_graphics_texture_read_half(d,a->color[0].texture,0,1,bytes,128)==FVM_OK);
    CHECK(fvm_graphics_half_texel(bytes,pixel)==FVM_OK && pixel[0]==-1 && pixel[1]==1.75 && pixel[3]==1);
    CHECK(fvm_graphics_texture_read_half(d,a->color[2].texture,5,1,bytes,128)==FVM_OK);
    CHECK(!memcmp(bytes,initial_half,8));
    CHECK(reset(d,a,depth));
    c[8]=256;
    state.blend=(FVM_GraphicsBlend)(FVM_GRAPHICS_BLEND_FACTORS_BASE+
        FVM_GRAPHICS_FACTOR_SOURCE_COLOR*FVM_GRAPHICS_FACTOR_COUNT+FVM_GRAPHICS_FACTOR_ONE);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,4,c,16)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,a,ib,0,1,&state,NULL,NULL,0,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(verify(d,a,depth,0));
    state.color_mask=0;
    CHECK(fvm_graphics_device_draw_triangles_mrt2(d,a,ib,0,1,&state,NULL,NULL,0,NULL,NULL)==FVM_OK);
    CHECK(verify(d,a,depth,0));
    return 1;
}
