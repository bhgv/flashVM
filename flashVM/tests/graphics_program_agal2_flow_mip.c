/* Copyright (c) 2026 bhgv
 * EN: AGAL2 converged mip sampling before/after divergent flow and rollback.
 * RU: Сошедшиеся mip-выборки до/после ветвления AGAL2 и откат.
 */
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_target.h"
#include "flashvm/graphics_multisample.h"
#include <stdlib.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va0={0,0,228}; /* Position / Позиция. */
static const Operand uv={4,0,228}; /* Varying / Интерполянт. */
static const Operand ux={4,0,0}; /* Horizontal coordinate / X. */
static const Operand fc0x={1,0,0}; /* Threshold / Порог. */
static const Operand fc1={1,1,228}; /* Else-arm coordinates / Координаты else. */
static const Operand ft0={2,0,228}; /* Converged coordinates / Координаты после слияния. */
static const Operand ft1={2,1,228}; /* Sample before branch / Выборка до ветвления. */
static const float constants[]={-.5f,0,0,0,.5f,0,0,1}; /* Branch selects 0 or .5 / Выбор 0 или .5. */


/* EN: Both reconverged mip instructions use fs15, while only one branch
 * samples fs8 without mip. Optional lexical KIL precedes the second mip.
 * RU: Обе сошедшиеся mip-команды используют fs15, только одна ветвь читает
 * fs8 без mip. Необязательный KIL перед второй mip-командой. */
static void pair(Movie *v,Movie *f,unsigned int mip,unsigned int branch_mip,int kill,int ignore)
{
    size_t state_byte;
    begin(v,0);
    begin(f,1);
    v->data[1]=2;
    f->data[1]=2;
    emit(v,0,3,0,15,va0,zero);
    emit(v,0,4,0,15,va0,zero);
    state_byte=f->size+22U;
    emit_tex(f,2,1,15,uv,15,0,0,0,mip,0);
    if (ignore)
    {
        f->data[state_byte]|=4;
    }
    emit(f,31,0,0,0,ux,fc0x);
    emit_tex(f,2,0,15,uv,8,0,0,0,branch_mip,0);
    emit(f,32,0,0,0,zero,zero);
    emit(f,0,2,0,15,fc1,zero);
    emit(f,33,0,0,0,zero,zero);
    if (kill)
    {
        emit(f,39,0,0,0,fc1,zero);
    }
    state_byte=f->size+22U;
    emit_tex(f,3,0,15,ft0,15,0,0,0,mip,0);
    if (ignore)
    {
        f->data[state_byte]|=4;
    }
    emit(f,0,3,0,4,ft1,zero);
}


/* EN: Opt into native AGAL2 and optional ignoresampler wire bit.
 * RU: Допуск нативного AGAL2 и необязательного бита ignoresampler. */
static FVM_Result admit(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,const Movie *v,const Movie *f)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,
        FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET|FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE);
}


/* EN: Upload four solid distinct 8/4/2/1 mip levels and a branch texture.
 * RU: Загрузить четыре одноцветных mip 8/4/2/1 и текстуру ветви. */
static int textures(FVM_GraphicsDevice *d)
{
    const unsigned char color[4][4]={{255,0,0,255},{255,255,0,255},{0,255,255,255},{0,0,255,255}};
    const unsigned char black[]={0,0,0,255};
    FVM_GraphicsHandle t,b;
    unsigned char bytes[256];
    unsigned int level,i,side;
    CHECK(fvm_graphics_texture_create(d,8,8,1,4,&t)==FVM_OK);
    CHECK(fvm_graphics_texture_create(d,1,1,1,1,&b)==FVM_OK);
    for (level=0;level<4;++level)
    {
        side=8U>>level;
        for (i=0;i<side*side;++i)
        {
            memcpy(bytes+4*i,color[level],4);
        }
        CHECK(fvm_graphics_texture_upload(d,t,0,level,bytes,side*side*4)==FVM_OK);
    }
    CHECK(fvm_graphics_texture_upload(d,b,0,0,black,4)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,15,t)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,8,b)==FVM_OK);
    return 1;
}


/* EN: Exact fullscreen coverage, one index triangle.
 * RU: Полное покрытие одним индексным треугольником. */
static int geometry(FVM_GraphicsDevice *d,FVM_GraphicsHandle *ib)
{
    const unsigned long pos[]={0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char idx[]={0,0,1,0,2,0};
    unsigned char wire[48];
    FVM_GraphicsHandle vb;
    unsigned int i,j;
    for (i=0;i<12;++i)
    {
        for (j=0;j<4;++j)
        {
            wire[i*4+j]=(unsigned char)(pos[i]>>(8*j));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,*ib,0,3,idx,sizeof(idx))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    return 1;
}


/* EN: Every real pixel sees the same quad LOD, independent of branch PC.
 * For center-offset samples, x0/x1 diverge; x2/x3 reconverge identically.
 * RU: Пиксель получает LOD квадрата независимо от PC ветви; x0/x1 расходятся,
 * x2/x3 имеют одинаковые координаты. */
static int pixels(FVM_GraphicsDevice *d,int mip)
{
    unsigned char data[64];
    unsigned int i;
    CHECK(fvm_graphics_device_copy_render_target(d,data,4,4,16,64,0)==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(data[i*4]==(mip && i%4<2?0:255));
        CHECK(data[i*4+1]==(mip && i%4<2?255:0));
        CHECK(data[i*4+2]==(mip?255:0) && data[i*4+3]==255);
    }
    return 1;
}


/* EN: Reject budget exhaustion without modifying attachments.
 * RU: Отклонить исчерпание бюджета без изменения цели. */
static FVM_Result charge(void *state,size_t units)
{
    size_t *left=(size_t *)state;
    if (units>*left)
    {
        return FVM_ERROR;
    }
    *left-=units;
    return FVM_OK;
}


/* EN: Static/effective/ignored states, both explicit and raster semantics;
 * illegal branch mip or post-KIL mip leaves the prior plan intact.
 * RU: Статическое/эффективное/ignored состояние, явные и растровые вызовы;
 * mip в ветви или после KIL оставляет старый план. */
static int run(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,FVM_GraphicsHandle ib,int argc,char **argv)
{
    Movie v,f,bad;
    FVM_GraphicsShaderInputs2 in;
    FVM_GraphicsShaderOutputs2 out;
    FVM_GraphicsSamplerState state;
    FVM_RasterColor black={0,0,0,0};
    unsigned int reads,helpers,quad,i;
    size_t budget,used;
    unsigned char before[64],after[64];
    pair(&v,&f,1,0,0,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,2,constants,8)==FVM_OK);
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,&quad)==FVM_OK &&
        reads==12 && helpers==24 && quad==1);
    memset(&in,0,sizeof(in));
    in.struct_size=sizeof(in);
    out.struct_size=sizeof(out);
    memcpy(in.constants,constants,sizeof(constants));
    in.varyings[0][0]=-.75f;
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
    CHECK(out.output[0]==1 && !out.output[1] && !out.output[2] && out.output[3]==1);
    pair(&v,&bad,1,1,0,0);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    pair(&v,&bad,1,0,1,0);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_configure(d,4,4)==FVM_OK);
    CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
    budget=10000;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_OK && pixels(d,1));
    used=10000-budget;
    CHECK(used>16U*(8U+24U+12U));
    CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
    CHECK(fvm_graphics_device_copy_render_target(d,before,4,4,16,64,0)==FVM_OK);
    budget=used-1U;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_ERROR);
    CHECK(fvm_graphics_device_copy_render_target(d,after,4,4,16,64,0)==FVM_OK && !memcmp(before,after,64));
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    state.mip=FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_program_set_sampler_state2(d,8,&state)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_copy_render_target(d,after,4,4,16,64,0)==FVM_OK && !memcmp(before,after,64));
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK && pixels(d,1));
    for (i=0;argc==5 && i<4;++i)
    {
        char source[8192];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i%2)?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            i>=2?FVM_GRAPHICS_ESSL_100:FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes)==FVM_OK);
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    pair(&v,&f,0,0,0,1);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    state.mip=FVM_GRAPHICS_MIP_NONE;
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,&quad)==FVM_OK && reads==3 && !helpers && !quad);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK && pixels(d,0));
    state.mip=FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,&quad)==FVM_OK && reads==12 && helpers==24 && quad);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK && pixels(d,1));
    CHECK(fvm_graphics_device_configure_reference_multisample(d,4,4,4,0)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK && pixels(d,1));
    pair(&v,&f,0,0,1,1);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_UNSUPPORTED);
    CHECK(pixels(d,1));
    return 1;
}


/* EN: Run under native CPU device; output optional GLSL/ESSL shader paths.
 * RU: CPU-устройство; необязательные пути шейдеров GLSL/ESSL. */
static int test(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h,ib;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK && textures(d) && geometry(d,&ib));
    CHECK(run(d,h,ib,argc,argv));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 converged flow mip before/after divergent TEX, effective state, exact quad cost and rollback");
    return 1;
}


/* EN/RU: Test entry / Вход теста. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5) && test(argc,argv)?EXIT_SUCCESS:EXIT_FAILURE;
}
