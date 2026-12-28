/* Copyright (c) 2026 bhgv
 * EN: Native sparse mip readiness, interpolation, cube coherence and ATF publication.
 * RU: Готовность разреженных mip, интерполяция, согласованность куба и публикация ATF.
 */
#include "graphics_tex_wire_fixture.h"
#include "../src/capi/graphics_streaming.h"
#include "flashvm/graphics_atf.h"
#include "flashvm/graphics_target.h"
#include <math.h>

#define TEST_SIDE 8U /* Largest fixture side / Размер базы. */

static const unsigned char Red[4] = {255,0,0,255}; /* Red / Красный. */
static const unsigned char Green[4] = {0,255,0,255}; /* Green / Зелёный. */
static const unsigned char Blue[4] = {0,0,255,255}; /* Blue / Синий. */


/* EN: Upload a uniform mip using exact queried layout rather than hidden buffers.
 * RU: Загрузить одноцветный уровень по точной разметке без скрытого доступа. */
static int fill(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, const unsigned char color[4])
{
    unsigned char rgba[TEST_SIDE*TEST_SIDE*4U];
    FVM_GraphicsTextureLevel span;
    size_t i;
    span.struct_size = sizeof(span);
    CHECK(fvm_graphics_texture_level(device,texture,face,level,&span) == FVM_OK && span.bytes <= sizeof(rgba));
    for (i = 0; i < span.bytes; i += 4U)
    {
        memcpy(rgba+i,color,4);
    }
    CHECK(fvm_graphics_texture_upload(device,texture,face,level,rgba,span.bytes) == FVM_OK);
    return 1;
}


/* EN: Compare sampled color, with no interpolation error for constant mips.
 * RU: Сверить цвет одноцветного mip без погрешности интерполяции. */
static int equals(const float out[4], const unsigned char color[4])
{
    unsigned int i;
    for (i = 0; i < 4U; ++i)
    {
        if (fabs(out[i] - color[i]/255.0) > 0.000001)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Progressive 2D sampling including unsupported draw before readiness,
 * sparse trilinear interpolation, rollback and old zero-filled path.
 * RU: Прогрессивная 2D-выборка, отказ до готовности, разреженная
 * трилинейная интерполяция, откат и прежний путь обнулённой текстуры. */
static int two_d(FVM_GraphicsDevice *device)
{
    FVM_GraphicsHandle texture, program, ordinary;
    FVM_GraphicsSamplerState sampler;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    Movie vertex, fragment;
    const Operand va = {AGAL_ATTRIBUTE,0,IDENTITY};
    const Operand v = {AGAL_VARYING,0,IDENTITY};
    const Operand unused = {0,0,0};
    float out[4] = {9,9,9,9};
    CHECK(fvm_graphics_texture_create(device,TEST_SIDE,TEST_SIDE,1,0,&texture) == FVM_OK);
    CHECK(fvm_graphics_texture_enable_streaming(device,texture,4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_enable_streaming(device,texture,2) == FVM_OK);
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out) == FVM_INVALID_ARGUMENT && out[0] == 9);
    CHECK(fill(device,texture,0,3,Blue));
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out) == FVM_INVALID_ARGUMENT);

    CHECK(fvm_graphics_program_create(device,&program) == FVM_OK);
    begin(&vertex,0);
    emit(&vertex,AGAL_MOV,AGAL_OUTPUT,0,15,va,unused);
    emit(&vertex,AGAL_MOV,AGAL_VARYING,0,15,va,unused);
    begin(&fragment,1);
    emit_tex(&fragment,AGAL_OUTPUT,0,15,v,0,0,0,0,0,0);
    CHECK(upload(device,program,&vertex,&fragment) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device,0,texture) == FVM_OK);
    memset(&input,0,sizeof(input));
    memset(&output,0,sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    input.varyings[0][0] = 0.5f;
    input.varyings[0][1] = 0.5f;
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_INVALID_ARGUMENT);

    CHECK(fill(device,texture,0,2,Red));
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out) == FVM_OK && equals(out,Red));
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_OK && equals(output.output,Red));
    CHECK(fill(device,texture,0,0,Green));
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out) == FVM_OK && equals(out,Green));
    sampler.mip = FVM_GRAPHICS_MIP_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,1,&sampler,out) == FVM_OK);
    CHECK(out[0] == 0.5f && out[1] == 0.5f && out[2] == 0 && out[3] == 1);
    CHECK(fvm_graphics_texture_upload(device,texture,0,1,Blue,sizeof(Blue)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,1,&sampler,out) == FVM_OK && out[0] == 0.5f && out[1] == 0.5f);
    CHECK(fill(device,texture,0,1,Blue));
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,1,&sampler,out) == FVM_OK && equals(out,Blue));
    CHECK(fvm_graphics_device_configure(device,8,8) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture(device,texture,0,0) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_dispose(device,program) == FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device,texture) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,4,4,1,0,&ordinary) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,ordinary,0,0.5,0.5,0,&sampler,out) == FVM_OK && out[0] == 0 && out[3] == 0);
    CHECK(fvm_graphics_texture_dispose(device,ordinary) == FVM_OK);
    return 1;
}


/* EN: Intersect mip residency across all six faces until a common level exists.
 * RU: Пересечь загруженность mip всех шести граней до общего уровня. */
static int cube(FVM_GraphicsDevice *device)
{
    FVM_GraphicsHandle texture;
    FVM_GraphicsSamplerState sampler;
    unsigned int face;
    float out[4];
    CHECK(fvm_graphics_texture_create(device,4,4,6,0,&texture) == FVM_OK);
    CHECK(fvm_graphics_texture_enable_streaming(device,texture,1) == FVM_OK);
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    for (face = 0; face < 5; ++face)
    {
        CHECK(fill(device,texture,face,1,Red));
    }
    CHECK(fvm_graphics_texture_sample_cube(device,texture,1,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(fill(device,texture,5,1,Red));
    CHECK(fvm_graphics_texture_sample_cube(device,texture,1,0,0,0,&sampler,out) == FVM_OK && equals(out,Red));
    CHECK(fill(device,texture,0,0,Green));
    CHECK(fvm_graphics_texture_sample_cube(device,texture,1,0,0,0,&sampler,out) == FVM_OK && equals(out,Red));
    for (face = 1; face < 6; ++face)
    {
        CHECK(fill(device,texture,face,0,Green));
    }
    CHECK(fvm_graphics_texture_sample_cube(device,texture,1,0,0,0,&sampler,out) == FVM_OK && equals(out,Green));
    CHECK(fvm_graphics_texture_dispose(device,texture) == FVM_OK);
    return 1;
}


/* EN: Publish a decoded 2x2 ATF image into mip1 of a 4x4 compressed texture,
 * then replace its base via ordinary synchronous ATF. No mark on failed copy.
 * RU: Опубликовать ATF 2x2 в mip1 текстуры 4x4; затем заменить базу
 * синхронным ATF. Без отметки при отказе копии. */
static int atf(FVM_GraphicsDevice *device)
{
    unsigned char bytes[] = {'A','T','F',0,0,21,3,1,1,1,0,0,8,0,248,0,0,0,0,0,0,0,0,0,0,0,0};
    FVM_GraphicsAtfImage *image = NULL;
    FVM_GraphicsHandle texture;
    FVM_GraphicsSamplerState sampler;
    float out[4];
    CHECK(fvm_graphics_texture_create_encoded(device,4,4,1,0,FVM_GRAPHICS_TEXTURE_DXT1,&texture) == FVM_OK);
    CHECK(fvm_graphics_texture_enable_streaming(device,texture,1) == FVM_OK);
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    CHECK(fvm_graphics_atf_image_decode(bytes,sizeof(bytes),256,&image) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,image,1) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,image,256) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out) == FVM_OK && equals(out,Red));
    fvm_graphics_atf_image_destroy(image);
    bytes[7] = 2;
    bytes[8] = 2;
    bytes[13] = 224;
    bytes[14] = 7; /* BC1 green RGB565 / Зелёный RGB565. */
    CHECK(fvm_graphics_texture_upload_atf(device,texture,bytes,sizeof(bytes),256) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,texture,0,0.5,0.5,0,&sampler,out) == FVM_OK && equals(out,Green));
    CHECK(fvm_graphics_texture_dispose(device,texture) == FVM_OK);
    return 1;
}


/* EN: Exercise real CPU provider and common native shader sampler.
 * RU: Проверить настоящий CPU-провайдер и общий шейдерный сэмплер. */
int main(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    int ok;
    if (fvm_graphics_device_config_init(&config) != FVM_OK ||
        fvm_graphics_device_create_cpu(&config,&device) != FVM_OK)
    {
        return 1;
    }
    ok = two_d(device) && cube(device) && atf(device);
    fvm_graphics_device_destroy(device);
    printf("Texture streaming: sparse sampling, cube and ATF publication %s\n",ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
