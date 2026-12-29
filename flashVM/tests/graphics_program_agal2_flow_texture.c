/* Copyright (c) 2026 bhgv
 * EN: Divergent non-mip AGAL2 sampling and effective-state rejection.
 * RU: Расходящаяся выборка AGAL2 без mip и отказ эффективного состояния.
 */
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_target.h"
#include <stdlib.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va={0,0,228}; /* Clip position / Clip-позиция. */
static const Operand uv={4,8,228}; /* Coordinates / Координаты. */
static const Operand x={4,8,0}; /* Divergent condition / Условие. */
static const Operand c={1,0,0}; /* Threshold / Порог. */
static const Operand t={2,0,228}; /* Sample result / Результат. */


/* EN: Construct a conditional writing the same temp on both paths.
 * Each branch reads a distinct high slot; optional ignored state on fs15.
 * RU: Собрать условие, пишущее один temp по обоим путям.
 * Ветви используют разные высокие слоты; опциональный ignore для fs15. */
static void pair(Movie *v,Movie *f,int ignore,unsigned int mip)
{
    size_t state_byte;
    begin(v,0);
    begin(f,1);
    v->data[1]=2;
    f->data[1]=2;
    emit(v,0,3,0,15,va,zero);
    emit(v,0,4,8,15,va,zero);
    emit(f,31,0,0,0,x,c);
    emit_tex(f,2,0,15,uv,8,0,0,0,0,0);
    emit(f,32,0,0,0,zero,zero);
    state_byte=f->size+16+6;
    emit_tex(f,2,0,15,uv,15,0,0,0,mip,0);
    if (ignore)
    {
        f->data[state_byte]|=4;
    }
    emit(f,33,0,0,0,zero,zero);
    emit(f,0,3,0,15,t,zero);
}


/* EN: Native-only version and ignoresampler opt-in.
 * RU: Только нативный допуск версии и ignoresampler. */
static FVM_Result admit(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,const Movie *v,const Movie *f)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,
        FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET|FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE);
}


/* EN: Test selected branch, static preflight of both slots, bound/unbound
 * effective state and transactional rejects for runtime or wire mip.
 * RU: Проверить ветвь, статические проверки обоих слотов, эффективное
 * состояние привязанной/непривязанной программы и отказы mip. */
static int direct(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,FVM_GraphicsHandle red,FVM_GraphicsHandle green)
{
    Movie v,f,bad;
    FVM_GraphicsShaderInputs2 in;
    FVM_GraphicsShaderOutputs2 out,saved;
    FVM_GraphicsSamplerState state;
    FVM_GraphicsHandle empty={NULL,0};
    unsigned int reads,helpers;
    memset(&in,0,sizeof(in));
    memset(&out,0,sizeof(out));
    in.struct_size=sizeof(in);
    out.struct_size=sizeof(out);
    CHECK(fvm_graphics_texture_bind2(d,8,red)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,15,green)==FVM_OK);
    pair(&v,&f,0,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    in.varyings[8][0]=-0.5f;
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
    CHECK(out.output[0]==1 && out.output[1]==0);
    in.varyings[8][0]=0.5f;
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
    CHECK(out.output[0]==0 && out.output[1]==1);
    saved=out;
    bad=f;
    bad.data[7+24+6]=7; /* Missing then-arm alpha / Нет alpha в then. */
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    pair(&v,&bad,0,1);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    pair(&v,&bad,1,1);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
    CHECK(!memcmp(&saved,&out,sizeof(out)));
    CHECK(fvm_graphics_texture_bind2(d,8,empty)==FVM_OK);
    /* EN: Even the untaken branch needs a valid resource binding.
     * RU: Даже невыбранной ветви нужна допустимая привязка. */
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_NOT_FOUND);
    CHECK(!memcmp(&saved,&out,sizeof(out)));
    CHECK(fvm_graphics_texture_bind2(d,8,red)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK && reads==2 && !helpers);
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    state.mip=FVM_GRAPHICS_MIP_LINEAR;
    CHECK(fvm_graphics_program_set_sampler_state2(d,8,&state)==FVM_OK);
    CHECK(fvm_graphics_program_run_bound2(d,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_UNSUPPORTED);
    CHECK(!memcmp(&saved,&out,sizeof(out)));
    reads=99;helpers=99;
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_UNSUPPORTED && reads==99 && helpers==99);
    CHECK(fvm_graphics_program_bind(d,empty)==FVM_OK);
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
    CHECK(!memcmp(&saved,&out,sizeof(out)));
    /* Ignored sampler reads mutable bank even when the program is unbound.
     * Ignore-слот читает изменяемый банк и у непривязанной программы. */
    pair(&v,&f,1,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_UNSUPPORTED);
    CHECK(!memcmp(&saved,&out,sizeof(out)));
    state.mip=FVM_GRAPHICS_MIP_NONE;
    state.filter=FVM_GRAPHICS_TEXTURE_LINEAR;
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
    CHECK(!memcmp(&saved,&out,sizeof(out)));
    return 1;
}


/* EN: Real indexed split-color draw and no publication after a dynamic mip
 * change; shader sources optionally supplied to independent Mesa.
 * RU: Реальный индексный draw двух цветов и откат при динамическом mip;
 * тексты шейдеров можно передать независимой Mesa. */
static int draw(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,int argc,char **argv)
{
    const unsigned long words[]={0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char indices[]={0,0,1,0,2,0};
    unsigned char wire[48],pixels[64],before[64];
    FVM_GraphicsHandle vb,ib;
    FVM_GraphicsSamplerState state;
    FVM_RasterColor blue={0,0,255,255};
    Movie v,f;
    unsigned int i,b;
    pair(&v,&f,0,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    for (i=0;i<12;++i)
    {
        for (b=0;b<4;++b)
        {
            wire[i*4+b]=(unsigned char)(words[i]>>(8*b));
        }
    }
    CHECK(fvm_graphics_device_configure(d,4,4)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,&ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,ib,0,3,indices,sizeof(indices))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    CHECK(fvm_graphics_device_clear(d,blue)==FVM_OK);
    CHECK(fvm_graphics_device_copy_render_target(d,before,4,4,16,64,0)==FVM_OK);
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    state.mip=FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_copy_render_target(d,pixels,4,4,16,64,0)==FVM_OK && !memcmp(before,pixels,64));
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
    CHECK(fvm_graphics_device_present(d)==FVM_OK);
    CHECK(fvm_graphics_device_readback(d,pixels,sizeof(pixels))==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(pixels[i*4]==(i%4<2?255:0) && pixels[i*4+1]==(i%4<2?0:255));
        CHECK(!pixels[i*4+2] && pixels[i*4+3]==255);
    }
    for (i=0;argc==5 && i<4;++i)
    {
        char source[8192];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i%2)?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            i>=2?FVM_GRAPHICS_ESSL_100:FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes)==FVM_OK);
        if (i%2)
        {
            CHECK(strstr(source,"fvm_fs8") && strstr(source,"fvm_fs15") && strstr(source,"else"));
        }
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    return 1;
}


/* EN: Create independent textures and run both explicit and raster checks.
 * RU: Создать независимые текстуры и проверить явные вызовы и растр. */
static int test(int argc,char **argv)
{
    const unsigned char red[]={255,0,0,255},green[]={0,255,0,255};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h,r,g;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(fvm_graphics_texture_create(d,1,1,1,0,&r)==FVM_OK);
    CHECK(fvm_graphics_texture_create(d,1,1,1,0,&g)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,r,0,0,red,4)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,g,0,0,green,4)==FVM_OK);
    CHECK(direct(d,h,r,g) && draw(d,h,argc,argv));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 divergent TEX, static and effective mip rejection, both branches and raster rollback");
    return 1;
}


/* EN: Optionally export four shader texts for GLSL/ESSL comparisons.
 * RU: При необходимости вывести четыре шейдера GLSL/ESSL. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5) && test(argc,argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
