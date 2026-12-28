/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original mixed-domain sampler API and AGAL ignore regression.
 * RU: Авторская проверка API семплера и AGAL ignore в смешанных доменах.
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
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "graphics_tex_wire_fixture.h"
#undef CHECK
#define CHECK(x) do { if(!(x)) { std::fprintf(stderr,"sampler:%d: %s\n",__LINE__,#x); return false; } } while(0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
enum Method { Resolve=1, Has, In, Sampler, Short, Bound, Length, InvokeBound,
    ReadClamp, ReadMixed, ReadLinear, ReadMip, Create, Upload, Bind, End };


/* EN: Author actual ABC closures; caller plan determines upload admission.
 * RU: Настоящие замыкания ABC; допуск по плану вызывающего. */
avm2_test::Bytes film(unsigned char version)
{
    const char *names[]={"flash.utils","getDefinitionByName","hasOwnProperty","setSamplerStateAt",
        "length","CLAMP","CLAMP_U_REPEAT_V","LINEAR","MIPLINEAR","createProgram","upload","setProgram",
        "resolve","has","inMember","sampler","shortCall","bound","lengthOf","invokeBound",
        "readClamp","readMixed","readLinear","readMip","create","uploadPair","bind"};
    const unsigned char prefix[]={16,0,46,0,0,0,0,28};
    avm2_test::Bytes abc(prefix,prefix+sizeof(prefix));
    for(size_t i=0;i<sizeof(names)/sizeof(*names);++i) string(abc,names[i]);
    const unsigned char ns[]={3,0x16,0,0x16,1,0,28};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for(unsigned char i=1;i<=27;++i)
    {
        const unsigned char name[]={7,static_cast<unsigned char>(i==2?2:1),i};
        abc.insert(abc.end(),name,name+sizeof(name));
    }
    abc.push_back(End);
    const unsigned char counts[]={0,1,2,2,5,4,1,1,5,1,1,1,1,1,3,2};
    for(size_t i=0;i<End;++i)
    {
        abc.push_back(counts[i]);abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[]={0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    avm2_test::Bytes init;
    init.push_back(0xd0);init.push_back(0x30);
    for(unsigned char i=1;i<End;++i)
    {
        const unsigned char trait[]={static_cast<unsigned char>(12+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char code[]={0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char resolve[]={0x5d,2,0xd1,0x46,2,1,0x48};
    const unsigned char has[]={0xd1,0xd2,0x46,3,1,0x48};
    const unsigned char in[]={0xd2,0xd1,0xb4,0x48};
    const unsigned char sampler[]={0xd1,0xd2,0xd3,0x62,4,0x62,5,0x4f,4,4,0x47};
    const unsigned char short_call[]={0xd1,0xd2,0xd3,0x62,4,0x4f,4,3,0x47};
    const unsigned char bound[]={0xd1,0x66,4,0x48};
    const unsigned char length[]={0xd1,0x66,5,0x48};
    const unsigned char invoke[]={0xd1,0x20,0xd2,0xd3,0x62,4,0x62,5,0x41,4,0x48};
    const unsigned char clamp[]={0xd1,0x66,6,0x48};
    const unsigned char mixed[]={0xd1,0x66,7,0x48};
    const unsigned char linear[]={0xd1,0x66,8,0x48};
    const unsigned char mip[]={0xd1,0x66,9,0x48};
    const unsigned char create[]={0xd1,0x46,10,0,0x48};
    const unsigned char upload[]={0xd1,0xd2,0xd3,0x4f,11,2,0x47};
    const unsigned char bind[]={0xd1,0xd2,0x4f,12,1,0x47};
    const unsigned char *code[]={resolve,has,in,sampler,short_call,bound,length,invoke,clamp,mixed,linear,mip,create,upload,bind};
    const size_t sizes[]={sizeof(resolve),sizeof(has),sizeof(in),sizeof(sampler),sizeof(short_call),sizeof(bound),
        sizeof(length),sizeof(invoke),sizeof(clamp),sizeof(mixed),sizeof(linear),sizeof(mip),sizeof(create),sizeof(upload),sizeof(bind)};
    for(unsigned char i=1;i<End;++i) body(abc,i,6,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    return movie(abc,0,false,version);
}


/* [GC:] EN: Invoke a rooted guest closure in its declaring plan.
 * RU: Вызвать удерживаемое замыкание в его собственном плане. */
FVM_Result call(FVM_Object *clip,Method method,size_t count,const FVM_Value *args,FVM_Value &out)
{
    FVM_AVM2Movie *p=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if(!p||p->entries.size()!=1||p->entries[0].state.values.size()!=End) return FVM_ERROR;
    FVM_Value receiver;fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,p->entries[0].state.values[method].object,receiver,
        count,args,1024*1024,0,work,out);
}


/* EN: Guest failure must be an exception, cleared before next operation.
 * RU: Отказ гостя — исключение, очищаемое перед следующей операцией. */
bool fault(FVM_Context *context,FVM_Result result,int expected=-1)
{
    if(expected<0 && (result==FVM_NOT_FOUND || result==FVM_UNSUPPORTED)) return true;
    FVM_Value error,id;
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(context,&error)==FVM_OK);
    if(expected>=0) CHECK(fvm_object_get(context,error.object,"errorID",&id)==FVM_OK &&
        id.type==FVM_VALUE_NUMBER && id.number==expected);
    return fvm_exception_clear(context)==FVM_OK;
}


/* [GC:] EN: Copy original wire recipe into a rooted byte array.
 * RU: Копировать авторские байты в удерживаемый ByteArray. */
bool set_wire(FVM_Context *context,const FVM_Value &value,const Movie &source)
{
    ByteArray *bytes=byte_array(context,value);
    CHECK(bytes);
    bytes->data.resize(source.size);
    for(size_t i=0;i<source.size;++i) bytes->data[i]=source.data[i];
    return true;
}



/* [GC:] EN: Reflection uses the caller's movie even for a borrowed class.
 * RU: Рефлексия использует фильм вызывающего даже для заимствованного класса. */
bool reflection(FVM_Object *modern,FVM_Object *old,bool allowed,bool mixed)
{
    FVM_Context *context=modern->owner;
    const char *classes[]={"flash.display3D::Context3DWrapMode",
        "flash.display3D::Context3DTextureFilter","flash.display3D::Context3DMipFilter"};
    const Method getters[]={ReadClamp,ReadLinear,ReadMip};
    const char *keys[]={"CLAMP","LINEAR","MIPLINEAR"};
    const char *strings[]={"clamp","linear","miplinear"};
    for(size_t i=0;i<3;++i)
    {
        FVM_Value name,klass,out,args[2];
        fvm_value_string(&name,classes[i]);
        CHECK(fault(context,call(old,Resolve,1,&name,out)));
        if(!allowed)
        {
            CHECK(fault(context,call(modern,Resolve,1,&name,out)));
            continue;
        }
        CHECK(call(modern,Resolve,1,&name,klass)==FVM_OK && klass.type==FVM_VALUE_OBJECT);
        FVM_ObjectRootScope root(context,klass.object);
        CHECK(call(modern,getters[i],1,&klass,out)==FVM_OK && load_name(out,strings[i]));
        CHECK(fault(context,call(old,getters[i],1,&klass,out)));
        args[0]=klass;fvm_value_string(&args[1],keys[i]);
        CHECK(call(modern,Has,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
        CHECK(call(old,In,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !out.boolean);
        if(i==0)
        {
            fvm_value_string(&args[1],"CLAMP_U_REPEAT_V");
            CHECK(call(modern,Has,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && bool(out.boolean)==mixed);
            if(mixed) CHECK(call(modern,ReadMixed,1,&klass,out)==FVM_OK && load_name(out,"clamp_u_repeat_v"));
            else CHECK(fault(context,call(modern,ReadMixed,1,&klass,out)));
        }
    }
    return true;
}


/* EN: Compare the effective sampler bank without relying on declared state.
 * RU: Сравнить эффективный банк, не полагаясь на состояние программы. */
bool state_is(FVM_GraphicsDevice *device,unsigned int slot,bool u,bool v,bool linear,bool mip)
{
    FVM_GraphicsSamplerState s;fvm_graphics_sampler_init(&s);
    CHECK(fvm_graphics_program_get_sampler_state(device,slot,&s)==FVM_OK);
    CHECK(s.address_u==(u?FVM_GRAPHICS_TEXTURE_REPEAT:FVM_GRAPHICS_TEXTURE_CLAMP) &&
        s.address_v==(v?FVM_GRAPHICS_TEXTURE_REPEAT:FVM_GRAPHICS_TEXTURE_CLAMP) &&
        s.filter==(linear?FVM_GRAPHICS_TEXTURE_LINEAR:FVM_GRAPHICS_TEXTURE_NEAREST) &&
        s.mip==(mip?FVM_GRAPHICS_MIP_LINEAR:FVM_GRAPHICS_MIP_NONE));
    return true;
}


/* [GC:] EN: Check live, borrowed, versioned and malformed calls through ABC.
 * RU: Проверить живые, связанные, версионные и ошибочные вызовы ABC. */
bool dynamic_calls(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,
    FVM_GraphicsDevice *device,bool allowed,bool mixed)
{
    FVM_Context *context=modern->owner;
    FVM_Value args[5],out,bound,member[2];
    args[0]=member[0]=object(handle);
    fvm_value_string(&member[1],"setSamplerStateAt");
    CHECK(call(old,Has,2,member,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !out.boolean);
    CHECK(call(modern,In,2,member,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && bool(out.boolean)==allowed);
    fvm_value_number(&args[1],7);
    fvm_value_string(&args[2],"repeat");fvm_value_string(&args[3],"linear");fvm_value_string(&args[4],"miplinear");
    CHECK(fault(context,call(old,Sampler,5,args,out)));
    CHECK(state_is(device,7,true,true,false,false));
    if(!allowed) return fault(context,call(modern,Sampler,5,args,out));
    CHECK(call(modern,Sampler,5,args,out)==FVM_OK && state_is(device,7,true,true,true,true));
    CHECK(call(modern,Bound,1,args,bound)==FVM_OK && bound.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope bound_root(context,bound.object);
    CHECK(call(modern,Length,1,&bound,out)==FVM_OK && out.type==FVM_VALUE_NUMBER && out.number==4);
    args[0]=bound;fvm_value_string(&args[2],"clamp");
    CHECK(fault(context,call(old,InvokeBound,5,args,out)) && state_is(device,7,true,true,true,true));
    CHECK(call(modern,InvokeBound,5,args,out)==FVM_OK && state_is(device,7,false,false,true,true));
    args[0]=object(handle);fvm_value_string(&args[2],"clamp_u_repeat_v");
    if(mixed) CHECK(call(modern,Sampler,5,args,out)==FVM_OK);
    else CHECK(fault(context,call(modern,Sampler,5,args,out),2004));
    CHECK(state_is(device,7,false,mixed,true,true));
    fvm_value_number(&args[1],8);
    CHECK(fault(context,call(modern,Sampler,5,args,out),2004));
    fvm_value_number(&args[1],7);fvm_value_string(&args[2],"clamp");fvm_value_string(&args[3],"Linear");
    CHECK(fault(context,call(modern,Sampler,5,args,out),2004));
    CHECK(fault(context,call(modern,Short,4,args,out),1063));
    CHECK(state_is(device,7,false,mixed,true,true));
    return true;
}


/* [GC:] EN: Upload and bind real AGAL through old and new guest closures.
 * RU: Загрузить и привязать настоящий AGAL через старые и новые замыкания. */
bool upload(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,FVM_GraphicsDevice *device,bool allowed)
{
    FVM_Context *context=modern->owner;
    FVM_Value args[3],out,program,vertex_bytes,fragment_bytes;
    args[0]=object(handle);
    CHECK(call(modern,Create,1,args,program)==FVM_OK && program.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope program_root(context,program.object);
    CHECK(new_byte_array(context,0,vertex_bytes)==FVM_OK);
    FVM_ObjectRootScope vertex_root(context,vertex_bytes.object);
    CHECK(new_byte_array(context,0,fragment_bytes)==FVM_OK);
    FVM_ObjectRootScope fragment_root(context,fragment_bytes.object);
    const Operand va0={AGAL_ATTRIBUTE,0,IDENTITY},va1={AGAL_ATTRIBUTE,1,IDENTITY};
    const Operand uv={AGAL_VARYING,0,IDENTITY},unused={0,0,0};
    Movie vertex,fragment;
    begin(&vertex,0);emit(&vertex,AGAL_MOV,AGAL_OUTPUT,0,15,va0,unused);
    emit(&vertex,AGAL_MOV,AGAL_VARYING,0,15,va1,unused);
    begin(&fragment,1);emit_tex(&fragment,AGAL_OUTPUT,0,15,uv,7,0,0,0,0,0);
    CHECK(set_wire(context,vertex_bytes,vertex) && set_wire(context,fragment_bytes,fragment));
    args[0]=program;args[1]=vertex_bytes;args[2]=fragment_bytes;
    CHECK(call(old,Upload,3,args,out)==FVM_OK);
    FVM_Value binding[]={object(handle),program};
    CHECK(call(modern,Bind,2,binding,out)==FVM_OK && state_is(device,7,false,false,false,false));
    /* EN/RU: Independent wire bit / Независимый бит wire. */
    fragment.data[fragment.size-2]|=4;
    CHECK(set_wire(context,fragment_bytes,fragment));
    CHECK(fault(context,call(old,Upload,3,args,out)));
    if(!allowed) return fault(context,call(modern,Upload,3,args,out));
    FVM_Value set[]={object(handle),args[0],args[0],args[0],args[0]};
    fvm_value_number(&set[1],7);fvm_value_string(&set[2],"repeat");
    fvm_value_string(&set[3],"linear");fvm_value_string(&set[4],"miplinear");
    CHECK(call(modern,Sampler,5,set,out)==FVM_OK);
    CHECK(call(modern,Upload,3,args,out)==FVM_OK && state_is(device,7,true,true,true,true));
    CHECK(call(old,Bind,2,binding,out)==FVM_OK && state_is(device,7,true,true,true,true));
    return true;
}


bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile profile)
{
    const avm2_test::Bytes main=film(modern_root?recent:18),sub=film(modern_root?18:recent);
    FVM_Object *root=0,*child=0,*stage=0;
    CHECK(fvm_context_set_avm2_api_profile(context,profile)==FVM_OK &&
        fvm_load_memory(context,&main[0],main.size())==FVM_OK && fvm_standard_install(context)==FVM_OK &&
        fvm_swf_root(context,&root)==FVM_OK && fvm_movieclip_advance(context,root,1)==FVM_OK &&
        fvm_movieclip_load_swf(context,&sub[0],sub.size(),"sampler",&child)==FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1)==FVM_OK);
    FVM_Value planes;
    CHECK(main_stage(context,true,stage)==FVM_OK && read_stage3ds(*stage,0,planes)==FVM_OK);
    FVM_Object *plane=load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    FVM_Object *handle=load_object(plane,PlaneContext);
    CHECK(handle);
    FVM_ObjectRootScope context_root(context,handle);
    FVM_GraphicsDevice *device=context3d_live(*handle);
    FVM_Object *modern=modern_root?root:child,*old=modern_root?child:root;
    const bool allowed=recent>=19 && (profile==FVM_AVM2_API_AUTO || profile>=FVM_AVM2_API_FP11_6);
    const bool mixed=recent>=24 && (profile==FVM_AVM2_API_AUTO || profile>=FVM_AVM2_API_FP13);
    CHECK(reflection(modern,old,allowed,mixed) && dynamic_calls(modern,old,handle,device,allowed,mixed) &&
        upload(modern,old,handle,device,allowed));
    CHECK(fvm_stage3d_lose(context,0)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    FVM_Object *replacement=load_object(plane,PlaneContext);
    CHECK(replacement && replacement!=handle && !context3d_live(*handle) &&
        state_is(context3d_live(*replacement),7,true,true,false,false));
    if(allowed)
    {
        FVM_Value args[5],out;
        args[0]=object(handle);fvm_value_number(&args[1],7);
        fvm_value_string(&args[2],"clamp");fvm_value_string(&args[3],"nearest");
        fvm_value_string(&args[4],"mipnone");
        CHECK(fault(context,call(modern,Sampler,5,args,out),0));
        CHECK(state_is(context3d_live(*replacement),7,true,true,false,false));
    }
    return true;
}
}

int main()
{
    FVM_Config config;FVM_Runtime *runtime=0;
    if(fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK) return 1;
    const unsigned char versions[]={18,19,23,24};
    const FVM_AVM2ApiProfile profiles[]={FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_5,FVM_AVM2_API_FP11_6,FVM_AVM2_API_FP12,FVM_AVM2_API_FP13};
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for(size_t v=0;v<sizeof(versions)/sizeof(*versions);++v)
    for(size_t p=0;p<sizeof(profiles)/sizeof(*profiles);++p)
    for(size_t m=0;m<sizeof(modes)/sizeof(*modes);++m)
    for(unsigned int order=0;order<2;++order)
    {
        FVM_Context *context=0;
        FVM_ExecutionStats stats;stats.struct_size=sizeof(stats);
        const bool pass=fvm_context_create(runtime,&context)==FVM_OK &&
            fvm_execution_set_mode(context,modes[m],0)==FVM_OK && fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
            run(context,versions[v],order!=0,profiles[p]) && fvm_gc_collect(context,0)==FVM_OK &&
            fvm_execution_get_stats(context,&stats)==FVM_OK && (modes[m]==FVM_EXECUTION_JIT && fvm_jit_available()?
                stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries);
        std::printf("sampler SWF%u profile=%d mode=%d modernRoot=%u %s\n",versions[v],profiles[p],modes[m],order,pass?"PASS":"FAIL");
        ok=ok&&pass;fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);return ok?0:1;
}
