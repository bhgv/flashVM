/* Copyright (c) 2026 bhgv
 * EN: Independent CPU tex oracles, wire validation, shader metadata and slots.
 * RU: Независимые эталоны tex CPU, проверка байтов, метаданных и слотов.
 */
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_atf.h"


/* EN: Compare each sampled byte to its normalized output, independently.
 * RU: Сравнить каждый байт выборки с нормированным выходом. */
static int rgba_equals(const FVM_GraphicsShaderOutputs *out, const unsigned char *rgba)
{
    unsigned int lane;
    for (lane = 0; lane < 4U; ++lane)
    {
        if (fabs(out->output[lane] - rgba[lane] / 255.0) > 0.000001)
        {
            return 0;
        }
    }
    return !out->discarded;
}


/* EN: Generate valid pairs and verify two-dimensional and cube sampling,
 * bias, read mask, texture lifecycle, failed upload and source lowering.
 * RU: Проверить двумерную и кубическую выборку, bias, маску чтения,
 * жизненный цикл текстуры, отказ загрузки и понижение в GLSL. */
static int textures(void)
{
    const unsigned char quad[] = {255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,0,255};
    const unsigned char mip[] = {32,64,96,255};
    const unsigned char cube_pixel[] = {7,21,49,255};
    const unsigned char yellow[] = {255,255,0,255};
    const Operand v0xy = {AGAL_VARYING, 0, IDENTITY};
    const Operand ft0 = {AGAL_TEMP, 0, IDENTITY};
    const FVM_GraphicsHandle null_handle = {NULL, 0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle tex, cube, foreign, program, bound;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs out, before;
    FVM_GraphicsSamplerState sampler;
    Movie vertex, fragment, bad;
    unsigned int faces, b;
    char glsl[4096];
    size_t bytes;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, 1, 0, &tex) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 1, 1, 6, 1, &cube) == FVM_OK);
    CHECK(fvm_graphics_texture_create(other, 1, 1, 1, 1, &foreign) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, tex, 0, 0, quad, sizeof(quad)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, tex, 0, 1, mip, sizeof(mip)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, cube, 5, 0, cube_pixel, sizeof(cube_pixel)) == FVM_OK);
    CHECK(fvm_graphics_program_create(device, &program) == FVM_OK);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 15, VA0, UNUSED);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, 3, VA0, UNUSED);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, v0xy, 7, 0, 0, 0, 0, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    inputs_init(&input, &out);
    input.varyings[0][0] = 0.75f;
    input.varyings[0][1] = 0.75f;
    input.varyings[0][2] = (float)HUGE_VAL; /* 2D only reads xy / Только xy. */
    input.varyings[0][3] = (float)HUGE_VAL;
    before = out;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_NOT_FOUND);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    CHECK(fvm_graphics_texture_bind(device, 7, cube) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_INVALID_ARGUMENT);
    CHECK(memcmp(&out, &before, sizeof(out)) == 0);
    CHECK(fvm_graphics_texture_bind(device, 7, tex) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 7, foreign) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_bind(device, 8, tex) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_bind(device, 7, program) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_get_bound(device, 7, &bound) == FVM_OK && bound.token == tex.token);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_OK && rgba_equals(&out, yellow));
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    CHECK(fvm_graphics_program_sampler(device, program, 7, &faces, &sampler) == FVM_OK && faces == 1 &&
        sampler.filter == FVM_GRAPHICS_TEXTURE_NEAREST && sampler.mip == FVM_GRAPHICS_MIP_NONE);
    CHECK(fvm_graphics_program_sampler(device, program, 0, &faces, &sampler) == FVM_NOT_FOUND && faces == 1);
    /* Independent invalid sampler fields must preserve the admitted pair. */
    for (b = 0; b < 7; ++b)
    {
        static const unsigned char pos[] = {0,1,3,4,5,6,7};
        static const unsigned char val[] = {8,1,1,4,0x20,0x01,0x30};
        bad = fragment;
        bad.data[7U + 16U + pos[b]] = val[b];
        CHECK(upload(device, program, &vertex, &bad) != FVM_OK);
        CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_OK &&
            rgba_equals(&out, yellow));
    }
    /* Reject same-slot state conflict; allow differing LOD bias. */
    bad = fragment;
    emit_tex(&bad, AGAL_OUTPUT, 0, 15, v0xy, 7, 0, 0, 1, 0, 0);
    CHECK(upload(device, program, &vertex, &bad) == FVM_UNSUPPORTED);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_TEMP, 0, 15, v0xy, 7, -8, 0, 1, 1, 0);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, v0xy, 7, 8, 0, 1, 1, 0);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_OK && rgba_equals(&out, mip));
    CHECK(fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_FRAGMENT,
        FVM_GRAPHICS_ESSL_100, glsl, sizeof(glsl), &bytes) == FVM_OK);
    CHECK(strstr(glsl, "uniform sampler2D fvm_fs7;") && strstr(glsl, "texture2D(fvm_fs7, (fvm_v0.xyzw).xy, (-8.0 / 8.0))"));
    CHECK(strstr(glsl, "(8.0 / 8.0)") && bytes == strlen(glsl) + 1U);
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_TEMP, 0, 15, v0xy, 7, 4, 0, 0, 2, 1);
    emit(&fragment, AGAL_MOV, AGAL_OUTPUT, 0, 15, ft0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    input.varyings[0][0] = 0.5f;
    input.varyings[0][1] = 0.5f;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_OK);
    CHECK(fabs(out.output[0] - (127.5 + 32.0) / 510.0) < .000001);
    CHECK(fabs(out.output[1] - (127.5 + 64.0) / 510.0) < .000001);
    CHECK(fabs(out.output[2] - (63.75 + 96.0) / 510.0) < .000001 && out.output[3] == 1);
    /* Cube requires z; a vertex producing only xy cannot link. */
    begin(&fragment, 1);
    emit_tex(&fragment, AGAL_OUTPUT, 0, 15, v0xy, 7, 0, 1, 0, 0, 1);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_INVALID_ARGUMENT);
    begin(&vertex, 0);
    emit(&vertex, AGAL_MOV, AGAL_OUTPUT, 0, 15, VA0, UNUSED);
    emit(&vertex, AGAL_MOV, AGAL_VARYING, 0, 7, VA0, UNUSED);
    CHECK(upload(device, program, &vertex, &fragment) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 7, cube) == FVM_OK);
    input.varyings[0][0] = 0;
    input.varyings[0][1] = 0;
    input.varyings[0][2] = -1;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_OK && rgba_equals(&out, cube_pixel));
    CHECK(fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, FVM_GRAPHICS_GLSL_120, glsl, sizeof(glsl), &bytes) == FVM_OK);
    CHECK(strstr(glsl, "uniform samplerCube fvm_fs7;") && strstr(glsl, "textureCube(fvm_fs7, (fvm_v0.xyzw).xyz)"));
    before = out;
    input.varyings[0][2] = 0;
    CHECK(fvm_graphics_program_run(device, program, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &out) == FVM_INVALID_ARGUMENT &&
        !memcmp(&before, &out, sizeof(out)));
    CHECK(fvm_graphics_texture_bind(device, 0, cube) == FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device, cube) == FVM_OK);
    CHECK(fvm_graphics_texture_get_bound(device, 0, &bound) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_get_bound(device, 7, &bound) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_bind(device, 7, tex) == FVM_OK);
    CHECK(fvm_graphics_texture_bind(device, 7, null_handle) == FVM_OK);
    CHECK(fvm_graphics_texture_get_bound(device, 7, &bound) == FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_bind(device, 7, tex) == FVM_OK);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_texture_get_bound(device, 7, &bound) == FVM_ERROR);
    CHECK(fvm_graphics_device_restore(device) == FVM_OK);
    CHECK(fvm_graphics_texture_get_bound(device, 7, &bound) == FVM_NOT_FOUND);
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    puts("GraphicsProgram AGAL1 tex, sampler validation, mip bias, cube, GLSL and slot lifetime: PASS");
    return 1;
}


/* EN: Distinct logical compression tags, native ATF import and matching AGAL
 * sampler semantics. Exact decoded alpha, mismatches and invalid metadata.
 * RU: Различные логические теги, нативный ATF и семантика совпадения AGAL.
 * Точная декодированная альфа, несовпадения и неверные метаданные. */
static int compressed_textures(void)
{
    static const unsigned char rgb_atf[] = {
        'A','T','F',0,0,21,3,0,0,1, 0,0,8, 0,0xf8,0,0,0,0,0,0, 0,0,0,0,0,0
    };
    static const unsigned char rgba_atf[] = {
        'A','T','F',0,0,29,5,0,0,1, 0,0,16, 64,0,0,0,0,0,0,0,
        0xe0,0x07,0,0,0,0,0,0, 0,0,0,0,0,0
    };
    static const unsigned char dual_atf[] = {
        'A','T','F',0,0,29,5,0,0,1, 0,0,0, 0,0,0, 0,0,16,
        0,0xff,0,0,0,0,0,0, 0x44,0x88,0xff,0,0,0,0,0
    };
    static const unsigned char pvrtc_atf[] = {
        'A','T','F',0,0,45,5,0,0,1, 0,0,0, 0,0,32,
        0,0,0,0,0xba,0x3f,0x35,0x7a, 0,0,0,0,0xba,0x3f,0x35,0x7a,
        0,0,0,0,0xba,0x3f,0x35,0x7a, 0,0,0,0,0xba,0x3f,0x35,0x7a,
        0,0,0
    };
    static const unsigned char etc2_atf[] = {
        'A','T','F',0,0,0,255,3,0,0,0,36,5,0,0,1,
        0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,16,
        137,0,0,0,0,0,0,0, 255,0,0,0,0,0,0,0
    };
    static const unsigned char etc2_red[] = {255,2,2,137};
    static const unsigned char pv_color[] = {255,189,181,102};
    static const unsigned char red[] = {255,0,0,255};
    static const unsigned char green[] = {0,255,0,64};
    static const unsigned char dual_green[] = {2,255,2,70};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle dxt1, dxt5, plain, program;
    FVM_GraphicsTextureEncoding encoding = FVM_GRAPHICS_TEXTURE_RGBA;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output, before;
    Movie vertex, fragment, bad;
    char glsl[2048];
    size_t bytes;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,1,1,1,1,FVM_GRAPHICS_TEXTURE_DXT1,&dxt1) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,1,1,1,1,FVM_GRAPHICS_TEXTURE_DXT5,&dxt5) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,1,1,1,1,&plain) == FVM_OK);
    CHECK(fvm_graphics_texture_encoding(device,dxt1,&encoding) == FVM_OK && encoding == FVM_GRAPHICS_TEXTURE_DXT1);
    CHECK(fvm_graphics_texture_upload_atf(device,dxt1,rgb_atf,sizeof(rgb_atf),4) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,dxt5,rgba_atf,sizeof(rgba_atf),4) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,dxt1,rgba_atf,sizeof(rgba_atf),4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload(device,dxt1,0,0,green,4) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_upload_atf(device,plain,rgb_atf,sizeof(rgb_atf),4) == FVM_OK);
    CHECK(fvm_graphics_program_create(device,&program) == FVM_OK);
    begin(&vertex,0);
    emit(&vertex,AGAL_MOV,AGAL_OUTPUT,0,15,VA0,UNUSED);
    emit(&vertex,AGAL_MOV,AGAL_VARYING,0,3,VA0,UNUSED);
    begin(&fragment,1);
    emit_tex(&fragment,AGAL_OUTPUT,0,15,V0,0,0,0,0,0,0);
    fragment.data[7U+16U+5U] = 1U;
    CHECK(upload(device,program,&vertex,&fragment) == FVM_OK);
    CHECK(fvm_graphics_program_sampler_encoding(device,program,0,&encoding) == FVM_OK &&
        encoding == FVM_GRAPHICS_TEXTURE_DXT1);
    CHECK(fvm_graphics_program_sampler_encoding(device,program,1,&encoding) == FVM_NOT_FOUND &&
        encoding == FVM_GRAPHICS_TEXTURE_DXT1);
    CHECK(fvm_graphics_texture_bind(device,0,dxt1) == FVM_OK);
    inputs_init(&input,&output);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_OK &&
        rgba_equals(&output,red));
    before = output;
    CHECK(fvm_graphics_texture_bind(device,0,plain) == FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_INVALID_ARGUMENT &&
        !memcmp(&before,&output,sizeof(output)));
    CHECK(fvm_graphics_texture_bind(device,0,dxt5) == FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_INVALID_ARGUMENT);
    bad = fragment;
    bad.data[7U+16U+5U] = 3U;
    CHECK(upload(device,program,&vertex,&bad) == FVM_UNSUPPORTED);
    bad = fragment;
    emit_tex(&bad,AGAL_OUTPUT,0,15,V0,0,0,0,0,0,0);
    CHECK(upload(device,program,&vertex,&bad) == FVM_UNSUPPORTED);
    fragment.data[7U+16U+5U] = 2U;
    CHECK(upload(device,program,&vertex,&fragment) == FVM_OK);
    CHECK(fvm_graphics_program_sampler_encoding(device,program,0,&encoding) == FVM_OK &&
        encoding == FVM_GRAPHICS_TEXTURE_DXT5);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_OK &&
        rgba_equals(&output,green));
    /* EN: Same DXT5 logical sampler and token, independent ETC1 red alpha.
     * RU: Тот же DXT5-сэмплер и токен, независимая красная альфа ETC1. */
    CHECK(fvm_graphics_texture_upload_atf(device,dxt5,dual_atf,sizeof(dual_atf),4) == FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_OK &&
        rgba_equals(&output,dual_green));
    CHECK(fvm_graphics_texture_upload_atf(device,plain,dual_atf,sizeof(dual_atf),4) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,dxt5,pvrtc_atf,sizeof(pvrtc_atf),4) == FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_OK &&
        rgba_equals(&output,pv_color));
    CHECK(fvm_graphics_texture_upload_atf(device,dxt1,etc2_atf,sizeof(etc2_atf),4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf(device,dxt5,etc2_atf,sizeof(etc2_atf),4) == FVM_OK);
    CHECK(fvm_graphics_program_run(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_OK &&
        rgba_equals(&output,etc2_red));
    CHECK(fvm_graphics_program_glsl(device,program,FVM_GRAPHICS_SHADER_FRAGMENT,FVM_GRAPHICS_GLSL_120,
        glsl,sizeof(glsl),&bytes) == FVM_OK && strstr(glsl,"texture2D(fvm_fs0"));
    fvm_graphics_device_destroy(device);
    puts("GraphicsProgram AGAL1 DXT1/5 matching logical textures, ATF alpha and rollback: PASS");
    return 1;
}
