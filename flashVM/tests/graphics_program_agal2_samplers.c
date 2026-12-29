/* Copyright (c) 2026 bhgv
 * EN: Versioned sampler bounds, full-bank draw, and owner-local lifecycle.
 * RU: Границы версий fs, отрисовка полного банка и жизненный цикл владельца.
 */
#include "graphics_tex_wire_fixture.h"
#include "flashvm/graphics_target.h"
#include <math.h>
#include <stdlib.h>

static const Operand zero={0,0,0}; /* Empty operand / Пустой операнд. */
static const Operand va={0,0,228}; /* Position / Позиция. */
static const Operand vc={1,0,228}; /* Coordinates / Координаты. */
static const Operand uv={4,0,228}; /* Interpolator / Интерполятор. */
static const Operand acc={2,0,228}; /* Accumulator / Аккумулятор. */
static const Operand tmp={2,1,228}; /* Sample / Выборка. */


/* EN: Build a vertex plan and optionally one sampled fragment slot.
 * RU: Собрать вершинный план и по необходимости один fs фрагмента. */
static void pair(Movie *v,Movie *f,unsigned int version,unsigned int slot)
{
    begin(v,0);
    begin(f,1);
    f->data[1]=(unsigned char)version;
    emit(v,0,3,0,15,va,zero);
    emit(v,0,4,0,15,vc,zero);
    emit_tex(f,3,0,15,uv,slot,0,0,0,0,0);
}


/* EN: Upload independent wire bytes with native-only version and state flags.
 * RU: Загрузить независимые байты с нативными флагами версии и состояния. */
static FVM_Result admit(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,
    const Movie *v,const Movie *f,unsigned int extra)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,
        FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET|extra);
}


/* EN: Exact expected per-slot texel, unique even in lower/upper banks.
 * RU: Точный ожидаемый тексель слота, уникальный в обоих банках. */
static void texel(unsigned int slot,unsigned char *rgba)
{
    rgba[0]=(unsigned char)(slot+1U);
    rgba[1]=(unsigned char)(16U-slot);
    rgba[2]=(unsigned char)(2U*(slot%2U));
    rgba[3]=(unsigned char)(slot==15U ? 255U : 0U);
}


/* EN: Bind independent textures, then validate 34 version/register pairs,
 * declared metadata, old API boundaries and transactional replacement.
 * RU: Привязать независимые текстуры; проверить 34 пары версия/регистр,
 * объявленные метаданные, старый API и транзакционную замену. */
static int matrix(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,FVM_GraphicsHandle *textures)
{
    Movie v,f;
    FVM_GraphicsSamplerState state,saved;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    FVM_GraphicsTextureEncoding encoding;
    FVM_GraphicsHandle got;
    unsigned int version,slot,faces,j;
    unsigned char rgba[4];
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    memset(&input,0,sizeof(input));
    memset(&output,0,sizeof(output));
    input.struct_size=sizeof(input);
    output.struct_size=sizeof(output);
    for (slot=0;slot<16;++slot)
    {
        texel(slot,rgba);
        CHECK(fvm_graphics_texture_create(d,1,1,1,0,textures+slot)==FVM_OK);
        CHECK(fvm_graphics_texture_upload(d,textures[slot],0,0,rgba,sizeof(rgba))==FVM_OK);
        CHECK(fvm_graphics_texture_bind2(d,slot,textures[slot])==FVM_OK);
        CHECK(fvm_graphics_texture_get_bound2(d,slot,&got)==FVM_OK && got.token==textures[slot].token);
        CHECK(fvm_graphics_texture_get_bound(d,slot,&got)==(slot<8 ? FVM_OK : FVM_INVALID_ARGUMENT));
        if (slot>=8)
        {
            CHECK(fvm_graphics_texture_bind(d,slot,textures[0])==FVM_INVALID_ARGUMENT);
            CHECK(fvm_graphics_texture_get_bound2(d,slot,&got)==FVM_OK && got.token==textures[slot].token);
        }
    }
    CHECK(fvm_graphics_texture_bind2(d,16,textures[0])==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_get_bound2(d,16,&got)==FVM_INVALID_ARGUMENT);
    for (version=1;version<=2;++version)
    {
        for (slot=0;slot<=16;++slot)
        {
            int ok=slot<(version==1 ? 8U : 16U);
            unsigned int used=ok ? slot : 0U;
            pair(&v,&f,1,0);
            CHECK(admit(d,h,&v,&f,0)==FVM_OK);
            pair(&v,&f,version,slot);
            CHECK(admit(d,h,&v,&f,0)==(ok ? FVM_OK : FVM_INVALID_ARGUMENT));
            CHECK(fvm_graphics_program_sampler2(d,h,used,&faces,&state)==FVM_OK && faces==1);
            CHECK(fvm_graphics_program_sampler_encoding2(d,h,used,&encoding)==FVM_OK &&
                encoding==FVM_GRAPHICS_TEXTURE_RGBA);
            saved=state;
            faces=99;
            CHECK(fvm_graphics_program_sampler2(d,h,16,&faces,&state)==FVM_INVALID_ARGUMENT &&
                faces==99 && !memcmp(&saved,&state,sizeof(state)));
            if (used>=8)
            {
                CHECK(fvm_graphics_program_sampler(d,h,used,&faces,&state)==FVM_INVALID_ARGUMENT);
                CHECK(fvm_graphics_program_sampler_encoding(d,h,used,&encoding)==FVM_INVALID_ARGUMENT);
                CHECK(upload(d,h,&v,&f)==FVM_UNSUPPORTED);
            }
            else
            {
                CHECK(fvm_graphics_program_sampler(d,h,used,&faces,&state)==FVM_OK);
            }
            CHECK(fvm_graphics_program_sampler2(d,h,used==0 ? 1U : 0U,&faces,&state)==FVM_NOT_FOUND);
            CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output)==FVM_OK);
            texel(used,rgba);
            for (j=0;j<4;++j)
            {
                CHECK(fabs(output.output[j]-rgba[j]/255.0)<0.000001);
            }
        }
    }
    pair(&v,&f,1,0);
    CHECK(admit(d,h,&v,&f,0)==FVM_OK);
    CHECK(fvm_graphics_program_sampler2(d,h,8,&faces,&state)==FVM_INVALID_ARGUMENT);
    pair(&v,&f,2,15);
    f.data[7+16+1]=1; /* Nonzero high wire byte / Старший байт. */
    CHECK(admit(d,h,&v,&f,0)==FVM_INVALID_ARGUMENT);
    pair(&v,&f,2,15);
    emit_tex(&f,3,0,15,uv,15,0,0,1,0,0);
    CHECK(admit(d,h,&v,&f,0)==FVM_UNSUPPORTED);
    pair(&v,&f,2,15);
    v.data[1]=2;
    emit_tex(&v,3,0,15,va,15,0,0,0,0,0);
    CHECK(admit(d,h,&v,&f,0)==FVM_UNSUPPORTED);
    return 1;
}


/* EN: Test full-bank overrides, ignore semantics, feedback and loss rollback.
 * RU: Проверить переопределение банка, ignoresampler, feedback и откат потери. */
static int states(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f;
    FVM_GraphicsSamplerState state,actual,saved;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output,previous;
    FVM_GraphicsHandle tex,got,cube,empty={NULL,0};
    unsigned int reads,helpers;
    const unsigned char color[]={64,128,255,255};
    memset(&input,0,sizeof(input));
    memset(&output,0,sizeof(output));
    input.struct_size=sizeof(input);
    output.struct_size=sizeof(output);
    CHECK(fvm_graphics_texture_create(d,1,1,1,0,&tex)==FVM_OK);
    CHECK(fvm_graphics_texture_upload(d,tex,0,0,color,4)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,15,tex)==FVM_OK);
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    CHECK(fvm_graphics_sampler_init(&actual)==FVM_OK);
    state.filter=FVM_GRAPHICS_TEXTURE_LINEAR;
    state.mip=FVM_GRAPHICS_MIP_LINEAR;
    CHECK(fvm_graphics_program_set_sampler_state(d,15,&state)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    pair(&v,&f,2,15);
    f.data[7+16+6]=4; /* ignoresampler / Игнорировать состояние. */
    CHECK(admit(d,h,&v,&f,FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE)==FVM_OK);
    CHECK(fvm_graphics_program_bind(d,h)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state2(d,15,&actual)==FVM_OK && actual.mip==state.mip);
    saved=actual;
    CHECK(fvm_graphics_program_get_sampler_state(d,15,&actual)==FVM_INVALID_ARGUMENT &&
        !memcmp(&saved,&actual,sizeof(actual)));
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK && reads==24 && helpers==2);
    CHECK(fvm_graphics_program_preflight_textures(d,h,&tex.token,1,&reads,&helpers,NULL)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_run_bound(d,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output)==FVM_OK);
    previous=output;
    CHECK(fvm_graphics_texture_create(d,1,1,FVM_GRAPHICS_TEXTURE_CUBE,0,&cube)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,15,cube)==FVM_OK);
    CHECK(fvm_graphics_program_run_bound(d,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output)==FVM_INVALID_ARGUMENT &&
        !memcmp(&previous,&output,sizeof(output)));
    CHECK(fvm_graphics_texture_dispose(d,cube)==FVM_OK);
    CHECK(fvm_graphics_texture_bind2(d,15,tex)==FVM_OK);
    /* EN: Bound reupload publishes static state; ignored upload preserves it.
     * RU: Перезагрузка привязанной программы публикует статику; ignore сохраняет. */
    pair(&v,&f,2,15);
    CHECK(admit(d,h,&v,&f,0)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state2(d,15,&actual)==FVM_OK &&
        actual.mip==FVM_GRAPHICS_MIP_NONE && actual.filter==FVM_GRAPHICS_TEXTURE_NEAREST);
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    f.data[7+16+6]=4;
    CHECK(admit(d,h,&v,&f,FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state2(d,15,&actual)==FVM_OK && actual.mip==FVM_GRAPHICS_MIP_LINEAR);
    saved=actual;
    state.mip=(FVM_GraphicsMipFilter)99;
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_program_get_sampler_state2(d,15,&actual)==FVM_OK && !memcmp(&saved,&actual,sizeof(actual)));
    CHECK(fvm_graphics_texture_bind2(d,15,empty)==FVM_OK);
    CHECK(fvm_graphics_program_run_bound(d,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output)==FVM_NOT_FOUND &&
        !memcmp(&previous,&output,sizeof(output)));
    CHECK(fvm_graphics_texture_bind2(d,8,tex)==FVM_OK && fvm_graphics_texture_bind2(d,15,tex)==FVM_OK);
    CHECK(fvm_graphics_texture_dispose(d,tex)==FVM_OK);
    CHECK(fvm_graphics_texture_get_bound2(d,8,&got)==FVM_NOT_FOUND &&
        fvm_graphics_texture_get_bound2(d,15,&got)==FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_bind2(d,15,tex)==FVM_INVALID_ARGUMENT);
    return 1;
}


/* EN: Sample all 16 textures in a real indexed draw; export equivalent shaders.
 * RU: Выбрать все 16 текстур при индексном draw; выдать эквивалентные шейдеры. */
static int draw(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,
    const FVM_GraphicsHandle *textures,int argc,char **argv)
{
    const unsigned long words[]={0xbf800000UL,0xbf800000UL,0,0x3f800000UL,
        0x40400000UL,0xbf800000UL,0,0x3f800000UL,0xbf800000UL,0x40400000UL,0,0x3f800000UL};
    const unsigned char indices[]={0,0,1,0,2,0};
    const unsigned char expected[]={136,136,16,255};
    const float constants[]={0.5f,0.5f,0,0};
    unsigned char wire[48],pixels[64],before[4],after[4];
    FVM_GraphicsHandle vb,ib;
    FVM_RasterColor black={0,0,0,0};
    Movie v,f;
    unsigned int i,b,reads,helpers;
    pair(&v,&f,2,0);
    begin(&f,1);
    f.data[1]=2;
    emit_tex(&f,2,0,15,uv,0,0,0,0,0,0);
    for (i=1;i<16;++i)
    {
        emit_tex(&f,2,1,15,uv,i,0,0,0,0,0);
        emit(&f,1,2,0,15,acc,tmp);
    }
    emit(&f,0,3,0,15,acc,zero);
    CHECK(admit(d,h,&v,&f,0)==FVM_OK && fvm_graphics_program_bind(d,h)==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(fvm_graphics_texture_bind2(d,i,textures[i])==FVM_OK);
    }
    CHECK(fvm_graphics_program_preflight_textures(d,h,NULL,0,&reads,&helpers,NULL)==FVM_OK && reads==16 && helpers==0);
    CHECK(fvm_graphics_program_set_constants(d,FVM_GRAPHICS_SHADER_VERTEX,0,1,constants,4)==FVM_OK);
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
    CHECK(fvm_graphics_device_clear(d,black)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_OK);
    CHECK(fvm_graphics_device_present(d)==FVM_OK);
    CHECK(fvm_graphics_device_readback(d,pixels,sizeof(pixels))==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(!memcmp(pixels+i*4,expected,4));
    }
    CHECK(fvm_graphics_device_set_render_texture(d,textures[15],0,0)==FVM_OK);
    CHECK(fvm_graphics_device_copy_render_target(d,before,1,1,4,4,0)==FVM_OK);
    CHECK(fvm_graphics_device_draw_triangles(d,ib,0,1)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_copy_render_target(d,after,1,1,4,4,0)==FVM_OK && !memcmp(before,after,4));
    CHECK(fvm_graphics_device_set_render_back(d)==FVM_OK);
    for (i=0;argc==5 && i<4;++i)
    {
        char source[16384];
        size_t bytes;
        FILE *file;
        CHECK(fvm_graphics_program_glsl(d,h,(i%2)?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,
            i>=2?FVM_GRAPHICS_ESSL_100:FVM_GRAPHICS_GLSL_120,source,sizeof(source),&bytes)==FVM_OK);
        if (i%2)
        {
            CHECK(strstr(source,"fvm_fs8") && strstr(source,"fvm_fs15"));
        }
        file=fopen(argv[i+1],"wb");
        CHECK(file && fwrite(source,1,bytes-1,file)==bytes-1);
        CHECK(fclose(file)==0);
    }
    return 1;
}


/* EN: Verify both banks reset with context loss; high slots remain unavailable
 * on constrained devices, including after restoration.
 * RU: Оба банка сбрасываются при потере; высокие слоты недоступны на constrained
 * и после восстановления. */
static int lifecycle(FVM_GraphicsDevice *d)
{
    FVM_GraphicsSamplerState state,saved;
    FVM_GraphicsHandle got,empty={NULL,0};
    unsigned int i;
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK);
    CHECK(fvm_graphics_program_set_sampler_state2(d,0,&state)==FVM_OK);
    CHECK(fvm_graphics_program_set_sampler_state2(d,15,&state)==FVM_OK);
    saved=state;
    CHECK(fvm_graphics_device_lose(d)==FVM_OK);
    CHECK(fvm_graphics_program_get_sampler_state2(d,15,&state)==FVM_ERROR && !memcmp(&saved,&state,sizeof(state)));
    CHECK(fvm_graphics_texture_get_bound2(d,15,&got)==FVM_ERROR);
    CHECK(fvm_graphics_device_restore(d)==FVM_OK);
    for (i=0;i<16;++i)
    {
        CHECK(fvm_graphics_texture_get_bound2(d,i,&got)==FVM_NOT_FOUND);
        CHECK(fvm_graphics_program_get_sampler_state2(d,i,&state)==FVM_OK &&
            state.address_u==FVM_GRAPHICS_TEXTURE_REPEAT && state.address_v==FVM_GRAPHICS_TEXTURE_REPEAT &&
            state.filter==FVM_GRAPHICS_TEXTURE_NEAREST && state.mip==FVM_GRAPHICS_MIP_NONE);
    }
    d->constrained_profile=1;
    CHECK(fvm_graphics_texture_bind2(d,8,empty)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_get_bound2(d,15,&got)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_set_sampler_state2(d,8,&state)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_program_get_sampler_state2(d,15,&state)==FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_bind2(d,7,empty)==FVM_OK);
    return 1;
}


/* EN: Run version, state, draw and lifecycle probes on the CPU reference.
 * RU: Выполнить проверки версий, состояния, draw и жизненного цикла на CPU. */
static int test(int argc,char **argv)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d=NULL;
    FVM_GraphicsHandle h,textures[16];
    CHECK(FVM_GRAPHICS_TEXTURE_SLOTS==8 && FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS==16);
    CHECK(fvm_graphics_device_config_init(&config)==FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d)==FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h)==FVM_OK);
    CHECK(matrix(d,h,textures) && states(d,h) && draw(d,h,textures,argc,argv) && lifecycle(d));
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 34 sampler version pairs, all 16 slots drawn, effective state, feedback, restore");
    return 1;
}


/* EN: Optionally export four shader texts for independent Mesa execution.
 * RU: По желанию вывести четыре текста шейдеров для независимой Mesa. */
int main(int argc,char **argv)
{
    return (argc==1 || argc==5) && test(argc,argv) ? EXIT_SUCCESS : EXIT_FAILURE;
}
