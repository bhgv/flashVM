/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original ABC GameInput polling and borrowing regression.
 * RU: Авторская проверка опроса GameInput и заимствования через ABC.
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
#include "../src/core/game_input_registry.hpp"
#include "../src/core/value_vector_root_scope.hpp"
#include "../src/gc/common/weak_object.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/game_input.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstring>

#undef CHECK
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"GameInput:%d: %s\n",__LINE__,#test); return false; } } while (0)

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
    Resolve=1, Has, In, Supported, NumDevices, DeviceAt, ControlAt,
    ReadId, ReadName, NumControls, Enabled, SetEnabled, Value, Parent,
    Minimum, Maximum, Bound, Invoke, Length, Construct, IsType, WriteId, ReadAdded, ReadRemoved, ReadUnusable, MakeEvent,
    MakeDefault, CloneEvent, StringEvent, WriteDevice, Dispatch, EventTarget, ListenEvent, ObserveEvent, UnlistenEvent, RecordEvent, CycleEnable, ReadInterval, SetInterval, ReadBufferMax, StartCache, StopCache, ReadCache, ReadCacheAppend, BindCache, EventCount, LastEvent, End
};
enum Name
{
    FlashUtils=1, GetDefinition, HasOwn, IsSupported, Devices, GetDeviceAt,
    GetControlAt, Id, DeviceName, Controls, EnabledName, ControlValue,
    Device, MinValue, MaxValue, FunctionLength, Added, Removed, Unusable, Clone, ToString, DispatchEvent, Target, AddListener, RemoveListener, Interval, MaxBuffer, StartCaching, StopCaching, GetCached, FirstTrait
};


/* EN: Build independent ABC closures; no external compiler or SWF required.
 * RU: Собрать независимые замыкания ABC, без внешнего компилятора/SWF. */
avm2_test::Bytes film(unsigned char version)
{
    const char *names[] = {"flash.utils","getDefinitionByName","hasOwnProperty","isSupported",
        "numDevices","getDeviceAt","getControlAt","id","name","numControls","enabled",
        "value","device","minValue","maxValue","length","DEVICE_ADDED","DEVICE_REMOVED","DEVICE_UNUSABLE",
        "clone","toString","dispatchEvent","target","addEventListener","removeEventListener","sampleInterval","MAX_BUFFER_SIZE","startCachingSamples","stopCachingSamples","getCachedSamples","resolve","has","inMember",
        "supported","numDevicesValue","deviceAt","controlAt","readId","readName",
        "numControlsValue","enabledValue","setEnabled","controlValue","parent",
        "minimum","maximum","bound","invoke","lengthOf","construct","isType","writeId","readAdded","readRemoved","readUnusable","makeEvent",
        "makeDefault","cloneEvent","stringEvent","writeDevice","dispatch","eventTarget","listenEvent","observeEvent","unlistenEvent","recordEvent","cycleEnable","readInterval","setInterval","readBufferMax","startCache","stopCache","readCache","readCacheAppend","bindCache","eventCount","lastEvent"};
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
    const unsigned char counts[]={0,1,2,2,1,1,2,2,1,1,1,1,2,1,1,1,1,1,2,1,1,2,2,
        1,1,1,3,2,1,1,2,2,1,3,1,3,1,1,1,2,1,3,1,2,3,1,0,0};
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
    const unsigned char devices[]={0xd1,0x66,Devices,0x48};
    const unsigned char device_at[]={0xd1,0xd2,0x46,GetDeviceAt,1,0x48};
    const unsigned char control_at[]={0xd1,0xd2,0x46,GetControlAt,1,0x48};
    const unsigned char id[]={0xd1,0x66,Id,0x48};
    const unsigned char name[]={0xd1,0x66,DeviceName,0x48};
    const unsigned char controls[]={0xd1,0x66,Controls,0x48};
    const unsigned char enabled[]={0xd1,0x66,EnabledName,0x48};
    const unsigned char set_enabled[]={0xd1,0xd2,0x61,EnabledName,0x47};
    const unsigned char value[]={0xd1,0x66,ControlValue,0x48};
    const unsigned char parent[]={0xd1,0x66,Device,0x48};
    const unsigned char minimum[]={0xd1,0x66,MinValue,0x48};
    const unsigned char maximum[]={0xd1,0x66,MaxValue,0x48};
    const unsigned char bound[]={0xd1,0x66,GetDeviceAt,0x48};
    const unsigned char invoke[]={0xd1,0x20,0xd2,0x41,1,0x48};
    const unsigned char length[]={0xd1,0x66,FunctionLength,0x48};
    const unsigned char construct[]={0xd1,0x42,0,0x48};
    const unsigned char is_type[]={0xd1,0xd2,0xb3,0x48};
    const unsigned char write_id[]={0xd1,0xd2,0x61,Id,0x47};
    const unsigned char added[]={0xd1,0x66,Added,0x48},removed[]={0xd1,0x66,Removed,0x48},unusable[]={0xd1,0x66,Unusable,0x48};
    const unsigned char make[]={0xd1,0xd2,0x26,0x26,0xd3,0x42,4,0x48},make_default[]={0xd1,0xd2,0x42,1,0x48};
    const unsigned char clone[]={0xd1,0x46,Clone,0,0x48},str[]={0xd1,0x46,ToString,0,0x48},write_device[]={0xd1,0xd2,0x61,Device,0x47};
    const unsigned char dispatch[]={0xd1,0xd2,0x46,DispatchEvent,1,0x48},target[]={0xd1,0x66,Target,0x48};
    const unsigned char listen[]={0xd1,0xd2,0xd3,0x4f,AddListener,2,0x47};
    const unsigned char observe[]={0xd1,0x66,Device,0x26,0x61,EnabledName,0x47};
    const unsigned char unlisten[]={0xd1,0xd2,0xd3,0x4f,RemoveListener,2,0x47};
    const unsigned char record[]={0x64,0x2a,0x6c,EventCount,0x91,0x6d,EventCount,0x64,0xd1,0x6d,LastEvent,0x47};
    const unsigned char cycle[]={0xd1,0x66,Target,0x66,Device,0x2a,0x27,0x61,EnabledName,0x26,0x61,EnabledName,0x47};
    const unsigned char interval[]={0xd1,0x66,Interval,0x48};
    const unsigned char set_interval[]={0xd1,0xd2,0x61,Interval,0x47};
    const unsigned char buffer_max[]={0xd1,0x66,MaxBuffer,0x48};
    const unsigned char cache_start[]={0xd1,0xd2,0xd3,0x4f,StartCaching,2,0x47};
    const unsigned char cache_stop[]={0xd1,0x4f,StopCaching,0,0x47};
    const unsigned char cache_read[]={0xd1,0xd2,0x46,GetCached,1,0x48};
    const unsigned char cache_append[]={0xd1,0xd2,0xd3,0x46,GetCached,2,0x48};
    const unsigned char bind_cache[]={0xd1,0x66,StartCaching,0x48};
    const unsigned char empty[]={0x47};
    const unsigned char *code[]={resolve,has,in,supported,devices,device_at,control_at,id,name,controls,
        enabled,set_enabled,value,parent,minimum,maximum,bound,invoke,length,construct,is_type,write_id,
        added,removed,unusable,make,make_default,clone,str,write_device,dispatch,target,listen,observe,unlisten,record,cycle,interval,set_interval,buffer_max,cache_start,cache_stop,cache_read,cache_append,bind_cache,empty,empty};
    const size_t sizes[]={sizeof(resolve),sizeof(has),sizeof(in),sizeof(supported),sizeof(devices),
        sizeof(device_at),sizeof(control_at),sizeof(id),sizeof(name),sizeof(controls),sizeof(enabled),
        sizeof(set_enabled),sizeof(value),sizeof(parent),sizeof(minimum),sizeof(maximum),sizeof(bound),
        sizeof(invoke),sizeof(length),sizeof(construct),sizeof(is_type),sizeof(write_id),sizeof(added),
        sizeof(removed),sizeof(unusable),sizeof(make),sizeof(make_default),sizeof(clone),sizeof(str),sizeof(write_device),sizeof(dispatch),sizeof(target),sizeof(listen),sizeof(observe),sizeof(unlisten),sizeof(record),sizeof(cycle),sizeof(interval),sizeof(set_interval),sizeof(buffer_max),sizeof(cache_start),sizeof(cache_stop),sizeof(cache_read),sizeof(cache_append),sizeof(bind_cache),sizeof(empty),sizeof(empty)};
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


/* [GC:] EN: Enable/disable via a guest setproperty.
 * RU: Включить или выключить через гостевой setproperty. */
FVM_Result enable(FVM_Object *clip,const FVM_Value &device,bool value)
{
    FVM_Value args[2],out;
    args[0]=device;
    fvm_value_boolean(&args[1],value);
    return call(clip,SetEnabled,2,args,out);
}


/* EN: An independent host descriptor/snapshot recipe.
 * RU: Независимый рецепт описания и снимка хоста. */
bool attach(FVM_Context *context,const char *id,FVM_GameInputHandle &handle)
{
    FVM_GameInputControlInfo control;
    std::memset(&control,0,sizeof(control));
    control.struct_size=sizeof(control);
    std::strcpy(control.id,"AXIS_0");
    control.minimum=-1.0;
    control.maximum=1.0;
    control.value=0.25;
    return fvm_game_input_attach(context,id,"Test pad",1,&control,&handle)==FVM_OK;
}


/* [GC:] EN: Test availability, exact classes, constructors and borrowed static traits.
 * RU: Проверить доступность, классы, конструкторы и заимствованные статические трейты. */
bool classes(FVM_Object *modern,FVM_Object *old,bool allowed,FVM_Value &klass)
{
    FVM_Context *context=modern->owner;
    FVM_Value out;
    const char *names[]={"flash.ui::GameInput","flash.ui::GameInputDevice","flash.ui::GameInputControl"};
    for(size_t i=0;i<3;++i)
    {
        CHECK(fault(context,resolve(old,names[i],out)));
        if(!allowed)
        {
            CHECK(fault(context,resolve(modern,names[i],out)));
            continue;
        }
        CHECK(resolve(modern,names[i],out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
        FVM_ObjectRootScope root(context,out.object);
        if(i==0)
        {
            klass=out;
            CHECK(call(modern,Construct,1,&klass,out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
            FVM_ObjectRootScope instance(context,out.object);
            FVM_Value event_class;
            CHECK(resolve(modern,"flash.events::EventDispatcher",event_class)==FVM_OK);
            const FVM_Value args[]={out,event_class};
            CHECK(call(modern,IsType,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
        }
        else
        {
            const FVM_Value type=out;
            CHECK(fault(context,call(modern,Construct,1,&type,out),NativeArgumentError));
        }
    }
    if(!allowed)
    {
        return true;
    }
    CHECK(flag(modern,Supported,klass,false) && numeric(modern,NumDevices,klass,0));
    CHECK(present(modern,Has,klass,"getDeviceAt",true) && present(old,In,klass,"getDeviceAt",false));
    CHECK(present(modern,Has,klass,"numDevices",true) && present(old,Has,klass,"numDevices",false));
    CHECK(fault(context,call(old,Supported,1,&klass,out)));
    CHECK(fault(context,at(modern,DeviceAt,klass,0,out),NativeRangeError));
    return true;
}


/* [GC:] EN: Check identity, descriptors, disabled state, sampling and borrowing.
 * RU: Проверить идентичность, описания, enabled, выборки и заимствование. */
bool polling(FVM_Object *modern,FVM_Object *old,const FVM_Value &klass,FVM_Value &device,FVM_Value &control,
    FVM_GameInputHandle &first,FVM_GameInputHandle &second)
{
    FVM_Context *context=modern->owner;
    FVM_Value out,bound;
    CHECK(fvm_game_input_set_available(context,1)==FVM_OK && flag(modern,Supported,klass,true));
    CHECK(attach(context,"pad-a",first) && attach(context,"pad-b",second) && numeric(modern,NumDevices,klass,2));
    CHECK(at(modern,DeviceAt,klass,0,device)==FVM_OK && device.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope device_root(context,device.object);
    CHECK(at(modern,DeviceAt,klass,0,out)==FVM_OK && out.object==device.object);
    CHECK(fault(context,at(old,DeviceAt,klass,0,out)));
    CHECK(call(modern,Bound,1,&klass,bound)==FVM_OK && bound.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope bound_root(context,bound.object);
    CHECK(numeric(modern,Length,bound,1));
    CHECK(fault(context,at(old,Invoke,bound,0,out)));
    CHECK(at(modern,Invoke,bound,0,out)==FVM_OK && out.object==device.object);
    CHECK(fault(context,at(modern,DeviceAt,klass,-1,out),NativeRangeError));
    CHECK(text_is(modern,ReadId,device,"pad-a") && text_is(modern,ReadName,device,"Test pad") &&
        numeric(modern,NumControls,device,1) && flag(modern,Enabled,device,false));
    CHECK(at(modern,ControlAt,device,0,control)==FVM_OK && control.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope control_root(context,control.object);
    CHECK(at(modern,ControlAt,device,0,out)==FVM_OK && out.object==control.object &&
        call(modern,Parent,1,&control,out)==FVM_OK && out.object==device.object);
    CHECK(fault(context,at(modern,ControlAt,device,1,out),NativeRangeError));
    CHECK(text_is(modern,ReadId,control,"AXIS_0") && numeric(modern,Minimum,control,-1) && numeric(modern,Maximum,control,1));
    CHECK(present(modern,Has,control,"value",true) && present(old,In,control,"value",false));
    CHECK(fault(context,call(modern,Value,1,&control,out),NativeIOError));
    CHECK(fault(context,enable(old,device,true)) && flag(modern,Enabled,device,false));
    CHECK(enable(modern,device,true)==FVM_OK && numeric(modern,Value,control,0.25));
    CHECK(fault(context,call(old,Value,1,&control,out)) && fault(context,call(old,ReadId,1,&device,out)));
    const double sample[]={-0.75};
    CHECK(fvm_game_input_publish(context,first,1,sample)==FVM_OK && numeric(modern,Value,control,-0.75));
    FVM_Value write[]={device,out};
    fvm_value_string(&write[1],"forged");
    CHECK(fault(context,call(modern,WriteId,2,write,out),NativeReferenceError));
    CHECK(fvm_gc_collect(context,0)==FVM_OK && text_is(modern,ReadId,device,"pad-a") &&
        text_is(modern,ReadId,control,"AXIS_0") && numeric(modern,Value,control,-0.75));
    FVM_Value typed;
    CHECK(resolve(modern,"flash.ui::GameInputControl",typed)==FVM_OK);
    const FVM_Value type_args[]={control,typed};
    CHECK(call(modern,IsType,2,type_args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    FVM_Value event_class;
    CHECK(resolve(modern,"flash.events::EventDispatcher",event_class)==FVM_OK);
    const FVM_Value event_args[]={control,event_class};
    CHECK(call(modern,IsType,2,event_args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    return true;
}


/* [GC:] EN: Retired objects keep metadata but cannot control a replacement.
 * RU: Старые объекты сохраняют описания, но не управляют новым подключением. */
bool disconnected(FVM_Object *modern,const FVM_Value &klass,const FVM_Value &device,const FVM_Value &control,
    FVM_GameInputHandle first,FVM_GameInputHandle second)
{
    FVM_Context *context=modern->owner;
    FVM_Value out,replacement,new_control;
    CHECK(fvm_game_input_detach(context,first)==FVM_OK && numeric(modern,NumDevices,klass,1));
    CHECK(flag(modern,Enabled,device,false) && text_is(modern,ReadId,device,"pad-a") &&
        text_is(modern,ReadId,control,"AXIS_0") && fault(context,call(modern,Value,1,&control,out),NativeIOError));
    CHECK(enable(modern,device,true)==FVM_OK && flag(modern,Enabled,device,false));
    CHECK(at(modern,DeviceAt,klass,0,out)==FVM_OK && text_is(modern,ReadId,out,"pad-b"));
    FVM_GameInputHandle fresh=0;
    CHECK(attach(context,"pad-a",fresh) && fresh!=first && fresh!=second);
    CHECK(at(modern,DeviceAt,klass,1,replacement)==FVM_OK && replacement.object!=device.object);
    FVM_ObjectRootScope new_root(context,replacement.object);
    CHECK(at(modern,ControlAt,replacement,0,new_control)==FVM_OK && new_control.object!=control.object);
    FVM_ObjectRootScope new_control_root(context,new_control.object);
    CHECK(flag(modern,Enabled,replacement,false) && enable(modern,replacement,true)==FVM_OK &&
        numeric(modern,Value,new_control,0.25) && fault(context,call(modern,Value,1,&control,out),NativeIOError));
    CHECK(fvm_game_input_set_available(context,0)==FVM_OK && flag(modern,Supported,klass,false) &&
        numeric(modern,NumDevices,klass,0) && flag(modern,Enabled,replacement,false));
    CHECK(fvm_gc_collect(context,0)==FVM_OK && text_is(modern,ReadId,new_control,"AXIS_0"));
    return true;
}


#include "avm2_game_input_event_test.inc"
#include "avm2_game_input_hotplug_test.inc"
#include "avm2_game_input_changes_test.inc"
#include "avm2_game_input_unusable_test.inc"
#include "avm2_game_input_sampling_test.inc"
#include "avm2_game_input_cache_test.inc"

/* [GC:] EN: Create independent older/newer movie plans with the chosen ceiling.
 * RU: Создать независимые старый/новый планы с выбранным потолком API. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile profile)
{
    const avm2_test::Bytes main=film(modern_root?recent:20),sub=film(modern_root?20:recent);
    FVM_Object *root=0,*child=0;
    CHECK(fvm_context_set_avm2_api_profile(context,profile)==FVM_OK &&
        fvm_load_memory(context,&main[0],main.size())==FVM_OK && fvm_standard_install(context)==FVM_OK &&
        fvm_swf_root(context,&root)==FVM_OK && fvm_movieclip_advance(context,root,1)==FVM_OK &&
        fvm_movieclip_load_swf(context,&sub[0],sub.size(),"gameInput",&child)==FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1)==FVM_OK);
    FVM_Object *modern=modern_root?root:child,*old=modern_root?child:root;
    const bool allowed=recent>=21 && (profile==FVM_AVM2_API_AUTO || profile>=FVM_AVM2_API_FP11_8);
    FVM_Value klass,device,control;
    CHECK(classes(modern,old,allowed,klass) && event_admission(modern,old,allowed));
    if(!allowed)
    {
        return true;
    }
    FVM_ObjectRootScope class_root(context,klass.object);
    FVM_GameInputHandle first=0,second=0;
    CHECK(polling(modern,old,klass,device,control,first,second) && device_event(modern,old,klass,device));
    /* [GC:] EN: No local device/control roots; the connected cache must retain both.
     * RU: Без локальных корней; кэш подключений обязан удержать оба объекта. */
    FVM_Value retained_device,retained_control;
    CHECK(fvm_gc_collect(context,0)==FVM_OK &&
        at(modern,DeviceAt,klass,0,retained_device)==FVM_OK && retained_device.object==device.object &&
        at(modern,ControlAt,retained_device,0,retained_control)==FVM_OK && retained_control.object==control.object);
    FVM_ObjectRootScope device_root(context,device.object);
    FVM_ObjectRootScope control_root(context,control.object);
    CHECK(disconnected(modern,klass,device,control,first,second) && hotplug(modern,klass) && control_changes(modern,klass) && native_change_boundary(context) && unusable_events(modern,klass) && sampling(modern,old,klass) && cached_samples(modern,old,klass));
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
    const unsigned char versions[]={20,21,24};
    const FVM_AVM2ApiProfile profiles[]={FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_7,FVM_AVM2_API_FP11_8,FVM_AVM2_API_FP13};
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
                    std::printf("GameInput SWF%u profile=%d mode=%d modernRoot=%u %s\n",versions[v],profiles[p],modes[m],order,pass?"PASS":"FAIL");
                    ok=ok&&pass;
                    fvm_context_destroy(context);
                }
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
