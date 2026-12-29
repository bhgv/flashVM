/* Copyright (c) 2026 bhgv
 * EN: AGAL2 derivatives, real quads, stage/operation guards and accounting.
 * RU: Производные AGAL2, реальные квадраты, проверки стадий и учёт работы.
 */
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_multisample.h"
#include "flashvm/graphics_depth.h"
#include "flashvm/graphics_stencil.h"
#include <stdlib.h>
#include <float.h>

static const Operand uvx={4,8,0}; /* Varying x / X varying. */
static const Operand c0x={1,0,0}; /* Positive threshold / Положительный порог. */
static const Operand c1x={1,1,0}; /* Negative threshold / Отрицательный порог. */
static const Operand one={1,0,255}; /* One / Единица. */
static const Operand nil={1,0,170}; /* Zero / Ноль. */
static const Operand t3x={2,3,0}; /* Kill value / Значение kill. */
static const Operand t2x={2,2,0}; /* Branch-only temp / Temp ветви. */
static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va={0,0,228}; /* Position / Позиция. */
static const Operand uv={4,8,228}; /* Varying / Межстадийный. */
static const Operand t={2,0,228}; /* Temp / Временный. */
static const Operand coord={2,1,228}; /* Texture coordinate / Координаты tex. */
static const Operand tx={2,0,0}; /* X broadcast / X во всех компонентах. */
static const Operand ty={2,0,85}; /* Y broadcast / Y во всех компонентах. */
static const Operand fc={1,0,228}; /* Bias/color / Смещение/цвет. */


/* EN: Make a nonlinear coordinate shader with in-place derivative writes.
 * RU: Нелинейные координаты с производными в том же регистре. */
static void pair(Movie *v,Movie *f,int textured,unsigned int mip)
{
    begin(v,0);
    begin(f,1);
    v->data[1]=2;
    f->data[1]=2;
    emit(v,0,3,0,15,va,zero);
    emit(v,0,4,8,15,va,zero);
    if (textured==3)
    {
        /* Nested, divergent within both horizontal pairs; ft2 is defined
         * only on the first path, so wrongly executing its div fails.
         * Вложенные расходящиеся ветви; ft2 определён только на первом пути. */
        emit(f,31,0,0,0,uvx,c1x);
        emit(f,0,2,2,1,one,zero);
        emit(f,4,2,0,1,t2x,t2x);
        emit(f,32,0,0,0,zero,zero);
        emit(f,30,0,0,0,uvx,c0x);
        emit(f,0,2,0,1,one,zero);
        emit(f,32,0,0,0,zero,zero);
        emit(f,0,2,0,1,nil,zero);
        emit(f,33,0,0,0,zero,zero);
        emit(f,33,0,0,0,zero,zero);
        emit(f,3,2,0,2,uv,uv);
    }
    else if (textured==1 || textured==2)
    {
        emit(f,3,2,1,3,uv,fc);
        emit(f,1,2,1,3,coord,fc);
        emit_tex(f,2,0,3,coord,15,0,0,0,mip,0);
    }
    else
    {
        emit(f,3,2,0,3,uv,uv);
    }
    emit(f,26,2,0,1,tx,zero);
    emit(f,27,2,0,2,ty,zero);
    if (textured==4)
    {
        emit(f,2,2,3,1,uvx,c1x);
        emit(f,39,0,0,0,t3x,zero);
    }
    emit(f,1,3,0,3,t,fc);
    emit(f,0,3,0,12,fc,zero);
}


/* EN: Native-only opt-in, no guest profile changes.
 * RU: Только нативный допуск, без изменения гостевого профиля. */
static FVM_Result admit(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,const Movie *v,const Movie *f)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,
        FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}


/* EN: Reject unsupported combinations, reserved operands and uninitialized
 * lanes without replacing the existing valid pair.
 * RU: Отклонить сочетания, зарезервированные поля и непрочитанные компоненты
 * без замены прежней допустимой пары. */
static int guards(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f,bad;
    unsigned int reads,helpers;
    FVM_GraphicsShaderInputs2 in;
    FVM_GraphicsShaderOutputs2 out,saved;
    pair(&v,&f,0,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK);
    CHECK(reads==0 && helpers==15);
    bad=f;
    bad.data[1]=1;
    bad.data[AGAL_HEADER_BYTES+8]=0;
    bad.data[AGAL_HEADER_BYTES+16]=0;
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    bad=v;
    emit(&bad,26,2,0,15,va,zero);
    CHECK(admit(d,h,&bad,&f)==FVM_UNSUPPORTED);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+16]=1;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+11]=255;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=f;
    emit_tex(&bad,2,1,15,uv,0,0,0,0,3,0);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    bad=f;
    emit(&bad,39,0,0,0,fc,zero);
    emit(&bad,26,2,0,1,tx,zero);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    bad=f;
    emit(&bad,39,0,0,0,fc,zero);
    emit_tex(&bad,2,1,15,uv,0,0,0,0,0,0);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    bad=f;
    emit(&bad,28,0,0,0,tx,tx);
    emit(&bad,26,2,0,1,tx,zero);
    emit(&bad,33,0,0,0,zero,zero);
    CHECK(admit(d,h,&v,&bad)==FVM_UNSUPPORTED);
    memset(&in,0,sizeof(in));
    memset(&out,0x55,sizeof(out));
    in.struct_size=sizeof(in);
    out.struct_size=sizeof(out);
    saved=out;
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_run_bound2(d,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_UNSUPPORTED);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    return 1;
}


/* EN: Refuse more units than available.
 * RU: Отказать при превышении доступной работы. */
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


/* EN: Run a clipped oversized triangle on a 4x4 target. Squared coordinates
 * distinguish an aligned quad from a forward difference at every odd pixel.
 * RU: Большой отсечённый треугольник на цели 4x4. Квадраты координат
 * отличают выровненные группы от разности вперёд на нечётных пикселях. */
static int draw(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,int textured,int argc,char **argv)
{
    const unsigned long words[]={0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char indices[]={0,0,1,0,2,0};
    const float constants[]={0.5f,0.5f,0,1,-0.5f,0,0,0};
    unsigned char wire[48],pixels[64],saved[64],base[256],small[16]={0};
    FVM_GraphicsHandle vb,ib,texture,empty={NULL,0};
    Movie v,f;
    FVM_GraphicsSamplerState state;
    unsigned int reads,helpers;
    FVM_RasterColor black={0,0,0,0};
    unsigned int i,b;
    size_t budget=10000,used;
    const int sampled=textured==1 || textured==2;
    for (i=0;i<12;++i)
    {
        for (b=0;b<4;++b)
        {
            wire[i*4+b]=(unsigned char)(words[i]>>(8*b));
        }
    }
    CHECK((textured==4?fvm_graphics_device_configure_reference_depth(d,4,4):
        fvm_graphics_device_configure(d,4,4))==FVM_OK);
    if (sampled)
    {
        for (i=0;i<16;++i)
        {
            pixels[4*i]=(i%4==0 || i%4==3)?255:0;
            pixels[4*i+1]=(i/4==0 || i/4==3)?255:0;
            pixels[4*i+2]=0;
            pixels[4*i+3]=255;
        }
        CHECK(fvm_graphics_texture_create(d,textured==2?8:4,textured==2?8:4,1,textured==2?4:1,&texture)==FVM_OK);
        if (textured==2)
        {
            /* Distinct levels: the 8x8 base and small mips give zero derivatives.
             * Различные mip: база 8x8 и малые уровни дают нулевые производные. */
            memset(base,0,sizeof(base));
            CHECK(fvm_graphics_texture_upload(d,texture,0,0,base,sizeof(base))==FVM_OK);
            CHECK(fvm_graphics_texture_upload(d,texture,0,2,small,sizeof(small))==FVM_OK);
            CHECK(fvm_graphics_texture_upload(d,texture,0,3,small,4)==FVM_OK);
        }
        CHECK(fvm_graphics_texture_upload(d,texture,0,textured==2?1:0,pixels,sizeof(pixels))==FVM_OK);
        CHECK(fvm_graphics_texture_bind2(d,15,texture)==FVM_OK);
        pair(&v,&f,1,textured==2?1:0);
        CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
        CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK);
        CHECK(reads==4 && helpers==21);
    }
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,&ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,ib,0,3,indices,sizeof(indices))==FVM_OK);
    if (textured>=3)
    {
        pair(&v,&f,textured,0);
        CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
        CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK);
        CHECK(reads==0 && helpers==(textured==3?45U:21U));
    }
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,2,constants,8)==FVM_OK);
    if (textured==4)
    {
        CHECK(fvm_graphics_device_set_depth_state(d,1,1,FVM_GRAPHICS_COMPARE_ALWAYS)==FVM_OK);
        CHECK(fvm_graphics_device_set_stencil_reference(d,42,255,255)==FVM_OK);
        CHECK(fvm_graphics_device_set_stencil_actions(d,FVM_GRAPHICS_CULL_FRONT_AND_BACK,
            FVM_GRAPHICS_COMPARE_ALWAYS,FVM_GRAPHICS_STENCIL_SET,
            FVM_GRAPHICS_STENCIL_KEEP,FVM_GRAPHICS_STENCIL_KEEP)==FVM_OK);
        CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,black,1.0,7)==FVM_OK);
    }
    else
    {
        CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
    }
    if (sampled)
    {
        CHECK(fvm_graphics_device_copy_render_target(d,saved,4,4,16,64,0)==FVM_OK);
        CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
        state.mip=FVM_GRAPHICS_MIP_LINEAR;
        CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
        CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK && reads==8 && helpers==21);
        state.filter=FVM_GRAPHICS_TEXTURE_LINEAR;
        CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
        CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK && reads==32 && helpers==21);
        state.filter=FVM_GRAPHICS_TEXTURE_NEAREST;
        CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
        CHECK(fvm_graphics_texture_bind2(d,15,empty)==FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_NOT_FOUND);
        CHECK(fvm_graphics_device_copy_render_target(d,pixels,4,4,16,64,0)==FVM_OK);
        CHECK(!memcmp(saved,pixels,64));
        CHECK(fvm_graphics_texture_bind2(d,15,texture)==FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
        CHECK(fvm_graphics_device_copy_render_target(d,pixels,4,4,16,64,0)==FVM_OK);
        for (i=0;i<16;++i)
        {
            CHECK(pixels[i*4]==(i%4<2 ? 0 : 255) && pixels[i*4+1]==(i/4<2 ? 255 : 0));
        }
        CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
        CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
        state.mip=FVM_GRAPHICS_MIP_NONE;
        state.filter=FVM_GRAPHICS_TEXTURE_LINEAR;
        CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
        CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK && reads==16 && helpers==21);
        CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    }
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_OK);
    used=10000-budget;
    CHECK(used>=16U*(sampled?32U:20U));
    CHECK(fvm_graphics_device_present(d)==FVM_OK);
    CHECK(fvm_graphics_device_readback(d,pixels,sizeof(pixels))==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(pixels[i*4]==(i%4<2 ? 0 : 255));
        CHECK(pixels[i*4+1]==(i/4<2 && !(textured==4 && i%4==0) ? 255 : 0));
        CHECK(pixels[i*4+2]==0 && pixels[i*4+3]==(textured==4 && i%4==0?0:255));
    }
    if (textured==4)
    {
        CHECK(fvm_graphics_device_read_reference_depth(d,saved,sizeof(saved))==FVM_OK);
        for (i=0;i<16;++i)
        {
            CHECK(saved[4*i]==(i%4==0?255:0) && saved[4*i+1]==(i%4==0?255:0) &&
                saved[4*i+2]==(i%4==0?255:0) && saved[4*i+3]==(i%4==0?7:42));
        }
    }
    CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
    CHECK(fvm_graphics_device_present(d)==FVM_OK);
    CHECK(fvm_graphics_device_readback(d,saved,sizeof(saved))==FVM_OK);
    budget=used-1;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_ERROR);
    CHECK(fvm_graphics_device_present(d)==FVM_OK);
    CHECK(fvm_graphics_device_readback(d,pixels,sizeof(pixels))==FVM_OK && !memcmp(saved,pixels,sizeof(saved)));
    budget=used;
    CHECK(fvm_graphics_device_draw_triangles_counted(d,ib,0,1,charge,&budget)==FVM_OK && !budget);
    CHECK(fvm_graphics_device_configure_reference_multisample(d,4,4,2,0)==FVM_OK);
    CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
    CHECK(fvm_graphics_device_present(d)==FVM_OK);
    CHECK(fvm_graphics_device_readback(d,pixels,sizeof(pixels))==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(pixels[i*4+3]==(textured==4 && i%4==0?0:255));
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
            CHECK(strstr(source,"dFdx(") && strstr(source,"dFdy("));
            CHECK((strstr(source,"GL_OES_standard_derivatives")!=NULL)==(i>=2));
        }
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    return 1;
}


/* EN: Nonuniform quad footprint: one lane sees one texel, the other
 * three see at least three. Verify each center's own selected mip, not
 * a single LOD copied from the first lane. A helper overflow must not publish.
 * RU: Неоднородный footprint: одна проба видит один тексель, остальные
 * не менее трёх. Проверить собственный mip каждой пробы, а не LOD первой.
 * Переполнение соседа не публикует результат. */
static int footprint(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    const float x[4]={0.125f,0.25f,0.125f,0.625f};
    unsigned char base[256],middle[64],small[16],last[4]={0,0,0,255};
    FVM_GraphicsHandle texture;
    FvmRasterInput input[FVM_DERIVATIVE_SAMPLES];
    FVM_GraphicsShaderOutputs2 out,saved;
    Movie v,f;
    unsigned int i,reads,helpers;
    FVM_GraphicsSamplerState state;
    const float constants[]={0.5f,0.5f,0,1};
    memset(base,0,sizeof(base));
    memset(middle,0,sizeof(middle));
    memset(small,0,sizeof(small));
    for (i=0;i<64;++i)
    {
        base[i*4]=255;
    }
    for (i=0;i<16;++i)
    {
        middle[i*4+1]=255;
    }
    for (i=0;i<4;++i)
    {
        small[i*4+2]=255;
    }
    CHECK(fvm_graphics_texture_create(d,8,8,1,4,&texture)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,texture,0,0,base,sizeof(base))==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,texture,0,1,middle,sizeof(middle))==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,texture,0,2,small,sizeof(small))==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,texture,0,3,last,sizeof(last))==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,15,texture)==FVM_OK);
    pair(&v,&f,0,0);
    begin(&f,1);
    f.data[1]=2;
    emit_tex(&f,3,0,7,uv,15,0,0,0,1,0);
    emit(&f,26,3,0,8,uv,zero);
    /* SWZ xxxx for the derivative's alpha component / SWZ xxxx для alpha. */
    f.data[f.size-AGAL_RECORD_BYTES+11]=0;
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    memset(input,0,sizeof(input));
    for (i=0;i<FVM_DERIVATIVE_SAMPLES;++i)
    {
        input[i].varyings[8][0]=x[i];
        input[i].varyings[8][1]=0.25f;
    }
    for (i=0;i<FVM_DERIVATIVE_SAMPLES;++i)
    {
        CHECK(fvm_graphics_program_run_quad(d,input,i,&out,NULL,NULL)==FVM_OK);
        CHECK(out.output[0]==(i==0?1:0) && out.output[1]==0 && out.output[2]==(i==0?0:1));
        CHECK(out.output[3]==(i<2?0.125f:0.5f));
    }
    saved=out;
    input[0].varyings[8][0]=-FLT_MAX;
    input[1].varyings[8][0]=FLT_MAX;
    CHECK(fvm_graphics_program_run_quad(d,input,3,&out,NULL,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    /* EN: A non-mip texture inside a divergent branch may feed a derivative
     * only after reconvergence. No unselected TEX coordinate is read.
     * RU: TEX без mip в расходящейся ветви может питать производную
     * только после слияния. Координаты невыбранной ветви не читаются. */
    begin(&f,1);
    f.data[1]=2;
    emit(&f,31,0,0,0,uvx,c0x);
    emit_tex(&f,2,0,1,uv,15,0,0,0,0,0);
    emit(&f,32,0,0,0,zero,zero);
    emit(&f,0,2,0,1,fc,zero);
    emit(&f,33,0,0,0,zero,zero);
    emit(&f,26,3,0,1,tx,zero);
    emit(&f,27,3,0,2,tx,zero);
    emit(&f,0,3,0,12,fc,zero);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,1,constants,4)==FVM_OK);
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK && reads==4 && helpers==24);
    for (i=0;i<FVM_DERIVATIVE_SAMPLES;++i)
    {
        input[i].varyings[8][0]=x[i];
    }
    for (i=0;i<FVM_DERIVATIVE_SAMPLES;++i)
    {
        CHECK(fvm_graphics_program_run_quad(d,input,i,&out,NULL,NULL)==FVM_OK);
        CHECK(out.output[0]==(i<2?0:-0.5f) && out.output[1]==(i%2? -0.5f:0));
        CHECK(out.output[2]==0 && out.output[3]==1);
    }
    saved=out;
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    state.mip=FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    CHECK(fvm_graphics_program_run_quad(d,input,3,&out,NULL,NULL)==FVM_UNSUPPORTED);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    return 1;
}


/* EN: Test guard and actual raster on one reference device.
 * RU: Проверить ограничения и растр на эталонном устройстве. */
static int test(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(guards(d,h) && draw(d,h,0,argc>=5?5:1,argv));
    CHECK(draw(d,h,1,argc>=9?5:1,argc>=9?argv+4:argv));
    CHECK(draw(d,h,2,argc>=13?5:1,argc>=13?argv+8:argv));
    CHECK(draw(d,h,3,argc>=17?5:1,argc>=17?argv+12:argv));
    CHECK(draw(d,h,4,argc==21?5:1,argc==21?argv+16:argv));
    CHECK(footprint(d,h));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 arithmetic/texture/mip/reconverged/kill derivatives, 80 pixels, state guards and exact work rollback");
    return 1;
}


/* EN: Optionally emit two GLSL/ESSL shader pairs.
 * RU: По желанию вывести две пары GLSL/ESSL. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5 || argc==9 || argc==13 || argc==17 || argc==21) && test(argc,argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
