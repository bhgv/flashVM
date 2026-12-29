/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original ABC AudioOutput polling and borrowing regression.
 * RU: Авторская проверка выбора аудиовыхода и заимствования через ABC.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/avm2/loader.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/domain_memory.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/host_bindings.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/runtime.hpp"
#include "../src/core/value_vector_root_scope.hpp"
#include "../src/gc/common/weak_object.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/avm2/player9_input_scope.hpp"
#include "flashvm/audio_output.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstring>

#undef CHECK
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"AudioOutput:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;


/* EN: Numbered fixture closures and member multinames.
 * RU: Номера замыканий и multiname теста. */
enum Method
{
    Resolve=1, Has, In, Supported, Manager, Selected, SetIndex, Names, ReadUser, ReadDevice, ReadType, ReadReason, CloneEvent, Listen, RecordEvent, Construct, MakeDefault, WriteReason, EventCount, LastEvent, End
};
enum Name
{
    FlashUtils=1, GetDefinition, HasOwn, IsSupported, Singleton, Index, NamesKey, UserKey, DeviceKey, TypeKey, ReasonKey, Clone, AddListener, FirstTrait
};


/* EN: Build independent ABC closures; no external compiler or SWF required.
 * RU: Собрать независимые замыкания ABC, без внешнего компилятора/SWF. */
avm2_test::Bytes film(unsigned char version)
{
    const char *names[] = {
        "flash.utils",
        "getDefinitionByName",
        "hasOwnProperty",
        "isSupported",
        "audioDeviceManager",
        "selectedDeviceIndex",
        "deviceNames",
        "USER_SELECTION",
        "DEVICE_CHANGE",
        "AUDIO_OUTPUT_CHANGE",
        "reason",
        "clone",
        "addEventListener",
        "resolveFn",
        "hasFn",
        "inFn",
        "supportedFn",
        "managerFn",
        "selectedFn",
        "setIndexFn",
        "namesFn",
        "readUserFn",
        "readDeviceFn",
        "readTypeFn",
        "readReasonFn",
        "cloneEventFn",
        "listenFn",
        "recordEventFn",
        "constructFn",
        "makeDefaultFn",
        "writeReasonFn",
        "eventCountFn",
        "lastEventFn"};
    const unsigned char pool=FirstTrait+End-1;
    const unsigned char prefix[]={16,0,46,0,0,0,0,pool};
    avm2_test::Bytes abc(prefix,prefix+sizeof(prefix));
    for(size_t i=0;i<sizeof(names)/sizeof(*names);++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[]={3,0x16,0,0x16,FlashUtils,0,pool};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for(unsigned char i=1;i<pool;++i)
    {
        const unsigned char name[]={7,static_cast<unsigned char>(i==GetDefinition?2:1),i};
        abc.insert(abc.end(),name,name+sizeof(name));
    }
    abc.push_back(End);
    const unsigned char counts[]={0,1,2,2,1,1,1,2,1,1,1,1,1,1,3,1,1,2,2,0,0};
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
        const unsigned char trait[]={static_cast<unsigned char>(FirstTrait+i-1),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char code[]={0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char resolve[]={0x5d,GetDefinition,0xd1,0x46,GetDefinition,1,0x48};
    const unsigned char has[]={0xd1,0xd2,0x46,HasOwn,1,0x48};
    const unsigned char in[]={0xd2,0xd1,0xb4,0x48};
    const unsigned char supported[]={0xd1,0x66,IsSupported,0x48};
    const unsigned char manager[]={0xd1,0x66,Singleton,0x48};
    const unsigned char selected[]={0xd1,0x66,Index,0x48};
    const unsigned char setIndex[]={0xd1,0xd2,0x61,Index,0x47};
    const unsigned char namesRead[]={0xd1,0x66,NamesKey,0x48};
    const unsigned char user[]={0xd1,0x66,UserKey,0x48};
    const unsigned char device[]={0xd1,0x66,DeviceKey,0x48};
    const unsigned char type[]={0xd1,0x66,TypeKey,0x48};
    const unsigned char reason[]={0xd1,0x66,ReasonKey,0x48};
    const unsigned char clone[]={0xd1,0x46,Clone,0,0x48};
    const unsigned char listen[]={0xd1,0xd2,0xd3,0x4f,AddListener,2,0x47};
    const unsigned char record[]={0x64,0x2a,0x6c,EventCount,0x91,0x6d,EventCount,0x64,0xd1,0x6d,LastEvent,0x47};
    const unsigned char construct[]={0xd1,0x42,0,0x48};
    const unsigned char make[]={0xd1,0xd2,0x42,1,0x48};
    const unsigned char write[]={0xd1,0xd2,0x61,ReasonKey,0x47};
    const unsigned char empty[]={0x47};
    const unsigned char *code[]={resolve,has,in,supported,manager,selected,setIndex,namesRead,user,device,type,reason,clone,listen,record,construct,make,write,empty,empty};
    const size_t sizes[]={sizeof(resolve),sizeof(has),sizeof(in),sizeof(supported),sizeof(manager),sizeof(selected),sizeof(setIndex),sizeof(namesRead),sizeof(user),sizeof(device),sizeof(type),sizeof(reason),sizeof(clone),sizeof(listen),sizeof(record),sizeof(construct),sizeof(make),sizeof(write),sizeof(empty),sizeof(empty)};
    for(unsigned char i=1;i<End;++i)
    {
        body(abc,i,5,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return movie(abc,0,false,version);
}


/* [GC:] EN: Execute a closure in its declaring caller plan.
 * RU: Выполнить замыкание в его собственном плане вызова. */
FVM_Result call(FVM_Object *clip, Method method, size_t count, const FVM_Value *args, FVM_Value &out)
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


/* EN: Clear only an expected guest exception, optionally matching its class.
 * RU: Очистить только ожидаемое исключение, при необходимости сверить класс. */
bool fault(FVM_Context *context, FVM_Result result, GlobalNative type=NoNative)
{
    if(type==NoNative && (result==FVM_NOT_FOUND || result==FVM_UNSUPPORTED))
    {
        return true;
    }
    FVM_Value error;
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(context,&error)==FVM_OK);
    CHECK(type==NoNative || (error.type==FVM_VALUE_OBJECT && error_value_id(*error.object)==type));
    return fvm_exception_clear(context)==FVM_OK;
}


/* [GC:] EN: Lookup native class by public qualified name in the caller.
 * RU: Найти нативный класс по публичному полному имени в вызывающем. */
FVM_Result resolve(FVM_Object *clip,const char *name,FVM_Value &out)
{
    FVM_Value text;
    fvm_value_string(&text,name);
    return call(clip,Resolve,1,&text,out);
}


/* [GC:] EN: Probe inherited/fixed traits without executing getters.
 * RU: Проверить трейты без исполнения геттера. */
bool present(FVM_Object *clip,Method method,const FVM_Value &receiver,const char *key,bool expected)
{
    FVM_Value args[2],out;
    args[0]=receiver;
    fvm_value_string(&args[1],key);
    fvm_value_undefined(&out);
    const FVM_Result result=call(clip,method,2,args,out);
    if(result!=FVM_OK || out.type!=FVM_VALUE_BOOLEAN || bool(out.boolean)!=expected)
    {
        std::fprintf(stderr,"probe %s op=%d expected=%d result=%d type=%d bool=%d\n",key,method,expected,result,out.type,out.boolean);
        return false;
    }
    return true;
}


/* [GC:] EN: Read exact scalar values returned by actual guest getters.
 * RU: Прочитать точные скалярные результаты гостевых геттеров. */
bool numeric(FVM_Object *clip,Method method,const FVM_Value &receiver,double expected)
{
    FVM_Value out;
    CHECK(call(clip,method,1,&receiver,out)==FVM_OK && out.type==FVM_VALUE_NUMBER && out.number==expected);
    return true;
}


/* [GC:] EN: Read a boolean property without conflating undefined or Number.
 * RU: Прочитать Boolean без смешивания с undefined или Number. */
bool flag(FVM_Object *clip,Method method,const FVM_Value &receiver,bool expected)
{
    FVM_Value out;
    CHECK(call(clip,method,1,&receiver,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && bool(out.boolean)==expected);
    return true;
}


/* [GC:] EN: Check a copied descriptor after host and collector operations.
 * RU: Проверить копию описания после операций хоста и сборщика. */
bool text_is(FVM_Object *clip,Method method,const FVM_Value &receiver,const char *expected)
{
    FVM_Value out;
    CHECK(call(clip,method,1,&receiver,out)==FVM_OK && load_name(out,expected));
    return true;
}


/* [GC:] EN: Invoke an indexed method with an actual numeric argument.
 * RU: Вызвать индексный метод с настоящим числовым аргументом. */
FVM_Result at(FVM_Object *clip,Method method,const FVM_Value &receiver,int index,FVM_Value &out)
{
    const FVM_Value args[]={receiver,number(index)};
    return call(clip,method,2,args,out);
}



/* EN: Mock owner approval verifies reentry exclusion. RU: Проверить запрет повторного входа. */
struct Adapter
{
    FVM_Context *context; /* Owner / Владелец. */
    unsigned int requests; /* Requests / Запросы. */
    bool allow; /* Consent / Согласие. */
};


/* EN: Reject the first valid switch. RU: Отклонить первое допустимое переключение. */
FVM_Result select_slot(void *data, unsigned int slot)
{
    Adapter &host=*static_cast<Adapter *>(data);
    ++host.requests;
    if(slot!=1 || fvm_audio_output_configure(host.context,0,0,-1,0,0)!=FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    return host.allow?FVM_OK:FVM_UNSUPPORTED;
}


/* [GC:] EN: Create independent older/newer movie plans with the chosen ceiling.
 * RU: Создать независимые старый/новый планы с выбранным потолком API. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile profile)
{
    const avm2_test::Bytes main=film(modern_root?recent:37),sub=film(modern_root?37:recent);
    FVM_Object *root=0,*child=0;
    CHECK(fvm_context_set_avm2_api_profile(context,profile)==FVM_OK &&
        fvm_load_memory(context,&main[0],main.size())==FVM_OK && fvm_standard_install(context)==FVM_OK &&
        fvm_swf_root(context,&root)==FVM_OK && fvm_movieclip_advance(context,root,1)==FVM_OK &&
        fvm_movieclip_load_swf(context,&sub[0],sub.size(),"audioOutput",&child)==FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1)==FVM_OK);
    FVM_Object *modern=modern_root?root:child,*old=modern_root?child:root;
    const bool allowed=recent>=38 && (profile==FVM_AVM2_API_AUTO || profile>=FVM_AVM2_API_FP27);
    const char *names[]={"flash.media::AudioDeviceManager","flash.media::AudioOutputChangeReason",
        "flash.events::AudioOutputChangeEvent"};
    FVM_Value out;
    for(size_t i=0;i<3;++i)
    {
        CHECK(fault(context,resolve(old,names[i],out)));
        if(!allowed)
        {
            CHECK(fault(context,resolve(modern,names[i],out)));
        }
    }
    if(!allowed)
    {
        return true;
    }
    FVM_Value manager,klass,reasons,events;
    CHECK(resolve(modern,names[0],klass)==FVM_OK);
    FVM_ObjectRootScope class_root(context,klass.object);
    CHECK(resolve(modern,names[1],reasons)==FVM_OK);
    FVM_ObjectRootScope reason_root(context,reasons.object);
    CHECK(resolve(modern,names[2],events)==FVM_OK);
    FVM_ObjectRootScope event_root(context,events.object);
    CHECK(text_is(modern,ReadUser,reasons,"userSelection") && text_is(modern,ReadDevice,reasons,"deviceChange"));
    CHECK(text_is(modern,ReadType,events,"audioOutputChange"));
    CHECK(flag(modern,Supported,klass,false));
    CHECK(call(modern,Manager,1,&klass,manager)==FVM_OK && manager.type==FVM_VALUE_OBJECT);
    CHECK(numeric(modern,Selected,manager,-1));
    CHECK(present(modern,Has,manager,"selectedDeviceIndex",true) && present(old,In,manager,"deviceNames",false));
    CHECK(fault(context,call(old,Manager,1,&klass,out)));
    CHECK(fault(context,call(old,Selected,1,&manager,out)));
    CHECK(fault(context,call(modern,Construct,1,&klass,out),NativeArgumentError));
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(modern->resource_result.object));
    plan->entries[0].state.values[EventCount]=number(0);
    FVM_Value change;
    fvm_value_string(&change,"audioOutputChange");
    const FVM_Value listen[]={manager,change,plan->entries[0].state.values[RecordEvent]};
    CHECK(call(modern,Listen,3,listen,out)==FVM_OK);
    FVM_Value args[]={events,change};
    CHECK(call(modern,MakeDefault,2,args,out)==FVM_OK);
    FVM_Value empty=out;
    FVM_ObjectRootScope empty_root(context,empty.object);
    CHECK(call(modern,ReadReason,1,&empty,out)==FVM_OK && out.type==FVM_VALUE_NULL);
    Adapter host={context,0,false};
    char first[]="speakers";
    const char *devices[]={first,"USB"};
    CHECK(fvm_audio_output_configure(context,2,devices,0,select_slot,&host)==FVM_OK);
    CHECK(fvm_audio_output_configure(context,2,devices,0,select_slot,&host)==FVM_OK);
    first[0]='X';
    CHECK(fvm_gc_collect(context,0)==FVM_OK && flag(modern,Supported,klass,true));
    CHECK(call(modern,Manager,1,&klass,out)==FVM_OK && out.object==manager.object);
    CHECK(plan->entries[0].state.values[EventCount].number==1);
    FVM_Value last=plan->entries[0].state.values[LastEvent];
    CHECK(text_is(modern,ReadReason,last,"deviceChange"));
    CHECK(call(modern,CloneEvent,1,&last,out)==FVM_OK);
    FVM_Value copy=out;
    FVM_ObjectRootScope copy_root(context,copy.object);
    CHECK(text_is(modern,ReadReason,copy,"deviceChange"));
    args[0]=copy;
    CHECK(fault(context,call(modern,WriteReason,2,args,out),NativeReferenceError));
    CHECK(call(modern,Names,1,&manager,out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
    CHECK(load_name(out.object->indexed[0],"speakers"));
    out.object->indexed[0]=number(99);
    CHECK(call(modern,Names,1,&manager,out)==FVM_OK && load_name(out.object->indexed[0],"speakers"));
    const char *bad[]={"changed","\xff"};
    CHECK(fvm_audio_output_configure(context,2,bad,0,select_slot,&host)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_audio_output_configure(context,2,devices,2,select_slot,&host)==FVM_INVALID_ARGUMENT);
    CHECK(call(modern,Names,1,&manager,out)==FVM_OK && load_name(out.object->indexed[0],"speakers"));
    CHECK(fault(context,at(modern,SetIndex,manager,1,out),NativeIllegalOperationError));
    CHECK(!host.requests);
    /* EN: Simulate the native input scope only here. RU: Имитация области ввода только в тесте. */
    {
        Player9InputScope gesture(*context,true);
        CHECK(fault(context,at(old,SetIndex,manager,1,out)));
        CHECK(fault(context,at(modern,SetIndex,manager,-1,out),NativeRangeError));
        CHECK(at(modern,SetIndex,manager,0,out)==FVM_OK && host.requests==0);
        CHECK(fault(context,at(modern,SetIndex,manager,1,out),NativeIllegalOperationError));
        CHECK(numeric(modern,Selected,manager,0) && host.requests==1);
        host.allow=true;
        CHECK(at(modern,SetIndex,manager,1,out)==FVM_OK && host.requests==2);
    }
    CHECK(!context->player9_input_gesture);
    CHECK(numeric(modern,Selected,manager,1) && plan->entries[0].state.values[EventCount].number==2);
    CHECK(text_is(modern,ReadReason,plan->entries[0].state.values[LastEvent],"userSelection"));
    CHECK(fvm_audio_output_configure(context,0,0,-1,0,0)==FVM_OK && numeric(modern,Selected,manager,-1));
    CHECK(plan->entries[0].state.values[EventCount].number==3 && !context->audio_output_busy);
    return true;
}
}


/* EN: Both VM modes, mixed roots, exact version/cap combinations.
 * RU: Оба движка, смешанные корни, точные сочетания версий/потолков. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if(fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const unsigned char versions[]={37,38,39,40,41,42,43};
    const FVM_AVM2ApiProfile profiles[]={FVM_AVM2_API_AUTO,FVM_AVM2_API_FP26,FVM_AVM2_API_FP27,FVM_AVM2_API_FP32};
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for(size_t v=0;v<sizeof(versions)/sizeof(*versions);++v)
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
                        fvm_execution_set_mode(context,modes[m],0)==FVM_OK &&
                        fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
                        run(context,versions[v],order!=0,profiles[p]) && fvm_gc_collect(context,0)==FVM_OK &&
                        fvm_execution_get_stats(context,&stats)==FVM_OK && (modes[m]==FVM_EXECUTION_JIT && fvm_jit_available()?
                            stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries);
                    std::printf("AudioOutput SWF%u profile=%d mode=%d modernRoot=%u %s\n",versions[v],profiles[p],modes[m],order,pass?"PASS":"FAIL");
                    ok=ok&&pass;
                    fvm_context_destroy(context);
                }
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
