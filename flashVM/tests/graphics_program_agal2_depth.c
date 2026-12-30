/* Copyright (c) 2026 bhgv
 * EN: AGAL2 scalar fragment depth, late D24/S8 order and rollback.
 * RU: Скалярная глубина AGAL2, поздняя проверка D24/S8 и откат.
 */
#include "graphics_program_fixture.h"
#include "flashvm/graphics_depth.h"
#include "flashvm/graphics_stencil.h"
#include "flashvm/graphics_target.h"
#include <stdlib.h>
#include <float.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand position={0,0,228}; /* Clip position / Clip-позиция. */
static const Operand vx={4,0,0}; /* Varying x / Компонента x varying. */
static const Operand color={1,0,228}; /* Color / Цвет. */
static const Operand cx={1,0,0}; /* Color x / Цвет x. */
static const Operand cz={1,0,170}; /* Zero / Ноль. */
static const Operand dx={1,1,0}; /* Candidate depth x / Глубина x. */
static const Operand dy={1,1,85}; /* Candidate depth y / Глубина y. */


/* EN: Generate a v2 pair: mode 0 constant depth, 1 divergence, 2 derivative,
 * 3 discard, 4 nonfinite arithmetic. Independently assembled type 6 od.x.
 * RU: Пара v2: 0 константа, 1 ветвления, 2 производная, 3 discard,
 * 4 неконечная арифметика. Независимый код type 6 od.x. */
static void pair(Movie *v,Movie *f,unsigned int mode)
{
    begin(v,0);
    begin(f,1);
    v->data[1]=2;
    f->data[1]=2;
    emit(v,0,3,0,15,position,zero);
    emit(v,0,4,0,15,position,zero);
    emit(f,0,3,0,15,color,zero);
    if (mode==1)
    {
        emit(f,31,0,0,0,vx,cz);
        emit(f,0,6,0,1,dx,zero);
        emit(f,32,0,0,0,zero,zero);
        emit(f,0,6,0,1,dy,zero);
        emit(f,33,0,0,0,zero,zero);
    }
    else if (mode==2)
    {
        emit(f,26,6,0,1,vx,zero);
    }
    else
    {
        emit(f,0,6,0,1,dx,zero);
        if (mode==3)
        {
            emit(f,39,0,0,0,vx,zero);
        }
        else if (mode==4)
        {
            emit(f,4,6,0,1,cx,cz);
        }
    }
}


/* EN: Upload with explicit native wire-version admission.
 * RU: Загрузить с явным допуском нативной версии формата. */
static FVM_Result admit(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,const Movie *v,const Movie *f)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}


/* EN: Exercise destination legality, separate color/depth definite masks,
 * and old explicit invocation output rollback.
 * RU: Проверить допустимость назначения, независимые маски цвета/глубины
 * и откат прежнего явного вызова. */
static int guards(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f,bad;
    FVM_GraphicsShaderInputs2 inputs;
    FVM_GraphicsShaderOutputs2 out,saved;
    pair(&v,&f,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    bad=f;
    bad.data[1]=1;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=v;
    emit(&bad,0,6,0,1,position,zero);
    CHECK(admit(d,h,&bad,&f)==FVM_INVALID_ARGUMENT);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+4]=1;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+6]=2;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+12]=6;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    /* Depth is not a color write; complete color is still mandatory.
     * Глубина не заменяет запись цвета. */
    bad=f;
    bad.data[AGAL_HEADER_BYTES+6]=14;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    pair(&v,&bad,1);
    bad.data[AGAL_HEADER_BYTES+4*AGAL_RECORD_BYTES+7]=2;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    memset(&inputs,0,sizeof(inputs));
    memset(&out,0x55,sizeof(out));
    inputs.struct_size=sizeof(inputs);
    out.struct_size=sizeof(out);
    saved=out;
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&inputs,&out)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_run_bound2(d,FVM_GRAPHICS_SHADER_FRAGMENT,&inputs,&out)==FVM_UNSUPPORTED);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    return 1;
}


/* EN: Fill one full-screen triangle with constant interpolated z=0.75.
 * RU: Полноэкранный треугольник с интерполированной z=0.75. */
static int geometry(FVM_GraphicsDevice *d,FVM_GraphicsHandle *ib)
{
    const unsigned long words[]={0xbf800000UL,0xbf800000UL,0x3f400000UL,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0x3f400000UL,0x3f800000UL,0xbf800000UL,0x40400000UL,0x3f400000UL,0x3f800000UL};
    const unsigned char idx[]={0,0,1,0,2,0};
    unsigned char wire[48];
    FVM_GraphicsHandle vb;
    unsigned int i,j;
    for (i=0;i<12;++i)
    {
        for (j=0;j<4;++j)
        {
            wire[i*4+j]=(unsigned char)(words[i]>>(8*j));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,*ib,0,3,idx,sizeof(idx))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    return 1;
}


/* EN: Test the actual color and D24/S8 bytes for every covered pixel.
 * RU: Проверить точные байты RGBA и D24/S8 каждого пикселя. */
static int image(FVM_GraphicsDevice *d,unsigned int mode,unsigned int depth_write)
{
    unsigned char pixels[64],depth[64];
    unsigned int i;
    CHECK(fvm_graphics_device_copy_render_target(d,pixels,4,4,16,sizeof(pixels),0)==FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(d,depth,sizeof(depth))==FVM_OK);
    for (i=0;i<16;++i)
    {
        const int pass=mode==0 || mode==2 ||
            (mode==1 && i%4<2) || (mode==3 && i%4>=2);
        unsigned long value=pass && depth_write ? (mode==2?0x800000UL:0x400000UL) : 0x800000UL;
        unsigned int stencil=pass?42U:mode==3?7U:8U;
        CHECK(pixels[i*4]==(pass?255:0) && !pixels[i*4+1] && pixels[i*4+2]==(pass?0:255) && pixels[i*4+3]==255);
        CHECK(depth[i*4]==(unsigned char)value && depth[i*4+1]==(unsigned char)(value>>8) &&
            depth[i*4+2]==(unsigned char)(value>>16) && depth[i*4+3]==stencil);
    }
    return 1;
}


/* EN: Export the divergent shader text for independent Mesa testing.
 * RU: Выдать текст расходящегося шейдера для независимой проверки Mesa. */
static int emit_glsl(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,int argc,char **argv)
{
    unsigned int i;
    for (i=0;argc==5 && i<4;++i)
    {
        char source[8192];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i%2)?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            i>=2?FVM_GRAPHICS_ESSL_100:FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes)==FVM_OK);
        if (i%2)
        {
            CHECK(strstr(source,i>=2?"gl_FragDepthEXT":"gl_FragDepth"));
            CHECK((strstr(source,"GL_EXT_frag_depth")!=NULL)==(i>=2));
        }
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    return 1;
}


/* EN: Actual late depth comparison, negative/positive control, discard,
 * disabled writes, malformed arithmetic rollback and generated GLSL.
 * RU: Реальная поздняя проверка глубины, положительный/отрицательный
 * контроль, discard, запрет записи, откат арифметики и GLSL. */
static int raster(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,int argc,char **argv)
{
    const float constants[]={1,0,0,1,0.25f,0.9f,0,0};
    FVM_GraphicsHandle ib;
    FVM_RasterColor blue={0,0,255,255};
    Movie v,f;
    unsigned char before[64],after[64],old_depth[64],new_depth[64];
    unsigned int mode,i;
    CHECK(fvm_graphics_device_configure_reference_depth(d,4,4)==FVM_OK);
    CHECK(geometry(d,&ib));
    CHECK(fvm_graphics_device_set_stencil_reference(d,42,255,255)==FVM_OK);
    CHECK(fvm_graphics_device_set_stencil_actions(d,FVM_GRAPHICS_CULL_FRONT_AND_BACK,FVM_GRAPHICS_COMPARE_ALWAYS,
        FVM_GRAPHICS_STENCIL_SET,FVM_GRAPHICS_STENCIL_INCREMENT_WRAP,FVM_GRAPHICS_STENCIL_ZERO)==FVM_OK);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,2,constants,8)==FVM_OK);
    for (mode=0;mode<4;++mode)
    {
        pair(&v,&f,mode);
        CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
        CHECK(fvm_graphics_device_set_depth_state(d,1,1,mode==2?FVM_GRAPHICS_COMPARE_LESS_EQUAL:FVM_GRAPHICS_COMPARE_LESS)==FVM_OK);
        CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,blue,0.5,7)==FVM_OK);
        CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK && image(d,mode,1));
        if (mode==1)
        {
            CHECK(emit_glsl(d,h,argc,argv));
            /* EN: Interpolated z passes, but shader right half fails.
             * RU: Интерполированная z проходит, правая половина шейдера — нет. */
            CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,blue,0.8,7)==FVM_OK);
            CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
            CHECK(fvm_graphics_device_copy_render_target(d,after,4,4,16,sizeof(after),0)==FVM_OK);
            CHECK(fvm_graphics_device_read_reference_depth(d,new_depth,sizeof(new_depth))==FVM_OK);
            for (i=0;i<16;++i)
            {
                CHECK(after[4*i]==(i%4<2?255:0) && after[4*i+2]==(i%4<2?0:255));
                CHECK(new_depth[4*i]==(i%4<2?0:204) && new_depth[4*i+1]==(i%4<2?0:204) &&
                    new_depth[4*i+2]==(i%4<2?64:204) && new_depth[4*i+3]==(i%4<2?42:8));
            }
            CHECK(fvm_graphics_device_set_depth_state(d,1,0,FVM_GRAPHICS_COMPARE_LESS)==FVM_OK);
            CHECK(fvm_graphics_device_clear_reference(d,FVM_GRAPHICS_REFERENCE_CLEAR_ALL,blue,0.5,7)==FVM_OK);
            CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK && image(d,mode,0));
        }
    }
    pair(&v,&f,4);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_device_copy_render_target(d,before,4,4,16,sizeof(before),0)==FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(d,old_depth,sizeof(old_depth))==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_copy_render_target(d,after,4,4,16,sizeof(after),0)==FVM_OK);
    CHECK(fvm_graphics_device_read_reference_depth(d,new_depth,sizeof(new_depth))==FVM_OK);
    CHECK(!memcmp(before,after,64) && !memcmp(old_depth,new_depth,64));
    return 1;
}


/* EN: Run on one reference device; optional four GLSL fixture paths.
 * RU: Проверить на эталонном устройстве; опционально четыре пути GLSL. */
static int test(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(guards(d,h) && raster(d,h,argc,argv));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 od.x late D24/S8, branches, derivatives, discard, masks and atomic rollback");
    return 1;
}


/* EN: Optionally output four shader fixtures for independent test.
 * RU: По желанию вывести четыре шейдера для независимой проверки. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5) && test(argc,argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
