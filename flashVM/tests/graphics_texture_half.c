/* Copyright (c) 2026 bhgv
 * EN: Packed finite RGBA16F storage, exact sampling and AGAL2 integration.
 * RU: Плотное конечное RGBA16F, точная выборка и интеграция AGAL2.
 */
#include "flashvm/graphics_texture_half.h"
#include "../src/capi/graphics_half_private.h"
#include "flashvm/graphics_atf.h"
#include "flashvm/graphics_target.h"
#include "graphics_tex_wire_fixture.h"
#include <stdlib.h>
#include <math.h>

static const unsigned int base_words[]={0x4000,0xbc00,0x0001,0x3c00,
    0x4400,0xc200,0x8001,0x3800,0x4600,0x3c00,0x0400,0,
    0x4800,0x4200,0x8400,0x4000}; /* Four distinct binary16 texels / Четыре текселя. */
static const unsigned int mip_words[]={0x7bff,0xfbff,0x0001,0x8000}; /* Max finite and signed zero / Граница и -0. */
static const Operand zero={0,0,0}; /* Unused operand / Пустой операнд. */
static const Operand va0={0,0,228}; /* Position / Позиция. */
static const Operand fc0={1,0,228}; /* Coordinates / Координаты. */
static const Operand fc1={1,1,228}; /* Color scale / Масштаб цвета. */
static const Operand ft0={2,0,228}; /* Sample / Выборка. */


/* EN: Write independent expected little-endian words, not VM conversion.
 * RU: Записать независимые эталонные little-endian слова, не конвертер VM. */
static void words(unsigned char *bytes,const unsigned int *value,unsigned int count)
{
    unsigned int i;
    for (i=0;i<count;++i)
    {
        bytes[2*i]=(unsigned char)value[i];
        bytes[2*i+1]=(unsigned char)(value[i]>>8);
    }
}


/* EN: Expand every finite half by integer field manipulation and ask the
 * guest converter to recover the original words. Check adjacent midpoints,
 * signed underflow and late malformed lanes independently of the VM decoder.
 * RU: Развернуть каждый конечный half через целые поля и проверить обратное
 * преобразование гостя. Отдельно проверить середины интервалов, знак
 * малых чисел и отказ на последней компоненте без декодера VM. */
static int guest_words(void)
{
    unsigned char scratch[16];
    unsigned int lane,byte;
    unsigned long sign,word;
    const unsigned long edge[]={0x3f801000UL,0x3f803000UL,0x33000000UL,0x80000001UL};
    const unsigned long bad[]={0x477fe001UL,0xc77fe001UL,0x7f800000UL,0xff800000UL,0x7fc00000UL};
    const unsigned char expected[]={0,60,2,60,0,0,0,128};
    CHECK(fvm_graphics_half_pack_floats(NULL,16)==FVM_INVALID_ARGUMENT &&
        fvm_graphics_half_pack_floats(scratch,0)==FVM_INVALID_ARGUMENT &&
        fvm_graphics_half_pack_floats(scratch,15)==FVM_INVALID_ARGUMENT);
    for (sign=0;sign<=1;++sign)
    {
        for (word=0;word<0x7c00UL;word+=4)
        {
            for (lane=0;lane<4;++lane)
            {
                unsigned long magnitude=word+lane;
                unsigned long exponent=magnitude>>10;
                unsigned long mantissa=magnitude&1023UL;
                unsigned long expanded=sign<<31;
                if (magnitude)
                {
                    if (!exponent)
                    {
                        exponent=113;
                        while (mantissa<1024UL)
                        {
                            mantissa<<=1;
                            --exponent;
                        }
                        mantissa-=1024UL;
                    }
                    else
                    {
                        exponent+=112;
                    }
                    expanded|=(exponent<<23)|(mantissa<<13);
                }
                for (byte=0;byte<4;++byte)
                {
                    scratch[4*lane+byte]=(unsigned char)(expanded>>(8*byte));
                }
            }
            CHECK(fvm_graphics_half_pack_floats(scratch,16)==FVM_OK);
            for (lane=0;lane<4;++lane)
            {
                CHECK(scratch[2*lane]==(unsigned char)(word+lane) &&
                    scratch[2*lane+1]==(unsigned char)((word>>8)|(sign<<7)));
            }
        }
    }
    for (lane=0;lane<4;++lane)
    {
        for (byte=0;byte<4;++byte)
        {
            scratch[4*lane+byte]=(unsigned char)(edge[lane]>>(8*byte));
        }
    }
    CHECK(fvm_graphics_half_pack_floats(scratch,16)==FVM_OK && !memcmp(scratch,expected,8));
    for (lane=0;lane<sizeof(bad)/sizeof(*bad);++lane)
    {
        memset(scratch,0,12);
        for (byte=0;byte<4;++byte)
        {
            scratch[12+byte]=(unsigned char)(bad[lane]>>(8*byte));
        }
        CHECK(fvm_graphics_half_pack_floats(scratch,16)==FVM_INVALID_ARGUMENT);
    }
    return 1;
}


/* EN: Layout, budget, token and profile restrictions on exact half storage.
 * RU: Разметка, бюджет, токены и ограничения профиля half-хранилища. */
static int layout_tests(void)
{
    FVM_GraphicsTextureInfo info,saved;
    FVM_GraphicsTextureLevel span;
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDeviceInfo usage;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle t,old={NULL,123};
    info.struct_size=sizeof(info);
    CHECK(fvm_graphics_texture_layout_half(2,2,6,0,&info)==FVM_OK);
    CHECK(info.levels==2 && info.face_bytes==40 && info.bytes==240);
    saved=info;
    CHECK(fvm_graphics_texture_layout_half(2,4,6,0,&info)==FVM_INVALID_ARGUMENT && !memcmp(&saved,&info,sizeof(info)));
    CHECK(fvm_graphics_texture_layout_half(2048,2048,6,0,&info)==FVM_OK && info.bytes==268435440UL);
    CHECK(fvm_graphics_texture_layout_half(4096,4096,1,1,&info)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    config.byte_limit=240;
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(d,2,2,6,0,FVM_GRAPHICS_TEXTURE_RGBA16F,&t)==FVM_OK);
    usage.struct_size=sizeof(usage);
    CHECK(fvm_graphics_device_info(d,&usage)==FVM_OK && usage.used_bytes==240);
    span.struct_size=sizeof(span);
    CHECK(fvm_graphics_texture_level(d,t,5,1,&span)==FVM_OK && span.offset==232 && span.bytes==8);
    CHECK(fvm_graphics_texture_create_encoded(d,1,1,1,1,FVM_GRAPHICS_TEXTURE_RGBA16F,&old)==FVM_OUT_OF_MEMORY &&
        old.owner==NULL && old.token==123);
    CHECK(fvm_graphics_texture_dispose(d,t)==FVM_OK);
    CHECK(fvm_graphics_device_info(d,&usage)==FVM_OK && usage.used_bytes==0);
    d->constrained_profile=1;
    CHECK(fvm_graphics_texture_create_encoded(d,1,1,1,1,FVM_GRAPHICS_TEXTURE_RGBA16F,&old)==FVM_UNSUPPORTED &&
        old.owner==NULL && old.token==123);
    fvm_graphics_device_destroy(d);
    return 1;
}


/* EN: Check transfers and every finite range, filter and mip selection.
 * RU: Проверить передачи, конечные диапазоны, фильтр и mip-выборку. */
static int sample_tests(FVM_GraphicsDevice *d,FVM_GraphicsHandle *t)
{
    unsigned char base[32],mip[8],after[32],bad[32];
    FVM_GraphicsTextureEncoding encoding;
    FVM_GraphicsSamplerState sample;
    FVM_GraphicsHandle cube,rgba;
    float out[4],saved[4];
    unsigned int i;
    const unsigned int invalid[]={0x7c00,0xfc00,0x7c01,0xfe00};
    const double sub=ldexp(1.0,-24);
    words(base,base_words,16);
    words(mip,mip_words,4);
    CHECK(fvm_graphics_texture_create_encoded(d,2,2,1,0,FVM_GRAPHICS_TEXTURE_RGBA16F,t)==FVM_OK);
    CHECK(fvm_graphics_texture_encoding(d,*t,&encoding)==FVM_OK && encoding==FVM_GRAPHICS_TEXTURE_RGBA16F);
    CHECK(fvm_graphics_texture_upload_half(d,*t,0,0,base,32)==FVM_OK);
    CHECK(fvm_graphics_texture_upload_half(d,*t,0,1,mip,8)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,*t,0,0,base,32)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_read(d,*t,0,0,after,32)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_read_half(d,*t,0,1,after,8)==FVM_OK && !memcmp(after,mip,8));
    CHECK(fvm_graphics_texture_upload_atf(d,*t,base,32,1000)==FVM_INVALID_ARGUMENT);
    for (i=0;i<4;++i)
    {
        memcpy(bad,base,32);
        words(bad+30,invalid+i,1);
        CHECK(fvm_graphics_texture_upload_half(d,*t,0,0,bad,32)==FVM_INVALID_ARGUMENT);
        CHECK(fvm_graphics_texture_read_half(d,*t,0,0,after,32)==FVM_OK && !memcmp(base,after,32));
    }
    memset(after,0xa5,sizeof(after));
    CHECK(fvm_graphics_texture_read_half(d,*t,0,0,after,31)==FVM_INVALID_ARGUMENT && after[0]==0xa5);
    CHECK(fvm_graphics_texture_create(d,2,2,1,1,&rgba)==FVM_OK);
    CHECK(fvm_graphics_texture_upload_half(d,rgba,0,0,base,32)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_sampler_init(&sample)==FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(d,*t,0,.25,.25,0,&sample,out)==FVM_OK);
    CHECK(out[0]==2 && out[1]==-1 && out[2]==sub && out[3]==1);
    CHECK(fvm_graphics_texture_sample_face(d,*t,0,.75,.75,0,&sample,out)==FVM_OK);
    CHECK(out[0]==8 && out[1]==3 && out[2]==-ldexp(1.0,-14) && out[3]==2);
    sample.filter=FVM_GRAPHICS_TEXTURE_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(d,*t,0,.5,.5,0,&sample,out)==FVM_OK);
    CHECK(out[0]==5 && out[1]==0 && out[2]==0 && out[3]==.875f);
    sample.mip=FVM_GRAPHICS_MIP_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(d,*t,0,.5,.5,.5,&sample,out)==FVM_OK);
    CHECK(out[0]==32754.5f && out[1]==-32752.0f && out[2]==sub*.5 && out[3]==.4375f);
    sample.mip=FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_texture_sample_face(d,*t,0,0,0,1,&sample,out)==FVM_OK);
    CHECK(out[0]==65504 && out[1]==-65504 && out[2]==sub && out[3]==0);
    memcpy(saved,out,sizeof(saved));
    CHECK(fvm_graphics_texture_sample_face(d,*t,1,0,0,1,&sample,out)==FVM_INVALID_ARGUMENT && !memcmp(out,saved,sizeof(out)));
    CHECK(fvm_graphics_texture_create_encoded(d,1,1,6,1,FVM_GRAPHICS_TEXTURE_RGBA16F,&cube)==FVM_OK);
    CHECK(fvm_graphics_texture_upload_half(d,cube,5,0,mip,8)==FVM_OK);
    CHECK(fvm_graphics_texture_sample_cube(d,cube,0,0,-1,0,&sample,out)==FVM_OK);
    CHECK(out[0]==65504 && out[1]==-65504);
    CHECK(fvm_graphics_texture_sample_cube(d,cube,0,0,1,0,&sample,out)==FVM_OK && out[0]==0);
    return 1;
}


/* EN: Same rgba sampler wire code, only native AGAL2 can sample RGBA16F.
 * RU: Тот же код rgba, только нативный AGAL2 читает RGBA16F. */
static int shaders(FVM_GraphicsDevice *d,FVM_GraphicsHandle t,int argc,char **argv)
{
    const unsigned long pos[]={0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char idx[]={0,0,1,0,2,0};
    const float constants[]={.25f,.25f,0,0,.25f,-.5f,0,1};
    unsigned char wire[48],pixels[64];
    FVM_GraphicsHandle h,vb,ib;
    FVM_GraphicsShaderInputs2 inputs;
    FVM_GraphicsShaderOutputs2 out,saved;
    Movie v,f,bad;
    unsigned int i,j;
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,0,t)==FVM_OK);
    begin(&v,0);
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit(&v,0,3,0,15,va0,zero);
    emit_tex(&f,3,0,15,fc0,0,0,0,0,0,0);
    CHECK(fvm_graphics_program_upload_options(d,h,v.data,v.size,f.data,f.size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)==FVM_OK);
    memset(&inputs,0,sizeof(inputs));
    inputs.struct_size=sizeof(inputs);
    out.struct_size=sizeof(out);
    memcpy(inputs.constants,constants,sizeof(constants));
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&inputs,&out)==FVM_OK);
    CHECK(out.output[0]==2 && out.output[1]==-1 && out.output[2]==ldexp(1.0,-24) && out.output[3]==1);
    saved=out;
    bad=f;
    bad.data[AGAL_HEADER_BYTES+21]=3;
    CHECK(fvm_graphics_program_upload_options(d,h,v.data,v.size,bad.data,bad.size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)==FVM_UNSUPPORTED);
    v.data[1]=1;
    f.data[1]=1;
    CHECK(fvm_graphics_program_upload(d,h,v.data,v.size,f.data,f.size)==FVM_OK);
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&inputs,&out)==FVM_INVALID_ARGUMENT &&
        !memcmp(&out,&saved,sizeof(out)));
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit_tex(&f,2,0,15,fc0,0,0,0,0,0,0);
    emit(&f,3,3,0,15,ft0,fc1);
    CHECK(fvm_graphics_program_upload_options(d,h,v.data,v.size,f.data,f.size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,2,constants,8)==FVM_OK);
    for (i=0;i<12;++i)
    {
        for (j=0;j<4;++j)
        {
            wire[i*4+j]=(unsigned char)(pos[i]>>(8*j));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,&ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,48)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,ib,0,3,idx,6)==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    CHECK(fvm_graphics_device_configure(d,4,4)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
    CHECK(fvm_graphics_device_copy_render_target(d,pixels,4,4,16,64,0)==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(pixels[i*4]==128 && pixels[i*4+1]==128 && !pixels[i*4+2] && pixels[i*4+3]==255);
    }
    for (i=0;argc==5 && i<4;++i)
    {
        char source[8192];
        size_t length;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i%2)?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            i>=2?FVM_GRAPHICS_ESSL_100:FVM_GRAPHICS_GLSL_120,source,sizeof(source),&length)==FVM_OK);
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,length-1,file)==length-1);
        CHECK(fclose(file)==0);
    }
    /* EN: Feedback must fail in a half scope. Then render into a different
     * half texture, reading back both exact words and normalized bytes.
     * RU: Запретить обратную связь. Отрисовать в другую half-текстуру,
     * сверить слова и нормированные байты. */
    CHECK(fvm_graphics_device_set_render_texture(d,t,0,0)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_INVALID_ARGUMENT);
    {
        FVM_GraphicsHandle dst;
        unsigned char raw[128],depth[64];
        const float scale[]={1,1,1,.5f};
        CHECK(fvm_graphics_texture_create_encoded(d,4,4,1,0,FVM_GRAPHICS_TEXTURE_RGBA16F,&dst)==FVM_OK);
        CHECK(fvm_graphics_device_set_render_texture(d,dst,0,1)==FVM_OK);
        CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,1,1,scale,4)==FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
        CHECK(fvm_graphics_device_read_reference_depth(d,depth,sizeof(depth))==FVM_OK);
        CHECK(fvm_graphics_texture_read_half(d,dst,0,0,raw,128)==FVM_OK);
        CHECK(fvm_graphics_device_copy_render_target(d,pixels,4,4,16,64,1)==FVM_OK);
        for (i=0;i<16;++i)
        {
            CHECK(raw[i*8]==0 && raw[i*8+1]==0x40 && raw[i*8+3]==0xbc && raw[i*8+4]==1 &&
                raw[i*8+7]==0x38);
            CHECK(pixels[i*4]==255 && !pixels[i*4+1] && !pixels[i*4+2] && pixels[i*4+3]==255);
        }
        CHECK(fvm_graphics_device_set_render_back(d)==FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles_to_texture(d,dst,0,1,ib,0,1,NULL,NULL,NULL)==FVM_OK);
        CHECK(fvm_graphics_texture_read_half(d,dst,0,1,raw,32)==FVM_OK && raw[1]==0x40 && raw[3]==0xbc);
        CHECK(fvm_graphics_texture_dispose(d,dst)==FVM_OK);
    }
    return 1;
}


/* EN: Native-only storage, direct and raster checks. RU: Нативное хранилище, вызов и растр. */
static int test(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle t;
    CHECK(guest_words() && layout_tests());
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(sample_tests(d,&t) && shaders(d,t,argc,argv));
    fvm_graphics_device_destroy(d);
    puts("PASS RGBA16F layout, exact finite words, budget/ATF guards, nearest/bilinear/trilinear/cube, AGAL2 unclamped sampling");
    return 1;
}


/* EN/RU: Test entry / Вход теста. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5) && test(argc,argv)?EXIT_SUCCESS:EXIT_FAILURE;
}
