/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original mixed-domain FP13 AGAL1 wrap admission regression.
 * RU: Авторская проверка допуска AGAL1 wrap FP13 в смешанных доменах.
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
#define CHECK(x) do { if(!(x)) { std::fprintf(stderr,"wrap:%d: %s\n",__LINE__,#x); return false; } } while(0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
enum Method { Create=1, Upload, Bind, End };


/* EN: Author actual ABC closures; caller plan determines upload admission.
 * RU: Настоящие замыкания ABC; допуск по плану вызывающего. */
avm2_test::Bytes film(unsigned char version)
{
    const char *names[]={"createProgram","upload","setProgram","create","uploadPair","bind"};
    const unsigned char prefix[]={16,0,46,0,0,0,0,7};
    avm2_test::Bytes abc(prefix,prefix+sizeof(prefix));
    for(unsigned int i=0;i<6;++i) string(abc,names[i]);
    const unsigned char ns[]={2,0x16,0,0,7};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for(unsigned char i=1;i<=6;++i)
    {
        const unsigned char name[]={7,1,i};abc.insert(abc.end(),name,name+sizeof(name));
    }
    abc.push_back(End);
    const unsigned char counts[]={0,1,3,2};
    for(size_t i=0;i<End;++i)
    {
        abc.push_back(counts[i]);abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[]={0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for(unsigned char i=1;i<End;++i)
    {
        const unsigned char trait[]={static_cast<unsigned char>(3+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    const unsigned char init[]={0xd0,0x30,0xd0,0x40,1,0x6d,1,0xd0,0x40,2,0x6d,2,0xd0,0x40,3,0x6d,3,0x47};
    const unsigned char create[]={0xd1,0x46,1,0,0x48};
    const unsigned char upload[]={0xd1,0xd2,0xd3,0x4f,2,2,0x47};
    const unsigned char bind[]={0xd1,0xd2,0x4f,3,1,0x47};
    body(abc,0,2,1,0,1,init,sizeof(init));
    body(abc,1,2,2,1,1,create,sizeof(create));
    body(abc,2,3,4,1,1,upload,sizeof(upload));
    body(abc,3,2,3,1,1,bind,sizeof(bind));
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
    for(size_t i=0;i<source.size;++i) bytes->data[i]=source.data[i];
    return true;
}


bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile profile)
{
    const avm2_test::Bytes main=film(modern_root?recent:23),sub=film(modern_root?23:recent);
    FVM_Object *root=0,*child=0,*stage=0;
    CHECK(fvm_context_set_avm2_api_profile(context,profile)==FVM_OK &&
        fvm_load_memory(context,&main[0],main.size())==FVM_OK && fvm_standard_install(context)==FVM_OK &&
        fvm_swf_root(context,&root)==FVM_OK && fvm_movieclip_advance(context,root,1)==FVM_OK &&
        fvm_movieclip_load_swf(context,&sub[0],sub.size(),"wrap",&child)==FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1)==FVM_OK);
    FVM_Value planes;
    CHECK(main_stage(context,true,stage)==FVM_OK && read_stage3ds(*stage,0,planes)==FVM_OK);
    FVM_Object *plane=load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    FVM_Object *handle=load_object(plane,PlaneContext);
    CHECK(handle);
    FVM_GraphicsDevice *device=context3d_live(*handle);
    FVM_Object *modern=modern_root?root:child,*old=modern_root?child:root;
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
    begin(&fragment,1);emit_tex(&fragment,AGAL_OUTPUT,0,15,uv,0,0,0,0,0,0);
    CHECK(set_wire(context,vertex_bytes,vertex) && set_wire(context,fragment_bytes,fragment));
    args[0]=program;args[1]=vertex_bytes;args[2]=fragment_bytes;
    CHECK(call(old,Upload,3,args,out)==FVM_OK);
    FVM_Value binding[]={object(handle),program};
    CHECK(call(modern,Bind,2,binding,out)==FVM_OK);
    FVM_GraphicsHandle token;
    CHECK(fvm_graphics_program_get_bound(device,&token)==FVM_OK);
    const bool allowed=recent>=24 && profile!=FVM_AVM2_API_FP12;
    FVM_GraphicsSamplerState sampler;
    unsigned int faces;
    CHECK(fvm_graphics_sampler_init(&sampler)==FVM_OK);
    for(unsigned int wrap=2;wrap<=3;++wrap)
    {
        begin(&fragment,1);emit_tex(&fragment,AGAL_OUTPUT,0,15,uv,0,0,0,wrap,0,0);
        CHECK(set_wire(context,fragment_bytes,fragment));
        CHECK(fault(context,call(old,Upload,3,args,out)));
        if(allowed) CHECK(call(modern,Upload,3,args,out)==FVM_OK);
        else CHECK(fault(context,call(modern,Upload,3,args,out)));
        CHECK(fvm_graphics_program_sampler(device,token,0,&faces,&sampler)==FVM_OK && faces==1 &&
            sampler.address_u==(allowed&&wrap==3?FVM_GRAPHICS_TEXTURE_REPEAT:FVM_GRAPHICS_TEXTURE_CLAMP) &&
            sampler.address_v==(allowed&&wrap==2?FVM_GRAPHICS_TEXTURE_REPEAT:FVM_GRAPHICS_TEXTURE_CLAMP));
    }
    return true;
}
}


int main()
{
    FVM_Config config;FVM_Runtime *runtime=0;
    if(fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK) return 1;
    const FVM_AVM2ApiProfile profiles[]={FVM_AVM2_API_AUTO,FVM_AVM2_API_FP12,FVM_AVM2_API_FP13};
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for(unsigned char v=23;v<=24;++v)
    for(size_t p=0;p<sizeof(profiles)/sizeof(*profiles);++p)
    for(size_t m=0;m<sizeof(modes)/sizeof(*modes);++m)
    for(unsigned int order=0;order<2;++order)
    {
        FVM_Context *context=0;
        FVM_ExecutionStats stats;stats.struct_size=sizeof(stats);
        const bool pass=fvm_context_create(runtime,&context)==FVM_OK &&
            fvm_execution_set_mode(context,modes[m],0)==FVM_OK && fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
            run(context,v,order!=0,profiles[p]) && fvm_gc_collect(context,0)==FVM_OK &&
            fvm_execution_get_stats(context,&stats)==FVM_OK && (modes[m]==FVM_EXECUTION_JIT && fvm_jit_available()?
                stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries);
        std::printf("FP13 wrap SWF%u profile=%d mode=%d modernRoot=%u %s\n",v,profiles[p],modes[m],order,pass?"PASS":"FAIL");
        ok=ok&&pass;fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);return ok?0:1;
}
