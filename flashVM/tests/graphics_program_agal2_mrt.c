/* Copyright (c) 2026 bhgv
 * EN: AGAL2 MRT register masks, complete fragment ABI and independent GLSL.
 * RU: Маски MRT AGAL2, полный ABI фрагмента и независимый GLSL.
 */
#include "graphics_program_fixture.h"
#include "flashvm/graphics_target.h"
#include <stdlib.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va={0,0,228}; /* Position / Позиция. */
static const Operand fc0={1,0,228}; /* Color 0 / Цвет 0. */
static const Operand fc1={1,1,228}; /* Color 1 / Цвет 1. */
static const Operand fc2={1,2,228}; /* Color 2 / Цвет 2. */
static const Operand fc3={1,3,228}; /* Color 3 / Цвет 3. */
static const Operand fc4x={1,4,0}; /* Depth / Глубина. */
static const Operand fc5={1,5,228}; /* Kill / Отбрасывание. */
static const Operand fc0x={1,0,0}; /* One / Единица. */
static const Operand fc0y={1,0,85}; /* Zero / Ноль. */
static const Operand vx={4,0,0}; /* Varying x / X varying. */
static const float constants[]={1,0,0,1,0,1,0,1,0,0,1,1,1,1,0,1,1.25f,0,0,0,-1,-1,-1,-1}; /* Distinct outputs / Разные выходы. */


/* EN: Mode 0 four colors plus depth; 1 sparse; 2 divergent; 3 discard;
 * 4 failing arithmetic; 5 derivative into oc3.
 * RU: Режим 0 четыре цвета и глубина; 1 разреженный; 2 ветвление;
 * 3 discard; 4 ошибка арифметики; 5 производная в oc3. */
static void pair(Movie *v,Movie *f,unsigned int mode)
{
    begin(v,0);
    begin(f,1);
    v->data[1]=2;
    f->data[1]=2;
    emit(v,0,3,0,15,va,zero);
    emit(v,0,4,0,15,va,zero);
    emit(f,0,3,0,15,fc0,zero);
    if (mode!=1)
    {
        emit(f,0,3,1,7,fc1,zero);
        emit(f,0,3,1,8,fc2,zero);
        emit(f,0,3,2,15,fc2,zero);
    }
    if (mode==2)
    {
        emit(f,31,0,0,0,vx,fc0y);
        emit(f,0,3,3,15,fc3,zero);
        emit(f,32,0,0,0,zero,zero);
        emit(f,0,3,3,15,fc2,zero);
        emit(f,33,0,0,0,zero,zero);
    }
    else if (mode==5)
    {
        emit(f,26,3,3,1,vx,zero);
        emit(f,0,3,3,14,fc3,zero);
    }
    else
    {
        emit(f,0,3,3,15,fc3,zero);
    }
    emit(f,0,6,0,1,fc4x,zero);
    if (mode==3)
    {
        emit(f,39,0,0,0,fc5,zero);
    }
    else if (mode==4)
    {
        emit(f,4,3,1,1,fc0x,fc0y);
    }
}


/* EN: Native-only AGAL2 version flag.
 * RU: Только нативный флаг версии AGAL2. */
static FVM_Result admit(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,const Movie *v,const Movie *f)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}


/* EN: Wire bank bounds, masks, conditional assignment and intact prior plan.
 * RU: Границы формата, маски, условная запись и сохранение прежнего плана. */
static int guards(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f,bad;
    pair(&v,&f,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+4]=4;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=f;
    bad.data[1]=1;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=v;
    emit(&bad,0,3,1,15,va,zero);
    CHECK(admit(d,h,&bad,&f)==FVM_INVALID_ARGUMENT);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+6]=3;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    bad=f;
    bad.data[AGAL_HEADER_BYTES+AGAL_RECORD_BYTES+12]=3;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    pair(&v,&bad,2);
    /* Last else-arm oc3 becomes temp; od and oc0 are still complete.
     * В else oc3 превращён в temp; od и oc0 по-прежнему полны. */
    bad.data[AGAL_HEADER_BYTES+7*AGAL_RECORD_BYTES+7]=2;
    CHECK(admit(d,h,&v,&bad)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    return 1;
}


/* EN: Explicit and bound banks, nonzero output masks, raw depth, kill and
 * failure rollback; previous public output ABI must refuse lossy results.
 * RU: Явные/привязанные банки, маски выходов, исходная глубина, kill и
 * откат; старый публичный ABI отклоняет потерю результата. */
static int invoke(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f;
    FVM_GraphicsShaderInputs2 inputs;
    FVM_GraphicsShaderOutputs2 old,saved_old;
    FVM_GraphicsShaderFragmentOutputs2 out,saved,empty;
    FvmRasterInput quad[FVM_DERIVATIVE_SAMPLES];
    float extra[3][4],depth;
    unsigned int i;
    memset(&inputs,0,sizeof(inputs));
    memset(&out,0x55,sizeof(out));
    memset(&old,0x55,sizeof(old));
    memset(&empty,0,sizeof(empty));
    inputs.struct_size=sizeof(inputs);
    out.struct_size=sizeof(out);
    old.struct_size=sizeof(old);
    empty.struct_size=sizeof(empty);
    memcpy(inputs.constants,constants,sizeof(constants));
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_OK);
    CHECK(out.colors_written==15 && out.depth_written==1 && !out.discarded && out.depth==1.25f);
    CHECK(!memcmp(out.colors,constants,64));
    saved=out;
    saved_old=old;
    CHECK(fvm_graphics_program_run2(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&inputs,&old)==FVM_UNSUPPORTED);
    CHECK(!memcmp(&old,&saved_old,sizeof(old)));
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_FRAGMENT,0,6,constants,24)==FVM_OK);
    inputs.constants[0][0]=0.5f;
    CHECK(fvm_graphics_program_run_bound_fragment2(d,&inputs,&out)==FVM_OK);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_OK && out.colors[0][0]==0.5f);
    inputs.constants[0][0]=1;
    pair(&v,&f,1);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_OK && out.colors_written==9);
    CHECK(!memcmp(out.colors[1],empty.colors[1],32));
    pair(&v,&f,2);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    inputs.varyings[0][0]=-1;
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_OK && out.colors[3][0]==1);
    inputs.varyings[0][0]=1;
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_OK && out.colors[3][2]==1);
    pair(&v,&f,3);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_OK);
    empty.discarded=1;
    CHECK(!memcmp(&out,&empty,sizeof(out)));
    pair(&v,&f,4);
    CHECK(admit(d,h,&v,&f)==FVM_OK);
    saved=out;
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    pair(&v,&f,5);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_run_fragment2(d,h,&inputs,&out)==FVM_UNSUPPORTED);
    CHECK(!memcmp(&out,&saved,sizeof(out)));
    memset(quad,0,sizeof(quad));
    for (i=0;i<4;++i)
    {
        quad[i].varyings[0][0]=(float)(i%2)*0.25f;
    }
    CHECK(fvm_graphics_program_run_quad(d,quad,3,&old,&depth,extra)==FVM_OK);
    CHECK(depth==1.25f && extra[2][0]==0.25f && extra[2][1]==1 && extra[2][3]==1);
    return 1;
}


/* EN: Until multi-attachment submission is admitted, a single-target draw
 * rejects the complete MRT program without publication; export native text.
 * RU: До допуска нескольких целей обычный draw отклоняет MRT без
 * публикации; выдать тексты нативных шейдеров. */
static int draw_and_glsl(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,int argc,char **argv)
{
    const unsigned long words[]={0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char idx[]={0,0,1,0,2,0};
    unsigned char wire[48],before[64],after[64];
    FVM_GraphicsHandle vb,ib;
    FVM_RasterColor blue={0,0,255,255};
    Movie v,f;
    unsigned int i,j;
    pair(&v,&f,0);
    CHECK(admit(d,h,&v,&f)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_device_configure(d,4,4)==FVM_OK);
    for (i=0;i<12;++i)
    {
        for (j=0;j<4;++j)
        {
            wire[i*4+j]=(unsigned char)(words[i]>>(8*j));
        }
    }
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_VERTEX_F32,3,4,&vb)==FVM_OK);
    CHECK(fvm_graphics_buffer_create_typed(d,FVM_GRAPHICS_BUFFER_INDEX_U16,3,1,&ib)==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,vb,0,3,wire,sizeof(wire))==FVM_OK);
    CHECK(fvm_graphics_buffer_upload_elements(d,ib,0,3,idx,sizeof(idx))==FVM_OK);
    CHECK(fvm_graphics_vertex_bind(d,0,vb,0,FVM_GRAPHICS_VERTEX_FLOAT_4)==FVM_OK);
    CHECK(fvm_graphics_device_clear(d,blue)==FVM_OK);
    CHECK(fvm_graphics_device_copy_render_target(d,before,4,4,16,sizeof(before),0)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_device_copy_render_target(d,after,4,4,16,sizeof(after),0)==FVM_OK);
    CHECK(!memcmp(before,after,64));
    for (i=0;argc==5 && i<4;++i)
    {
        char source[8192];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i%2)?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            i>=2?FVM_GRAPHICS_ESSL_100:FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes)==FVM_OK);
        if (i%2)
        {
            CHECK(strstr(source,"gl_FragData[0]") && strstr(source,"gl_FragData[3]") && !strstr(source,"gl_FragColor"));
            CHECK((strstr(source,"GL_EXT_draw_buffers")!=NULL)==(i>=2));
        }
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    return 1;
}


/* EN: A reference device owns all resources until destruction.
 * RU: Эталонное устройство владеет ресурсами до уничтожения. */
static int test(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h;
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(guards(d,h) && invoke(d,h) && draw_and_glsl(d,h,argc,argv));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 four/sparse color outputs, raw od, direct/bound ABI, quad, discard and rollback");
    return 1;
}


/* EN: Optional fixture output paths. RU: Необязательные пути шейдеров. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5) && test(argc,argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
