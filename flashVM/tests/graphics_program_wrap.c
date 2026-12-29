/* Copyright (c) 2026 bhgv
 * EN: FP13 independent-axis AGAL sampling and transactional feature admission.
 * RU: Независимое семплирование осей AGAL FP13 и транзакционный допуск.
 */
#include "graphics_tex_wire_fixture.h"


static int run(void)
{
    const unsigned char quad[]={255,0,0,255,0,255,0,255,0,0,255,255,255,255,0,255};
    const Operand va0={AGAL_ATTRIBUTE,0,IDENTITY},va1={AGAL_ATTRIBUTE,1,IDENTITY};
    const Operand uv={AGAL_VARYING,0,IDENTITY},unused={0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device=NULL;
    FVM_GraphicsHandle program,pot,rect;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs out,before;
    FVM_GraphicsSamplerState sampler;
    Movie vertex,fragment,bad;
    unsigned int faces,wrap;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device)==FVM_OK);
    CHECK(fvm_graphics_program_create(device,&program)==FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,2,1,1,&pot)==FVM_OK);
    CHECK(fvm_graphics_texture_create_rectangle(device,2,2,&rect)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(device,pot,0,0,quad,sizeof(quad))==FVM_OK);
    CHECK(fvm_graphics_texture_bind(device,0,pot)==FVM_OK);
    begin(&vertex,0);
    emit(&vertex,AGAL_MOV,AGAL_OUTPUT,0,15,va0,unused);
    emit(&vertex,AGAL_MOV,AGAL_VARYING,0,15,va1,unused);
    memset(&input,0,sizeof(input));input.struct_size=sizeof(input);
    memset(&out,0,sizeof(out));out.struct_size=sizeof(out);
    input.varyings[0][0]=input.varyings[0][1]=1.25f;
    begin(&fragment,1);
    emit_tex(&fragment,AGAL_OUTPUT,0,15,uv,0,0,0,0,0,0);
    CHECK(upload(device,program,&vertex,&fragment)==FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
        out.output[0]==1.0f && out.output[1]==1.0f && out.output[2]==0.0f);
    for(wrap=2;wrap<=3;++wrap)
    {
        begin(&fragment,1);
        emit_tex(&fragment,AGAL_OUTPUT,0,15,uv,0,0,0,wrap,0,0);
        CHECK(upload(device,program,&vertex,&fragment)==FVM_UNSUPPORTED);
        CHECK(fvm_graphics_program_upload_options(device,program,vertex.data,vertex.size,fragment.data,
            fragment.size,FVM_GRAPHICS_PROGRAM_FP13_WRAP)==FVM_OK);
        CHECK(fvm_graphics_sampler_init(&sampler)==FVM_OK);
        CHECK(fvm_graphics_program_sampler(device,program,0,&faces,&sampler)==FVM_OK && faces==1 &&
            sampler.address_u==(wrap==2?FVM_GRAPHICS_TEXTURE_CLAMP:FVM_GRAPHICS_TEXTURE_REPEAT) &&
            sampler.address_v==(wrap==2?FVM_GRAPHICS_TEXTURE_REPEAT:FVM_GRAPHICS_TEXTURE_CLAMP));
        CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
            out.output[0]==0.0f && out.output[1]==(wrap==2?1.0f:0.0f) &&
            out.output[2]==(wrap==2?0.0f:1.0f) && out.output[3]==1.0f);
        before=out;
        CHECK(fvm_graphics_texture_bind(device,0,rect)==FVM_OK &&
            fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_INVALID_ARGUMENT &&
            !memcmp(&out,&before,sizeof(out)));
        CHECK(fvm_graphics_texture_bind(device,0,pot)==FVM_OK);
        bad=fragment;bad.data[7+16+6]=0x40;
        CHECK(fvm_graphics_program_upload_options(device,program,vertex.data,vertex.size,bad.data,bad.size,
            FVM_GRAPHICS_PROGRAM_FP13_WRAP)==FVM_UNSUPPORTED);
        bad=fragment;bad.data[7+16+5]=0x10;
        CHECK(fvm_graphics_program_upload_options(device,program,vertex.data,vertex.size,bad.data,bad.size,
            FVM_GRAPHICS_PROGRAM_FP13_WRAP)==FVM_UNSUPPORTED);
        bad=fragment;emit_tex(&bad,AGAL_OUTPUT,0,15,uv,0,0,0,5-wrap,0,0);
        CHECK(fvm_graphics_program_upload_options(device,program,vertex.data,vertex.size,bad.data,bad.size,
            FVM_GRAPHICS_PROGRAM_FP13_WRAP)==FVM_UNSUPPORTED);
        CHECK(fvm_graphics_program_upload_options(device,program,vertex.data,vertex.size,fragment.data,
            fragment.size,8U)==FVM_INVALID_ARGUMENT);
        CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&out)==FVM_OK &&
            !memcmp(&out,&before,sizeof(out)));
    }
    fvm_graphics_device_destroy(device);
    return 1;
}


int main(void)
{
    if(!run()) return 1;
    puts("FP13 per-axis AGAL wrap, sampler metadata and failed upload PASS");
    return 0;
}
