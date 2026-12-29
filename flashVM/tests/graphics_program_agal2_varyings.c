/* Copyright (c) 2026 bhgv
 * EN: Independent varying-bank boundaries, ABI guards and actual indexed draw.
 * RU: Независимые границы varying, защита ABI и реальная индексная отрисовка.
 */
#include "graphics_program_fixture.h"
#include "flashvm/graphics_program2.h"
#include <stdlib.h>

static const Operand zero = {0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va = {0,0,228}; /* Position / Позиция. */
static const Operand vc = {1,0,228}; /* Value / Значение. */
static const Operand cx = {1,0,0}; /* Scalar constant / Скаляр. */


/* EN: Generate an independently versioned pair transmitting one register.
 * RU: Создать пару независимых версий, передающую один регистр. */
static void pair(Movie *v, Movie *f, unsigned int vv, unsigned int fv,
    unsigned int reg, unsigned int mask)
{
    Operand source = {4,0,228};
    source.reg = (unsigned char)reg;
    begin(v,0);
    begin(f,1);
    v->data[1] = (unsigned char)vv;
    f->data[1] = (unsigned char)fv;
    emit(v,0,3,0,15,va,zero);
    emit(v,0,4,reg,mask,vc,zero);
    emit(f,0,3,0,15,source,zero);
}


/* EN: Native opt-in upload; no guest feature promotion.
 * RU: Явная нативная загрузка; без расширения гостевой возможности. */
static FVM_Result admit(FVM_GraphicsDevice *d, FVM_GraphicsHandle h,
    const Movie *v, const Movie *f)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,
        FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}


/* EN: Exercise 44 pairs, mismatched limits, partial lanes and old record
 * results, preserving output on rejected high-bank invocations.
 * RU: 44 пары, разные пределы, неполные компоненты и старые выходы;
 * при отказе высокого банка выход неизменен. */
static int matrix(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f;
    FVM_GraphicsShaderInputs2 in;
    FVM_GraphicsShaderOutputs2 out;
    FVM_GraphicsShaderInputs old;
    FVM_GraphicsShaderOutputs old_out,saved;
    FVM_GraphicsShaderConstantBank bank;
    unsigned int vv,fv,reg,j;
    memset(&in,0,sizeof(in));
    memset(&out,0,sizeof(out));
    memset(&old,0,sizeof(old));
    memset(&old_out,0,sizeof(old_out));
    memset(&bank,0,sizeof(bank));
    in.struct_size=sizeof(in);
    out.struct_size=sizeof(out);
    old.struct_size=sizeof(old);
    old_out.struct_size=sizeof(old_out);
    bank.struct_size=sizeof(bank);
    for (j=0;j<4;++j)
    {
        in.constants[0][j]=(float)(1+j);
        old.constants[0][j]=in.constants[0][j];
        bank.rows[0][j]=in.constants[0][j];
    }
    for (vv=1;vv<=2;++vv)
    {
        for (fv=1;fv<=2;++fv)
        {
            for (reg=0;reg<=10;++reg)
            {
                int ok=reg<(vv==2 && fv==2 ? 10U : 8U);
                pair(&v,&f,1,1,0,15);
                CHECK(admit(d,h,&v,&f)==FVM_OK);
                pair(&v,&f,vv,fv,reg,15);
                CHECK(admit(d,h,&v,&f)==(ok ? FVM_OK : FVM_INVALID_ARGUMENT));
                saved=old_out;
                if (ok)
                {
                    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_VERTEX,&in,&out)==FVM_OK);
                    CHECK(!memcmp(out.varyings[reg],in.constants[0],sizeof(out.output)));
                    memcpy(in.varyings,out.varyings,sizeof(in.varyings));
                    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
                    CHECK(!memcmp(out.output,in.constants[0],sizeof(out.output)));
                    CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_VERTEX,&old,&old_out)==
                        (reg<8 ? FVM_OK : FVM_INVALID_ARGUMENT));
                    if (reg>=8)
                    {
                        CHECK(!memcmp(&saved,&old_out,sizeof(saved)));
                        CHECK(fvm_graphics_program_run_extended(d,h,FVM_GRAPHICS_SHADER_VERTEX,&old,&bank,&old_out)==FVM_INVALID_ARGUMENT);
                        CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&old,&old_out)==FVM_INVALID_ARGUMENT);
                        CHECK(!memcmp(&saved,&old_out,sizeof(saved)));
                    }
                    pair(&v,&f,vv,fv,reg,7);
                    CHECK(admit(d,h,&v,&f)==FVM_INVALID_ARGUMENT);
                    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&in,&out)==FVM_OK);
                    CHECK(!memcmp(out.output,in.constants[0],sizeof(out.output)));
                }
                else
                {
                    CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_VERTEX,&old,&old_out)==FVM_OK);
                    CHECK(old_out.varyings[0][0]==1);
                }
            }
        }
    }
    /* Legacy stage without high reads can still pair with newer stage.
     * Старая стадия без высоких чтений может связываться с новой. */
    pair(&v,&f,2,1,0,15);
    emit(&v,0,4,9,15,vc,zero);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_VERTEX,&in,&out)==FVM_OK);
    CHECK(out.varyings[9][3]==4);
    return 1;
}


/* EN: Conditional high writes require full records even when their branch
 * is not taken, and cannot satisfy definite fragment linkage.
 * RU: Условные высокие записи требуют полного ABI даже вне выбранной ветви;
 * для связывания фрагмента нужна гарантированная запись. */
static int flow(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f;
    Operand v9={4,9,228};
    FVM_GraphicsShaderInputs old;
    FVM_GraphicsShaderOutputs out,saved;
    begin(&v,0);
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit(&v,0,3,0,15,va,zero);
    emit(&v,29,0,0,0,cx,cx); /* ine: never executes / Не исполняется. */
    emit(&v,0,4,9,15,vc,zero);
    emit(&v,33,0,0,0,zero,zero);
    emit(&f,0,3,0,15,vc,zero);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    memset(&old,0,sizeof(old));
    memset(&out,0,sizeof(out));
    old.struct_size=sizeof(old);
    out.struct_size=sizeof(out);
    saved=out;
    CHECK(fvm_graphics_program_run_bound(d,FVM_GRAPHICS_SHADER_VERTEX,&old,&out)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_run_bound_vertex(d,0,&out)==FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&saved,&out,sizeof(saved)));
    begin(&f,1);
    f.data[1]=2;
    emit(&f,0,3,0,15,v9,zero);
    CHECK(admit(d,h,&v,&f)==FVM_INVALID_ARGUMENT);
    return 1;
}


/* EN: Draw an oversized triangle, clipping high varyings then interpolating
 * them. Both v8/v9 feed fragment comparison; CPU and Mesa expect split color.
 * RU: Отсечь большой треугольник, интерполировать высокие varying.
 * v8/v9 участвуют в сравнении фрагмента; CPU и Mesa ждут два цвета. */
static int draw(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,int argc,char **argv)
{
    static const Operand v8x={4,8,0};
    static const Operand v9x={4,9,0};
    static const Operand t0x={2,0,0};
    static const Operand red={1,1,228};
    static const Operand green={1,2,228};
    const unsigned long words[]={0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char indices[]={0,0,1,0,2,0};
    const float constants[]={0,0,0,0,1,0,0,1,0,1,0,1};
    const float vertex_constants[]={0,0,0,0};
    unsigned char wire[48],pixels[64];
    FVM_GraphicsHandle vb,ib;
    FVM_RasterColor black={0,0,0,0};
    FVM_GraphicsShaderOutputs2 full,saved;
    FVM_GraphicsShaderInputs2 input;
    Movie v,f;
    unsigned int i,b;
    begin(&v,0);
    begin(&f,1);
    v.data[1]=2;
    f.data[1]=2;
    emit(&v,0,3,0,15,va,zero);
    emit(&v,0,4,8,1,va,zero);
    emit(&v,0,4,9,1,vc,zero);
    emit(&f,1,2,0,1,v8x,v9x);
    emit(&f,31,0,0,0,t0x,cx);
    emit(&f,0,3,0,15,red,zero);
    emit(&f,32,0,0,0,zero,zero);
    emit(&f,0,3,0,15,green,zero);
    emit(&f,33,0,0,0,zero,zero);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_VERTEX,0,1,vertex_constants,4)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,3,constants,12)==FVM_OK);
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
    memset(&full,0,sizeof(full));
    full.struct_size=sizeof(full);
    CHECK(fvm_graphics_program_run_bound_vertex2(d,0,&full)==FVM_OK);
    CHECK(full.varyings[8][0]==-1 && full.varyings[9][0]==0);
    memset(&input,0,sizeof(input));
    input.struct_size=sizeof(input);
    memcpy(input.varyings,full.varyings,sizeof(input.varyings));
    CHECK(fvm_graphics_program_run_bound2(d,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&full)==FVM_OK);
    CHECK(full.output[0]==1 && full.output[1]==0);
    saved=full;
    input.struct_size=sizeof(FVM_GraphicsShaderInputs);
    CHECK(fvm_graphics_program_run_bound2(d,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&full)==FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&saved,&full,sizeof(full)));
    CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
    CHECK(fvm_graphics_device_present(d)==FVM_OK);
    CHECK(fvm_graphics_device_readback(d,pixels,sizeof(pixels))==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(pixels[i*4]==(i%4<2 ? 255 : 0));
        CHECK(pixels[i*4+1]==(i%4<2 ? 0 : 255));
        CHECK(pixels[i*4+2]==0 && pixels[i*4+3]==255);
    }
    for (i=0;argc==5 && i<4;++i)
    {
        char source[8192];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i%2)?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            i>=2?FVM_GRAPHICS_ESSL_100:FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes)==FVM_OK);
        CHECK(strstr(source,"fvm_v8") && strstr(source,"fvm_v9"));
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    return 1;
}


/* EN: Run independent version/ABI and raster checks on one CPU device.
 * RU: Выполнить независимые проверки версий/ABI и растра на CPU. */
static int test(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h;
    CHECK(FVM_GRAPHICS_AGAL_VARYINGS==8U && FVM_GRAPHICS_AGAL2_VARYINGS==10U);
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(matrix(d,h) && flow(d,h) && draw(d,h,argc,argv));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 44 varying stage/version pairs, legacy rollback, definite writes, v8/v9 clipped raster");
    return 1;
}


/* EN: Optionally emit four independently compilable shader texts.
 * RU: По желанию выдать четыре независимо компилируемых текста шейдеров. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5) && test(argc,argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
