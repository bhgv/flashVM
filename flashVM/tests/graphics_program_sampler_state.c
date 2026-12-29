/* Copyright (c) 2026 bhgv
 * EN: Effective fs state, ignoresampler, preflight and work accounting.
 * RU: Эффективное состояние fs, ignoresampler, проверка и учёт работы.
 */
#include "graphics_tex_wire_fixture.h"

static int run(void)
{
    const unsigned char quad[]={255,0,0,255,0,255,0,255,0,0,255,255,255,255,0,255};
    const unsigned char white[]={255,255,255,255};
    const Operand va0={AGAL_ATTRIBUTE,0,IDENTITY},va1={AGAL_ATTRIBUTE,1,IDENTITY};
    const Operand uv={AGAL_VARYING,0,IDENTITY},unused={0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device=NULL;
    FVM_GraphicsHandle program,ignored,pot,rect,other;
    FVM_GraphicsShaderInputs input;
    FvmRasterInput raster[FVM_FRAGMENT_SAMPLES];
    FVM_GraphicsShaderOutputs2 raster_out;
    FVM_GraphicsShaderOutputs out,before;
    FVM_GraphicsSamplerState state,actual;
    Movie vertex,fragment,wire,bad;
    unsigned int reads,helpers,faces;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device)==FVM_OK);
    CHECK(fvm_graphics_program_create(device,&program)==FVM_OK);
    CHECK(fvm_graphics_program_create(device,&ignored)==FVM_OK);
    CHECK(fvm_graphics_program_create(device,&other)==FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,2,1,0,&pot)==FVM_OK);
    CHECK(fvm_graphics_texture_create_rectangle(device,2,2,&rect)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(device,pot,0,0,quad,sizeof(quad))==FVM_OK);
    CHECK(fvm_graphics_texture_upload(device,pot,0,1,white,sizeof(white))==FVM_OK);
    CHECK(fvm_graphics_texture_upload(device,rect,0,0,quad,sizeof(quad))==FVM_OK);
    CHECK(fvm_graphics_texture_bind(device,0,pot)==FVM_OK);
    begin(&vertex,0);
    emit(&vertex,AGAL_MOV,AGAL_OUTPUT,0,15,va0,unused);
    emit(&vertex,AGAL_MOV,AGAL_VARYING,0,15,va1,unused);
    begin(&fragment,1);
    emit_tex(&fragment,AGAL_OUTPUT,0,15,uv,0,8,0,0,0,0);
    wire=fragment;wire.data[7+16+6]=4;
    CHECK(upload(device,program,&vertex,&fragment)==FVM_OK);
    CHECK(upload(device,other,&vertex,&fragment)==FVM_OK);
    CHECK(upload(device,ignored,&vertex,&wire)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_upload_options(device,ignored,vertex.data,vertex.size,wire.data,wire.size,
        FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE)==FVM_OK);
    bad=wire;bad.data[7+16+6]|=1;
    CHECK(fvm_graphics_program_upload_options(device,ignored,vertex.data,vertex.size,bad.data,bad.size,
        FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    CHECK(fvm_graphics_sampler_init(&actual)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state(device,0,&actual)==FVM_OK &&
        actual.address_u==FVM_GRAPHICS_TEXTURE_REPEAT && actual.address_v==FVM_GRAPHICS_TEXTURE_REPEAT);
    memset(&input,0,sizeof(input));input.struct_size=sizeof(input);
    memset(&out,0,sizeof(out));out.struct_size=sizeof(out);
    input.varyings[0][0]=input.varyings[0][1]=1.25f;
    CHECK(fvm_graphics_program_bind(device,ignored)==FVM_OK);
    CHECK(fvm_graphics_program_run(device,ignored,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==1 && out.output[1]==0 && out.output[2]==0);
    CHECK(fvm_graphics_program_bind(device,program)==FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==1 && out.output[1]==1 && out.output[2]==0);
    state.address_u=FVM_GRAPHICS_TEXTURE_REPEAT;
    CHECK(fvm_graphics_program_set_sampler_state(device,0,&state)==FVM_OK);
    CHECK(fvm_graphics_program_set_sampler_state(device,1,&state)==FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==0 && out.output[1]==0 && out.output[2]==1);
    CHECK(fvm_graphics_program_run(device,other,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==1 && out.output[1]==1 && out.output[2]==0);
    CHECK(fvm_graphics_program_sampler(device,program,0,&faces,&actual)==FVM_OK &&
        actual.address_u==FVM_GRAPHICS_TEXTURE_CLAMP); /* Declared vs effective. */
    CHECK(fvm_graphics_program_get_sampler_state(device,0,&actual)==FVM_OK &&
        actual.address_u==FVM_GRAPHICS_TEXTURE_REPEAT);
    CHECK(fvm_graphics_program_bind(device,ignored)==FVM_OK);
    CHECK(fvm_graphics_program_run(device,ignored,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==0 && out.output[2]==1);
    CHECK(fvm_graphics_program_bind(device,program)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state(device,0,&actual)==FVM_OK &&
        actual.address_u==FVM_GRAPHICS_TEXTURE_CLAMP);
    CHECK(fvm_graphics_program_get_sampler_state(device,1,&actual)==FVM_OK &&
        actual.address_u==FVM_GRAPHICS_TEXTURE_REPEAT);
    state.filter=FVM_GRAPHICS_TEXTURE_LINEAR;state.mip=FVM_GRAPHICS_MIP_LINEAR;
    CHECK(fvm_graphics_program_set_sampler_state(device,0,&state)==FVM_OK);
    CHECK(fvm_graphics_program_preflight_textures(device,program,NULL,0,&reads,&helpers,NULL)==FVM_OK &&
        reads==24 && helpers==2);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==1 && out.output[1]==1 && out.output[2]==1);
    memset(raster,0,sizeof(raster));
    memcpy(raster[0].varyings,input.varyings,sizeof(input.varyings));
    raster[1]=raster[0];
    raster[2]=raster[0];
    raster_out.struct_size=sizeof(raster_out);
    raster[1].varyings[0][0]+=1.0f;raster[2].varyings[0][1]+=1.0f;
    CHECK(fvm_graphics_program_run_raster(device,raster,7U,&raster_out,NULL,NULL)==FVM_OK &&
        raster_out.output[0]==1 && raster_out.output[1]==1 && raster_out.output[2]==1);
    before=out;
    CHECK(fvm_graphics_texture_bind(device,0,rect)==FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_INVALID_ARGUMENT &&
        !memcmp(&out,&before,sizeof(out)));
    CHECK(fvm_graphics_program_preflight_textures(device,program,NULL,0,&reads,&helpers,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_bind(device,program)==FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==1 && out.output[1]==1 && out.output[2]==0);
    CHECK(fvm_graphics_program_preflight_textures(device,program,NULL,0,&reads,&helpers,NULL)==FVM_OK &&
        reads==1 && helpers==0);
    CHECK(fvm_graphics_program_set_sampler_state(device,0,&state)==FVM_OK);
    CHECK(upload(device,program,&vertex,&fragment)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state(device,0,&actual)==FVM_OK &&
        actual.address_u==FVM_GRAPHICS_TEXTURE_CLAMP && actual.mip==FVM_GRAPHICS_MIP_NONE);
    CHECK(fvm_graphics_program_set_sampler_state(device,0,&state)==FVM_OK);
    CHECK(fvm_graphics_program_upload_options(device,program,vertex.data,vertex.size,wire.data,wire.size,
        FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state(device,0,&actual)==FVM_OK &&
        actual.address_u==FVM_GRAPHICS_TEXTURE_REPEAT && actual.mip==FVM_GRAPHICS_MIP_LINEAR);
    state.mip=(FVM_GraphicsMipFilter)99;
    CHECK(fvm_graphics_program_set_sampler_state(device,0,&state)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_get_sampler_state(device,0,&actual)==FVM_OK &&
        actual.mip==FVM_GRAPHICS_MIP_LINEAR);
    CHECK(fvm_graphics_program_get_sampler_state(device,8,&actual)==FVM_INVALID_ARGUMENT &&
        actual.mip==FVM_GRAPHICS_MIP_LINEAR);
    CHECK(fvm_graphics_device_lose(device)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state(device,0,&actual)==FVM_ERROR &&
        actual.mip==FVM_GRAPHICS_MIP_LINEAR);
    fvm_graphics_device_destroy(device);
    return 1;
}

int main(void)
{
    if(!run()) return 1;
    puts("effective sampler state, ignoresampler and draw preflight PASS");
    return 0;
}
