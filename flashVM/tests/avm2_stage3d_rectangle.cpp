/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF20–24 rectangle texture tests across domains and engines.
 * RU: Авторские проверки RectangleTexture SWF20–24 в доменах и движках.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/loader.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/bitmap_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/capi/graphics_device_internal.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Rectangle:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

enum Method
{
    Resolve=1, DynamicResolve, Has, In, BindFactory, Factory, InvokeFactory,
    NoFormat, Upload, UploadExtra, UploadBitmap, BindTexture, Target, Back,
    Dispose, Type, BaseTypeCheck, Construct, Factory2D, Request, End
};


/* EN: Assemble in-memory ABC with qualified names and ordinary guest calls.
 * RU: Собрать ABC в памяти с полными именами и обычными гостевыми вызовами. */
avm2_test::Bytes film(unsigned char version,bool allowed)
{
    const char *names[]={"flash.display3D.textures","RectangleTexture","TextureBase",
        "flash.utils","getDefinitionByName","flash.display3D.textures::RectangleTexture",
        "hasOwnProperty","createRectangleTexture","uploadFromByteArray","uploadFromBitmapData",
        "setTextureAt","setRenderToTexture","setRenderToBackBuffer","dispose",
        "resolve","dynamicResolve","has","inMember","bindFactory","factory","invokeFactory",
        "noFormat","upload","uploadExtra","uploadBitmap","bindTexture","target","back",
        "disposeTexture","typeCheck","baseTypeCheck","construct","factory2D","request","createTexture","requestContext3D"};
    const unsigned char prefix[]={16,0,46,0,0,0,0,37};
    avm2_test::Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i=0;i<sizeof(names)/sizeof(*names);++i) string(abc,names[i]);
    const unsigned char ns[]={4,0x16,0,0x16,1,0x16,4,0,37};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i=1;i<37;++i)
    {
        const unsigned char multiname[]={7,static_cast<unsigned char>((i==2 && allowed)||i==3?2:i==5?3:1),i};
        abc.insert(abc.end(),multiname,multiname+sizeof(multiname));
    }
    abc.push_back(End);
    const unsigned char counts[]={0,0,0,2,2,1,5,5,3,3,4,2,3,2,1,1,1,1,0,5,3};
    for (size_t i=0;i<End;++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[]={0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i=1;i<End;++i)
    {
        const unsigned char trait[]={static_cast<unsigned char>(14+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    avm2_test::Bytes init;
    init.push_back(0xd0);init.push_back(0x30);
    for (unsigned char i=1;i<End;++i)
    {
        const unsigned char code[]={0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char resolve[]={0x60,2,0x48};
    const unsigned char dynamic_resolve[]={0x5d,5,0x2c,6,0x46,5,1,0x48};
    const unsigned char has[]={0xd1,0xd2,0x46,7,1,0x48};
    const unsigned char in[]={0xd2,0xd1,0xb4,0x48};
    const unsigned char bind_factory[]={0xd1,0x66,8,0x48};
    const unsigned char factory[]={0xd1,0xd2,0xd3,0x62,4,0x62,5,0x46,8,4,0x48};
    const unsigned char invoke[]={0xd1,0x20,0xd2,0xd3,0x62,4,0x62,5,0x41,4,0x48};
    const unsigned char noformat[]={0xd1,0xd2,0xd3,0x46,8,2,0x48};
    const unsigned char upload[]={0xd1,0xd2,0xd3,0x4f,9,2,0x47};
    const unsigned char extra[]={0xd1,0xd2,0xd3,0x62,4,0x4f,9,3,0x47};
    const unsigned char bitmap[]={0xd1,0xd2,0x4f,10,1,0x47};
    const unsigned char bind[]={0xd1,0xd2,0xd3,0x4f,11,2,0x47};
    const unsigned char target[]={0xd1,0xd2,0x4f,12,1,0x47};
    const unsigned char back[]={0xd1,0x4f,13,0,0x47};
    const unsigned char dispose[]={0xd1,0x4f,14,0,0x47};
    const unsigned char type[]={0xd1,0xb2,2,0x48};
    const unsigned char base[]={0xd1,0xb2,3,0x48};
    const unsigned char construct[]={0x60,2,0x42,0,0x48};
    const unsigned char factory2d[]={0xd1,0xd2,0xd3,0x62,4,0x62,5,0x46,35,4,0x48};
    const unsigned char request[]={0xd1,0xd2,0xd3,0x4f,36,2,0x47};
    const unsigned char *code[]={allowed?resolve:dynamic_resolve,dynamic_resolve,has,in,bind_factory,
        factory,invoke,noformat,upload,extra,bitmap,bind,target,back,dispose,allowed?type:base,base,
        allowed?construct:dynamic_resolve,factory2d,request};
    const size_t sizes[]={allowed?sizeof(resolve):sizeof(dynamic_resolve),sizeof(dynamic_resolve),sizeof(has),
        sizeof(in),sizeof(bind_factory),sizeof(factory),sizeof(invoke),sizeof(noformat),sizeof(upload),
        sizeof(extra),sizeof(bitmap),sizeof(bind),sizeof(target),sizeof(back),sizeof(dispose),
        allowed?sizeof(type):sizeof(base),sizeof(base),allowed?sizeof(construct):sizeof(dynamic_resolve),sizeof(factory2d),sizeof(request)};
    for (unsigned char i=1;i<End;++i) body(abc,i,6,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    return movie(abc,0,false,version);
}


/* [GC:] EN: Execute a closure in its declaring plan / RU: Выполнить замыкание в его плане. */
FVM_Result call(FVM_Object *clip,Method method,size_t count,const FVM_Value *args,FVM_Value &out)
{
    FVM_AVM2Movie *p=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!p || p->entries.size()!=1 || p->entries[0].state.values.size()!=End) return FVM_ERROR;
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,p->entries[0].state.values[method].object,receiver,
        count,args,1024*1024,0,work,out);
}


/* EN: Check error identity, allowing missing native members when hidden.
 * RU: Сверить ID ошибки; для скрытых членов допустимо отсутствие. */
bool fault(FVM_Context *context,FVM_Result result,int expected=-1)
{
    if (expected<0 && (result==FVM_NOT_FOUND || result==FVM_UNSUPPORTED)) return true;
    FVM_Value exception,id;
    if (result!=FVM_EXCEPTION) std::fprintf(stderr,"unexpected status %d, expected %d\n",int(result),expected);
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(context,&exception)==FVM_OK);
    if (expected>=0)
    {
        CHECK(fvm_object_get(context,exception.object,"errorID",&id)==FVM_OK &&
            id.type==FVM_VALUE_NUMBER && id.number==expected);
    }
    return fvm_exception_clear(context)==FVM_OK;
}


/* [GC:] EN: Test method presence through both guest reflection operations.
 * RU: Проверить наличие метода двумя гостевыми операциями отражения. */
bool gate(FVM_Object *clip,const FVM_Value &value,const char *name,bool expected)
{
    FVM_Value args[2],out;
    args[0]=value;
    fvm_value_string(&args[1],name);
    CHECK(call(clip,Has,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && bool(out.boolean)==expected);
    CHECK(call(clip,In,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && bool(out.boolean)==expected);
    return true;
}


/* [GC:] EN: Real uploads, exact type hierarchy, root edges and NPOT target.
 * RU: Реальные загрузки, точная иерархия, корневые ссылки и цель NPOT. */
bool texture(FVM_Object *clip,FVM_Object *old,FVM_Object *handle,
    FVM_GraphicsDevice *device,const FVM_Value &value)
{
    FVM_Context *context=clip->owner;
    FVM_ObjectRootScope root(context,value.object);
    FVM_GraphicsHandle token={device,device->next_token};
    FVM_GraphicsTextureInfo info;
    info.struct_size=sizeof(info);
    int rectangle=0;
    CHECK(fvm_graphics_texture_is_rectangle(device,token,&rectangle)==FVM_OK && rectangle);
    CHECK(fvm_graphics_texture_info(device,token,&info)==FVM_OK && info.width==3 &&
        info.height==5 && info.faces==1 && info.levels==1 && info.bytes==60);
    FVM_Value args[4],out,source,bitmap;
    CHECK(call(clip,Type,1,&value,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(call(clip,BaseTypeCheck,1,&value,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(gate(clip,value,"uploadFromByteArray",true) && gate(clip,value,"uploadFromBitmapData",true) &&
        gate(clip,value,"uploadCompressedTextureFromByteArray",false) &&
        gate(old,value,"uploadFromByteArray",false));
    CHECK(new_byte_array(context,0,source)==FVM_OK);
    FVM_ObjectRootScope source_root(context,source.object);
    ByteArray *bytes=byte_array(context,source);
    CHECK(bytes);
    bytes->data.resize(61);
    bytes->position=17;
    bytes->little=true;
    unsigned char rgba[60],actual[60];
    for (size_t i=0;i<15;++i)
    {
        bytes->data[1+4*i]=static_cast<unsigned char>(i+2);
        bytes->data[2+4*i]=5;
        bytes->data[3+4*i]=11;
        bytes->data[4+4*i]=255;
        rgba[4*i]=11;rgba[4*i+1]=5;rgba[4*i+2]=static_cast<unsigned char>(i+2);rgba[4*i+3]=255;
    }
    args[0]=value;args[1]=source;args[2]=number(1);args[3]=number(0);
    CHECK(fault(context,call(old,Upload,3,args,out)));
    CHECK(fault(context,call(clip,UploadExtra,4,args,out),1063));
    CHECK(call(clip,Upload,3,args,out)==FVM_OK && bytes->position==17 && bytes->little);
    CHECK(fvm_graphics_texture_read(device,token,0,0,actual,sizeof(actual))==FVM_OK &&
        !std::memcmp(actual,rgba,sizeof(rgba)));
    args[2]=number(2);
    CHECK(fault(context,call(clip,Upload,3,args,out)) &&
        fvm_graphics_texture_read(device,token,0,0,actual,sizeof(actual))==FVM_OK &&
        !std::memcmp(actual,rgba,sizeof(rgba)));
    fvm_detail::vector<unsigned char> pixels(60);
    for (size_t i=0;i<60;++i) pixels[i]=77;
    CHECK(fvm_bitmap_create_pixels(context,3,5,true,pixels,&bitmap)==FVM_OK);
    FVM_ObjectRootScope bitmap_root(context,bitmap.object);
    args[1]=bitmap;
    CHECK(call(clip,UploadBitmap,2,args,out)==FVM_OK &&
        fvm_graphics_texture_read(device,token,0,0,actual,sizeof(actual))==FVM_OK &&
        !std::memcmp(actual,&pixels[0],60));
    args[0]=object(handle);args[1]=number(0);args[2]=value;
    CHECK(fault(context,call(old,BindTexture,3,args,out)));
    CHECK(call(clip,BindTexture,3,args,out)==FVM_OK && fvm_gc_collect(context,0)==FVM_OK);
    FVM_GraphicsHandle bound;
    CHECK(fvm_graphics_texture_get_bound(device,0,&bound)==FVM_OK && bound.token==token.token);
    CHECK(fvm_graphics_device_configure_reference_depth(device,2,2)==FVM_OK);
    args[1]=value;
    CHECK(call(clip,Target,2,args,out)==FVM_OK);
    const FVM_RasterColor green={0,255,0,255};
    CHECK(fvm_graphics_device_clear(device,green)==FVM_OK);
    CHECK(fvm_graphics_texture_read(device,token,0,0,actual,sizeof(actual))==FVM_OK && actual[1]==255 && actual[0]==0);
    CHECK(call(clip,Back,1,args,out)==FVM_OK);
    CHECK(call(clip,Dispose,1,&value,out)==FVM_OK && fvm_graphics_texture_get_bound(device,0,&bound)==FVM_NOT_FOUND);
    CHECK(fvm_graphics_texture_is_rectangle(device,token,&rectangle)==FVM_INVALID_ARGUMENT);
    return true;
}


/* [GC:] EN: Test admission in actual mixed SWF plans, not fabricated caller flags.
 * RU: Проверить допуск в настоящих планах SWF, не искусственных флагах. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile selection)
{
    const bool allowed=recent>=21 && selection!=FVM_AVM2_API_FP11_7;
    const avm2_test::Bytes probe=film(20,true),main=film(modern_root?recent:20,modern_root&&allowed),
        sub=film(modern_root?20:recent,!modern_root&&allowed);
    FVM_Object *root=0,*child=0,*stage=0;
    CHECK(fvm_context_set_avm2_api_profile(context,selection)==FVM_OK);
    CHECK(fvm_load_memory(context,&probe[0],probe.size())==FVM_UNSUPPORTED);
    CHECK(fvm_load_memory(context,&main[0],main.size())==FVM_OK && fvm_standard_install(context)==FVM_OK);
    CHECK(fvm_swf_root(context,&root)==FVM_OK && fvm_movieclip_advance(context,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(context,&sub[0],sub.size(),"rectangle",&child)==FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1)==FVM_OK && fvm_stage3d_configure(context,1,0)==FVM_OK);
    FVM_Value planes;
    CHECK(main_stage(context,true,stage)==FVM_OK && read_stage3ds(*stage,0,planes)==FVM_OK);
    FVM_Object *plane=load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    FVM_Object *handle=load_object(plane,PlaneContext);
    CHECK(handle);
    FVM_GraphicsDevice *device=context3d_live(*handle);
    CHECK(device);
    FVM_Object *modern=modern_root?root:child,*old=modern_root?child:root;
    FVM_Value args[5],out,value,bound;
    CHECK(fault(context,call(old,DynamicResolve,0,0,out)));
    CHECK(gate(old,object(handle),"createRectangleTexture",false) &&
        gate(modern,object(handle),"createRectangleTexture",allowed));
    args[0]=object(handle);args[1]=number(3);args[2]=number(5);
    fvm_value_string(&args[3],"bgra");fvm_value_boolean(&args[4],true);
    CHECK(fault(context,call(old,Factory,5,args,out)));
    if (!allowed) return fault(context,call(modern,Resolve,0,0,out)) &&
        fault(context,call(modern,Factory,5,args,out));
    CHECK(call(modern,Resolve,0,0,out)==FVM_OK && builtin_class_id(context,out)==NativeRectangleTexture);
    CHECK(call(modern,DynamicResolve,0,0,out)==FVM_OK && builtin_class_id(context,out)==NativeRectangleTexture);
    CHECK(fault(context,call(modern,Construct,0,0,out),1112));
    CHECK(fault(context,call(modern,NoFormat,3,args,out),1063));
    CHECK(call(modern,BindFactory,1,args,bound)==FVM_OK);
    FVM_ObjectRootScope bound_root(context,bound.object);
    args[0]=bound;
    CHECK(fault(context,call(old,InvokeFactory,5,args,out)));
    CHECK(call(modern,InvokeFactory,5,args,value)==FVM_OK && value.type==FVM_VALUE_OBJECT &&
        texture(modern,old,handle,device,value));
    args[0]=object(handle);
    unsigned long last=device->next_token;
    fvm_value_string(&args[3],"compressed");
    CHECK(fault(context,call(modern,Factory,5,args,out),2004));
    fvm_value_string(&args[3],"bgra");args[1]=number(2049);
    CHECK(fault(context,call(modern,Factory,5,args,out)));
    CHECK(device->next_token==last);
    CHECK(stage3d_request(*plane,true)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    handle=load_object(plane,PlaneContext);
    CHECK(handle && context3d_live_lease(*handle)->constrained);
    args[0]=object(handle);args[1]=number(3);
    CHECK(fault(context,call(modern,Factory,5,args,out),2004));
    const unsigned long budget=96UL*1024UL*1024UL;
    CHECK(fvm_stage3d_configure_extended_reference(context,budget-1)==FVM_INVALID_ARGUMENT &&
        fvm_stage3d_configure_extended_reference(context,257UL*1024UL*1024UL)==FVM_INVALID_ARGUMENT &&
        fvm_stage3d_configure_extended_reference(context,budget)==FVM_OK);
    args[0]=object(plane);
    fvm_value_string(&args[1],"auto");fvm_value_string(&args[2],"baselineExtended");
    CHECK(fault(context,call(old,Request,3,args,out),2008));
    CHECK(call(modern,Request,3,args,out)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    handle=load_object(plane,PlaneContext);
    CHECK(handle && context3d_live_lease(*handle)->extended && !context3d_live_lease(*handle)->constrained);
    FVM_ObjectRootScope extended_root(context,handle);
    device=context3d_live(*handle);
    CHECK(device && device->config.byte_limit==budget);
    args[0]=object(handle);args[1]=number(4096);args[2]=number(1);
    fvm_value_string(&args[3],"bgra");fvm_value_boolean(&args[4],false);
    CHECK(fault(context,call(old,Factory2D,5,args,out)));
    CHECK(call(modern,Factory2D,5,args,value)==FVM_OK && value.type==FVM_VALUE_OBJECT);
    {
        FVM_ObjectRootScope texture_root(context,value.object);
        FVM_GraphicsHandle large;
        args[1]=number(0);args[2]=value;
        CHECK(fault(context,call(old,BindTexture,3,args,out),2004));
        CHECK(call(modern,BindTexture,3,args,out)==FVM_OK && fvm_graphics_texture_get_bound(device,0,&large)==FVM_OK);
        FVM_GraphicsTextureInfo info;info.struct_size=sizeof(info);
        CHECK(fvm_graphics_texture_info(device,large,&info)==FVM_OK && info.width==4096 && info.levels==13);
        CHECK(call(modern,Dispose,1,&value,out)==FVM_OK);
    }
    args[1]=number(4096);args[2]=number(3);
    CHECK(call(modern,Factory,5,args,value)==FVM_OK && value.type==FVM_VALUE_OBJECT);
    {
        FVM_ObjectRootScope texture_root(context,value.object);
        FVM_GraphicsHandle large;
        int rectangle=0;
        args[1]=number(0);args[2]=value;
        CHECK(call(modern,BindTexture,3,args,out)==FVM_OK && fvm_graphics_texture_get_bound(device,0,&large)==FVM_OK &&
            fvm_graphics_texture_is_rectangle(device,large,&rectangle)==FVM_OK && rectangle);
        CHECK(call(modern,Dispose,1,&value,out)==FVM_OK);
    }
    args[1]=number(4097);
    CHECK(fault(context,call(modern,Factory,5,args,out)));
    args[1]=number(4096);args[2]=number(1);fvm_value_string(&args[3],"compressed");
    CHECK(fault(context,call(modern,Factory2D,5,args,out)));
    CHECK(fvm_stage3d_configure_extended_reference(context,0)==FVM_OK && context3d_live(*handle)==device &&
        fvm_stage3d_configure_extended_reference(context,budget)==FVM_OK);
    CHECK(fvm_stage3d_lose(context,0)==FVM_OK && fvm_stage_prepare_render(context)==FVM_OK);
    FVM_Object *replacement=load_object(plane,PlaneContext);
    CHECK(replacement && replacement!=handle && !context3d_live(*handle) && context3d_live_lease(*replacement)->extended);
    return true;
}
}


/* EN: Both execution modes, real versions and ceilings / RU: Оба движка, версии и потолки. */
int main()
{
    FVM_Config config;FVM_Runtime *runtime=0;
    if (fvm_config_init(&config)!=FVM_OK) return 1;
    config.memory_limit_bytes=128UL*1024UL*1024UL;
    if (fvm_runtime_create(&config,&runtime)!=FVM_OK) return 1;
    const FVM_AVM2ApiProfile caps[]={FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_7,FVM_AVM2_API_FP11_8,FVM_AVM2_API_FP13};
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for (unsigned char v=20;v<=24;++v)
    {
        for (size_t p=0;p<sizeof(caps)/sizeof(*caps);++p)
        {
            for (size_t m=0;m<sizeof(modes)/sizeof(*modes);++m)
            {
                for (unsigned int order=0;order<2;++order)
                {
                    FVM_Context *context=0;
                    FVM_ExecutionStats stats;
                    stats.struct_size=sizeof(stats);
                    const bool pass=fvm_context_create(runtime,&context)==FVM_OK &&
                        fvm_execution_set_mode(context,modes[m],0)==FVM_OK &&
                        fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
                        run(context,v,order!=0,caps[p]) && fvm_gc_collect(context,0)==FVM_OK &&
                        fvm_execution_get_stats(context,&stats)==FVM_OK &&
                        (modes[m]==FVM_EXECUTION_JIT && fvm_jit_available()?
                            stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries);
                    std::printf("Rectangle SWF%u profile=%d mode=%d modernRoot=%u %s\n",v,caps[p],modes[m],order,pass?"PASS":"FAIL");
                    ok=pass&&ok;
                    fvm_context_destroy(context);
                }
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
