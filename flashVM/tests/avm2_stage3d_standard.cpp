/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original mixed-domain SWF25 Standard and AGAL2 regression.
 * RU: Авторская проверка Standard и AGAL2 SWF25 в смешанных доменах.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include <cstdio>
#include "../src/avm2/loader.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/value_vector_root_scope.hpp"
#include "../src/capi/graphics_device_internal.h"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "flashvm/stage3d_renderer.h"
#include "flashvm/graphics_texture_half.h"
#include "flashvm/graphics_depth.h"
#include "../src/standard/bitmap_state.hpp"
#include "../src/avm2/vector_value.hpp"
#include "graphics_tex_wire_fixture.h"
#undef CHECK
#define CHECK(x) do { if(!(x)) { std::fprintf(stderr,"standard:%d: %s\n",__LINE__,#x); return false; } } while(0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;


/* EN: Source-built ABC slots, ordered exactly like film's method names.
 * RU: Слоты ABC из исходников в порядке имён методов film. */
enum Method
{
    Create=1, /* Program factory / Фабрика программ. */
    Upload,   /* Program bytes / Байты программы. */
    Bind,     /* Program selection / Выбор программы. */
    Request,  /* Profile selection / Выбор профиля. */
    Constants, /* Constant vector / Вектор констант. */
    Texture,  /* 2D factory / Фабрика 2D. */
    Attach,   /* Texture binding / Привязка текстуры. */
    Sampler,  /* Sampler state / Состояние сэмплера. */
    Dispose,  /* Resource release / Удаление ресурса. */
    Cube,     /* Cube factory / Фабрика куба. */
    Bytes2D,  /* Float upload / Загрузка float. */
    BytesCube, /* Cube upload / Загрузка куба. */
    Bitmap,   /* Bitmap upload / Загрузка растра. */
    Target,   /* Target selection / Выбор цели. */
    Clear,    /* Clear color / Очистка цвета. */
    Back,     /* Restore backbuffer / Вернуть буфер. */
    Configure, /* Configure surface / Настройка поверхности. */
    Vertex,    /* Vertex buffer / Вершины. */
    Index,     /* Index buffer / Индексы. */
    Fill,      /* Vector upload / Загрузка вектора. */
    Attribute, /* Vertex binding / Привязка атрибута. */
    Draw,      /* Triangle draw / Рисование треугольника. */
    Output,   /* Select color slot / Цветовой выход. */
    Masked,   /* Clear selected planes / Очистка отдельных плоскостей. */
    Capture,  /* Bitmap readback / Чтение в растр. */
    Rectangle, /* Non-power-of-two target / Нестепенная цель. */
    Format,   /* Format read / Чтение формата. */
    Has,      /* Own-property check / Свойство. */
    In,       /* Membership / Наличие. */
    Write,    /* Read-only check / Запрет записи. */
    End       /* Count / Число слотов. */
};


/* EN: Emit public ABC closures. First argument is the receiver, followed by
 * the declared call arguments. Each movie keeps its own SWF version.
 * RU: Построить открытые замыкания ABC. Сначала передаётся получатель,
 * затем аргументы вызова. У каждого фильма своя версия SWF. */
avm2_test::Bytes film(unsigned char version)
{
    const char *names[]={"createProgram","upload","setProgram","requestContext3D",
        "setProgramConstantsFromVector","createTexture","setTextureAt","setSamplerStateAt","dispose",
        "createCubeTexture","uploadFromByteArray","uploadFromByteArray","uploadFromBitmapData",
        "setRenderToTexture","clear","setRenderToBackBuffer","configureBackBuffer",
        "createVertexBuffer","createIndexBuffer","uploadFromVector","setVertexBufferAt","drawTriangles",
        "setRenderToTexture","clear","drawToBitmapData","createRectangleTexture","RGBA_HALF_FLOAT","hasOwnProperty","in","write",
        "create","uploadPair","bind","request","constants","makeTexture","attach","sampler","release",
        "makeCube","bytes2d","bytesCube","bitmap","target","clearTarget","back",
        "configure","vertex","index","fill","attribute","draw","selectOutput","masked","capture","makeRectangle","readFormat","hasFormat",
        "inFormat","writeFormat","flash.display3D","Context3DTextureFormat"};
    const unsigned char counts[]={0,1,3,2,3,4,5,3,5,1,4,4,5,3,5,5,1,5,3,2,4,5,2,6,8,2,5,0,0,0,0};
    const unsigned char klass=2*End;
    const unsigned char prefix[]={16,0,46,0,0,0,0,klass+1};
    avm2_test::Bytes abc(prefix,prefix+sizeof(prefix));
    for(unsigned int i=0;i<sizeof(names)/sizeof(*names);++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[]={3,0x16,0,0x16,klass-1,0,klass+1};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for(unsigned char i=1;i<=klass;++i)
    {
        const unsigned char name[]={7,static_cast<unsigned char>(i==klass?2:1),i};
        abc.insert(abc.end(),name,name+sizeof(name));
    }
    abc.push_back(End);
    for(size_t i=0;i<End;++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[]={0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    avm2_test::Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for(unsigned char i=1;i<End;++i)
    {
        const unsigned char trait[]={static_cast<unsigned char>(End-1+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char closure[]={0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),closure,closure+sizeof(closure));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char read[]={0x60,klass,0x66,Format,0x48};
    const unsigned char has[]={0x60,klass,0x2c,Format,0x46,Has,1,0x48};
    const unsigned char in[]={0x2c,Format,0x60,klass,0xb4,0x48};
    const unsigned char write[]={0x60,klass,0x2c,Format,0x61,Format,0x47};
    for(unsigned char i=1;i<Format;++i)
    {
        avm2_test::Bytes code;
        for(unsigned char j=1;j<=counts[i];++j)
        {
            code.push_back(0x62);
            code.push_back(j);
        }
        const bool returns=i==Create || i==Texture || i==Rectangle || i==Cube || i==Vertex || i==Index;
        code.push_back(returns?0x46:0x4f);
        code.push_back(i);
        code.push_back(counts[i]-1);
        code.push_back(returns?0x48:0x47);
        body(abc,i,counts[i],counts[i]+1,1,1,&code[0],code.size());
    }
    body(abc,Format,1,1,1,1,read,sizeof(read));
    body(abc,Has,2,1,1,1,has,sizeof(has));
    body(abc,In,2,1,1,1,in,sizeof(in));
    body(abc,Write,2,1,1,1,write,sizeof(write));
    return movie(abc,0,false,version);
}


/* [GC:] EN: Invoke a rooted guest closure in its declaring plan.
 * RU: Вызвать удерживаемое замыкание в его собственном плане. */
FVM_Result call(FVM_Object *clip,Method method,size_t count,const FVM_Value *args,FVM_Value &out)
{
    FVM_AVM2Movie *p=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if(!p||p->entries.size()!=1||p->entries[0].state.values.size()!=End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,p->entries[0].state.values[method].object,receiver,
        count,args,1024*1024,0,work,out);
}


/* EN: Guest failure must be an exception, cleared before next operation.
 * RU: Отказ гостя — исключение, очищаемое перед следующей операцией. */
bool fault(FVM_Context *context,FVM_Result result)
{
    FVM_Value error;
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(context,&error)==FVM_OK);
    return fvm_exception_clear(context)==FVM_OK;
}


/* [GC:] EN: Copy original wire recipe into a rooted byte array.
 * RU: Копировать авторские байты в удерживаемый ByteArray. */
bool set_wire(FVM_Context *context,const FVM_Value &value,const Movie &source)
{
    ByteArray *bytes=byte_array(context,value);
    CHECK(bytes);
    bytes->data.resize(source.size);
    for(size_t i=0;i<source.size;++i)
    {
        bytes->data[i]=source.data[i];
    }
    return true;
}


/* [GC:] EN: Bind the last slot, collect with only the Context3D edge,
 * verify the native weak binding, then dispose through ABC.
 * RU: Привязать последний слот, собрать мусор с единственной связью
 * Context3D, проверить слабую привязку и удалить через ABC. */
bool slots(FVM_Object *modern,FVM_Object *old,FVM_Object *handle)
{
    FVM_Context *context=handle->owner;
    FVM_Value args[5],out;
    args[0]=object(handle);
    args[1]=number(15);
    fvm_value_string(&args[2],"repeat");
    fvm_value_string(&args[3],"nearest");
    fvm_value_string(&args[4],"mipnone");
    CHECK(fault(context,call(old,Sampler,5,args,out)) && call(modern,Sampler,5,args,out)==FVM_OK);
    args[1]=number(16);
    CHECK(fault(context,call(modern,Sampler,5,args,out)));
    FVM_GraphicsSamplerState state;
    CHECK(fvm_graphics_sampler_init(&state)==FVM_OK &&
        fvm_graphics_program_get_sampler_state2(context3d_live(*handle),15,&state)==FVM_OK &&
        state.address_u==FVM_GRAPHICS_TEXTURE_REPEAT);
    args[1]=number(2);
    args[2]=number(2);
    fvm_value_string(&args[3],"bgra");
    fvm_value_boolean(&args[4],false);
    FVM_Value texture;
    CHECK(call(modern,Texture,5,args,texture)==FVM_OK && texture.type==FVM_VALUE_OBJECT);
    {
        FVM_ObjectRootScope root(context,texture.object);
        args[1]=number(15);
        args[2]=texture;
        CHECK(fault(context,call(old,Attach,3,args,out)) && call(modern,Attach,3,args,out)==FVM_OK);
        args[1]=number(16);
        CHECK(fault(context,call(modern,Attach,3,args,out)));
    }
    FVM_GraphicsHandle token;
    CHECK(fvm_gc_collect(context,0)==FVM_OK && load_object(handle,ContextTextureFirst+15)==texture.object &&
        !load_object(handle,ContextRenderTarget) &&
        fvm_graphics_texture_get_bound2(context3d_live(*handle),15,&token)==FVM_OK && token.token);
    CHECK(call(modern,Dispose,1,&texture,out)==FVM_OK && !load_object(handle,ContextTextureFirst+15));
    return true;
}


/* [GC:] EN: A long AGAL2 pair reads the final constants of both stages.
 * Compare baseline and legacy callers against Standard on the same VM.
 * RU: Длинная пара AGAL2 читает последние константы обеих стадий.
 * Сравнить baseline и старый API со Standard внутри одной VM. */
bool programs(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,bool standard)
{
    FVM_Context *context=handle->owner;
    FVM_Value args[4],out,program,vertex_bytes,fragment_bytes,vec;
    args[0]=object(handle);
    CHECK(call(modern,Create,1,args,program)==FVM_OK && program.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope program_root(context,program.object);
    CHECK(new_byte_array(context,0,vertex_bytes)==FVM_OK);
    FVM_ObjectRootScope vertex_root(context,vertex_bytes.object);
    CHECK(new_byte_array(context,0,fragment_bytes)==FVM_OK);
    FVM_ObjectRootScope fragment_root(context,fragment_bytes.object);
    const Operand vc={AGAL_CONSTANT,249,IDENTITY},fc={AGAL_CONSTANT,63,IDENTITY},unused={0,0,0};
    Movie vertex,fragment;
    begin(&vertex,0);
    begin(&fragment,1);
    vertex.data[1]=fragment.data[1]=2;
    emit(&vertex,AGAL_MOV,AGAL_OUTPUT,0,15,vc,unused);
    emit(&fragment,AGAL_MOV,AGAL_OUTPUT,0,15,fc,unused);
    CHECK(set_wire(context,vertex_bytes,vertex) && set_wire(context,fragment_bytes,fragment));
    args[0]=program;
    args[1]=vertex_bytes;
    args[2]=fragment_bytes;
    CHECK(fault(context,call(old,Upload,3,args,out)));
    if(!standard)
    {
        return fault(context,call(modern,Upload,3,args,out));
    }
    CHECK(call(modern,Upload,3,args,out)==FVM_OK);
    begin(&fragment,1);
    fragment.data[1]=2;
    for(unsigned int i=1;i<AGAL2_MAX_INSTRUCTIONS;++i)
    {
        emit(&fragment,AGAL_MOV,AGAL_TEMP,25,15,fc,unused);
    }
    emit(&fragment,AGAL_MOV,AGAL_OUTPUT,0,15,fc,unused);
    CHECK(set_wire(context,fragment_bytes,fragment) && call(modern,Upload,3,args,out)==FVM_OK);
    emit(&fragment,AGAL_MOV,AGAL_TEMP,25,15,fc,unused);
    CHECK(set_wire(context,fragment_bytes,fragment) && fault(context,call(modern,Upload,3,args,out)));
    args[0]=object(handle);
    args[1]=program;
    CHECK(fault(context,call(old,Bind,2,args,out)) && call(modern,Bind,2,args,out)==FVM_OK);
    CHECK(new_vector(context,VectorNumberType,4,false,vec)==FVM_OK);
    FVM_ObjectRootScope values(context,vec.object);
    args[3]=vec;
    FVM_GraphicsShaderInputs2 inputs={};
    FVM_GraphicsShaderOutputs2 outputs;
    inputs.struct_size=sizeof(inputs);
    outputs.struct_size=sizeof(outputs);
    for(unsigned int stage=0;stage<2;++stage)
    {
        for(unsigned int lane=0;lane<4;++lane)
        {
            vector_value(context,vec)->elements.set(lane, number(lane+1+stage));
        }
        fvm_value_string(&args[1],stage?"fragment":"vertex");
        args[2]=number(stage?63:249);
        CHECK(fault(context,call(old,Constants,4,args,out)) && call(modern,Constants,4,args,out)==FVM_OK);
        args[2]=number(stage?64:250);
        CHECK(fault(context,call(modern,Constants,4,args,out)));
        CHECK(fvm_graphics_program_run_bound2(context3d_live(*handle),
            stage?FVM_GRAPHICS_SHADER_FRAGMENT:FVM_GRAPHICS_SHADER_VERTEX,&inputs,&outputs)==FVM_OK &&
            outputs.output[0]==1+stage && outputs.output[3]==4+stage);
    }
    return true;
}


#include "avm2_stage3d_standard_draw.inc"
#include "avm2_stage3d_standard_half.inc"
#include "avm2_stage3d_standard_mrt.inc"
#include "avm2_stage3d_standard_gles.inc"
#include "avm2_stage3d_preserve.inc"
#include "avm2_stage3d_standard_constrained.inc"


/* [GC:] EN: Exercise both domain orders, host opt-in and device loss.
 * RU: Проверить оба порядка доменов, включение хостом и потерю устройства. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile profile)
{
    const avm2_test::Bytes main=film(modern_root?recent:24),sub=film(modern_root?24:recent);
    FVM_Object *root=0,*child=0,*stage=0;
    CHECK(fvm_context_set_avm2_api_profile(context,profile)==FVM_OK &&
        fvm_load_memory(context,&main[0],main.size())==FVM_OK && fvm_standard_install(context)==FVM_OK &&
        fvm_swf_root(context,&root)==FVM_OK && fvm_movieclip_advance(context,root,1)==FVM_OK &&
        fvm_movieclip_load_swf(context,&sub[0],sub.size(),"standard",&child)==FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1)==FVM_OK);
    FVM_Value planes;
    CHECK(main_stage(context,true,stage)==FVM_OK && read_stage3ds(*stage,0,planes)==FVM_OK);
    FVM_Object *plane=load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    FVM_Object *handle=load_object(plane,PlaneContext);
    CHECK(handle);
    FVM_Object *modern=modern_root?root:child,*old=modern_root?child:root;
    const unsigned long budget=96UL*1024UL*1024UL;
    CHECK(fvm_stage3d_configure_standard_reference(context,budget-1)==FVM_INVALID_ARGUMENT &&
        fvm_stage3d_configure_standard_reference(context,budget)==FVM_OK &&
        fvm_stage3d_configure_standard_reference(context,129UL*1024UL*1024UL)==FVM_INVALID_ARGUMENT);
    CHECK(programs(modern,old,handle,false) && format_gate(old,false) &&
        format_gate(modern,recent>=25 && profile!=FVM_AVM2_API_FP13) && no_half(modern,handle));
    FVM_ObjectRootScope baseline(context,handle);
    FVM_Value args[3],out;
    args[0]=object(plane);
    fvm_value_string(&args[1],"software");
    fvm_value_string(&args[2],"standard");
    CHECK(fault(context,call(old,Request,3,args,out)));
    if(recent<25 || profile==FVM_AVM2_API_FP13)
    {
        return fault(context,call(modern,Request,3,args,out));
    }
    CHECK(call(modern,Request,3,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        !context3d_live(*handle));
    handle=load_object(plane,PlaneContext);
    FVM_ObjectRootScope held(context,handle);
    CHECK(handle && context3d_live_lease(*handle)->standard && programs(modern,old,handle,true) &&
        slots(modern,old,handle) && no_half(old,handle) &&
        half_texture(modern,old,handle,false) && half_texture(modern,old,handle,true));
    const avm2_test::Bytes legacy=film(25);
    FVM_Object *previous=0;
    CHECK(fvm_movieclip_load_swf(context,&legacy[0],legacy.size(),"previous",&previous)==FVM_OK);
    FVM_ObjectRootScope retained(context,previous);
    CHECK(fvm_movieclip_advance(context,previous,1)==FVM_OK);
    const bool relaxed=recent>=26 && profile!=FVM_AVM2_API_FP14;
    for(unsigned int samples=1;samples<=8;samples*=2)
    {
        CHECK(multiple_targets(modern,old,handle,samples));
        CHECK(preserve_targets(modern,previous,old,handle,samples,relaxed));
    }
    CHECK(fvm_stage3d_lose(context,0)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK &&
        !context3d_live(*handle) && !load_object(handle,ContextRenderTarget) &&
        !handle->indexed[ContextRelaxedTarget].boolean);
    handle=load_object(plane,PlaneContext);
    CHECK(handle && !handle->indexed[ContextRelaxedTarget].boolean &&
        !context3d_live(*handle)->target.depth && context3d_live_lease(*handle)->standard);
    const bool limited=recent>=27 && (profile==FVM_AVM2_API_AUTO || profile>=FVM_AVM2_API_FP16);
    if(limited)
    {
        CHECK(constrained_guest(modern,previous,plane,handle));
        handle=load_object(plane,PlaneContext);
    }
    if (recent == 25 && profile == FVM_AVM2_API_AUTO)
    {
        CHECK(diagnostic_standard(modern, old, plane));
        handle = load_object(plane, PlaneContext);
    }
    CHECK(fvm_stage3d_configure_standard_reference(context,0)==FVM_OK && context3d_live(*handle));
    return true;
}
}


/* EN: Check both execution engines and API ceilings without JIT fallback.
 * RU: Проверить оба движка и потолки API без отката из JIT. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if(fvm_config_init(&config)!=FVM_OK)
    {
        return 1;
    }
    config.memory_limit_bytes=128UL*1024UL*1024UL;
    if(fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const FVM_AVM2ApiProfile profiles[]={FVM_AVM2_API_AUTO,FVM_AVM2_API_FP13,FVM_AVM2_API_FP14,FVM_AVM2_API_FP15,FVM_AVM2_API_FP16};
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for(unsigned char v=24;v<=27;++v)
    {
        for(size_t p=0;p<sizeof(profiles)/sizeof(*profiles);++p)
        {
            for(size_t m=0;m<sizeof(modes)/sizeof(*modes);++m)
            {
                for(unsigned int order=0;order<2;++order)
                {
                    FVM_Context *context=0;
                    FVM_ExecutionStats stats;
                    stats.struct_size=sizeof(stats);
                    const bool pass=fvm_context_create(runtime,&context)==FVM_OK &&
                        fvm_execution_set_mode(context,modes[m],0)==FVM_OK && fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
                        run(context,v,order!=0,profiles[p]) && fvm_gc_collect(context,0)==FVM_OK &&
                        fvm_execution_get_stats(context,&stats)==FVM_OK && (modes[m]==FVM_EXECUTION_JIT && fvm_jit_available()?
                            stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries);
                    std::printf("Standard SWF%u profile=%d mode=%d modernRoot=%u %s\n",v,profiles[p],modes[m],order,pass?"PASS":"FAIL");
                    ok=ok&&pass;
                    fvm_context_destroy(context);
                }
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
