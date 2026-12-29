/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original ABC AIR 51 ByteArray codecs and borrowing regression.
 * RU: Авторская проверка кодеков ByteArray AIR 51 и заимствования через ABC.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/byte_array_shared.hpp"
#include "../src/avm2/script.hpp"
#include "../src/avm2/loader.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/domain_memory.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/host_bindings.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/runtime.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/air.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstring>

#undef CHECK
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"AIR51:%d: %s\n",__LINE__,#test); return false; } } while (0)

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
    Resolve=1, Has, In, Construct, Create64, Create16, Write64, Write16, To64, To16, Pos, Length, SetPos, Bind64, BindCreate, Invoke, InvokeOne, End
};
enum Name
{
    FlashUtils=1, GetDefinition, HasOwn, Create64Key, Create16Key, Write64Key, Write16Key, To64Key, To16Key, PosKey, LengthKey, FirstTrait
};


/* EN: Build independent ABC closures; no external compiler or SWF required.
 * RU: Собрать независимые замыкания ABC, без внешнего компилятора/SWF. */
avm2_test::Bytes film(unsigned char version)
{
    const char *names[] = {
        "flash.utils",
        "getDefinitionByName",
        "hasOwnProperty",
        "createFromBase64",
        "createFromHexString",
        "writeBase64",
        "writeHexString",
        "toBase64",
        "toHexString",
        "position",
        "length",
        "ResolveFn",
        "HasFn",
        "InFn",
        "ConstructFn",
        "Create64Fn",
        "Create16Fn",
        "Write64Fn",
        "Write16Fn",
        "To64Fn",
        "To16Fn",
        "PosFn",
        "LengthFn",
        "SetPosFn",
        "Bind64Fn",
        "BindCreateFn",
        "InvokeFn",
        "InvokeOneFn"};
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
    const unsigned char counts[]={0,1,2,2,1,2,2,2,2,1,1,1,1,2,1,1,1,2};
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
    const unsigned char opResolve[]={0x5d,GetDefinition,0xd1,0x46,GetDefinition,1,0x48};
    const unsigned char opHas[]={0xd1,0xd2,0x46,HasOwn,1,0x48};
    const unsigned char opIn[]={0xd2,0xd1,0xb4,0x48};
    const unsigned char opConstruct[]={0xd1,0x42,0,0x48};
    const unsigned char opCreate64[]={0xd1,0xd2,0x46,Create64Key,1,0x48};
    const unsigned char opCreate16[]={0xd1,0xd2,0x46,Create16Key,1,0x48};
    const unsigned char opWrite64[]={0xd1,0xd2,0x46,Write64Key,1,0x48};
    const unsigned char opWrite16[]={0xd1,0xd2,0x46,Write16Key,1,0x48};
    const unsigned char opTo64[]={0xd1,0x46,To64Key,0,0x48};
    const unsigned char opTo16[]={0xd1,0x46,To16Key,0,0x48};
    const unsigned char opPos[]={0xd1,0x66,PosKey,0x48};
    const unsigned char opLength[]={0xd1,0x66,LengthKey,0x48};
    const unsigned char opSetPos[]={0xd1,0xd2,0x61,PosKey,0x47};
    const unsigned char opBind64[]={0xd1,0x66,To64Key,0x48};
    const unsigned char opBindCreate[]={0xd1,0x66,Create16Key,0x48};
    const unsigned char opInvoke[]={0xd1,0x20,0x41,0,0x48};
    const unsigned char opInvokeOne[]={0xd1,0x20,0xd2,0x41,1,0x48};
    const unsigned char *code[]={opResolve,opHas,opIn,opConstruct,opCreate64,opCreate16,opWrite64,opWrite16,opTo64,opTo16,opPos,opLength,opSetPos,opBind64,opBindCreate,opInvoke,opInvokeOne};
    const size_t sizes[]={sizeof(opResolve),sizeof(opHas),sizeof(opIn),sizeof(opConstruct),sizeof(opCreate64),sizeof(opCreate16),sizeof(opWrite64),sizeof(opWrite16),sizeof(opTo64),sizeof(opTo16),sizeof(opPos),sizeof(opLength),sizeof(opSetPos),sizeof(opBind64),sizeof(opBindCreate),sizeof(opInvoke),sizeof(opInvokeOne)};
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



/* [GC:] EN: Send a counted argument to the selected guest closure.
 * RU: Передать аргумент явной длины выбранному гостевому замыканию. */
FVM_Result apply(FVM_Object *clip, Method method, const FVM_Value &receiver, const char *input, FVM_Value &out)
{
    FVM_Value args[2];
    args[0]=receiver;
    fvm_value_string(&args[1],input);
    return call(clip,method,2,args,out);
}


/* [GC:] EN: Test method visibility, overwrite and cursor preservation, invalid
 * input and calling a captured method from another declaring domain.
 * RU: Проверить видимость, перезапись, сохранение курсора, неверный ввод
 * и вызов сохранённого метода из другого домена. */
bool run(FVM_Context *context, FVM_AIRProfile profile, unsigned char version)
{
    const avm2_test::Bytes main=film(version),sub=film(43);
    FVM_Object *root=0,*old=0;
    CHECK(fvm_air_load_memory(context,profile,&main[0],main.size())==FVM_OK);
    CHECK(fvm_standard_install(context)==FVM_OK && fvm_swf_root(context,&root)==FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(context,&sub[0],sub.size(),"older",&old)==FVM_OK);
    FVM_ObjectRootScope retained(context,old);
    CHECK(fvm_movieclip_advance(context,old,1)==FVM_OK);
    FVM_Value klass,empty,value,out;
    CHECK(resolve(root,"flash.utils::ByteArray",klass)==FVM_OK);
    FVM_ObjectRootScope keep_class(context,klass.object);
    CHECK(call(root,Construct,1,&klass,empty)==FVM_OK);
    FVM_ObjectRootScope keep_empty(context,empty.object);
    const bool exposed=profile==FVM_AIR_51;
    const char *names[]={"createFromBase64","createFromHexString","toBase64","toHexString","writeBase64","writeHexString"};
    for(size_t i=0;i<6;++i)
    {
        const FVM_Value &receiver=i<2?klass:empty;
        CHECK(present(root,In,receiver,names[i],exposed));
        CHECK(present(root,Has,receiver,names[i],exposed));
        CHECK(present(old,In,receiver,names[i],false));
        CHECK(present(old,Has,receiver,names[i],false));
    }
    CHECK(fault(context,apply(old,Create16,klass,"01",out),NativeReferenceError));
    CHECK(fault(context,call(old,To16,1,&empty,out),NativeReferenceError));
    if(!exposed)
    {
        CHECK(fault(context,call(root,Bind64,1,&empty,out),NativeReferenceError));
        return true;
    }
    CHECK(text_is(root,To64,empty,"") && text_is(root,To16,empty,""));
    CHECK(apply(root,Create64,klass,"AP+AQQ==",value)==FVM_OK);
    FVM_ObjectRootScope keep_value(context,value.object);
    CHECK(numeric(root,Pos,value,4) && numeric(root,Length,value,4));
    CHECK(text_is(root,To16,value,"00FF8041") && text_is(root,To64,value,"AP+AQQ=="));
    CHECK(at(root,SetPos,value,1,out)==FVM_OK);
    CHECK(apply(root,Write16,value,"AbcD",out)==FVM_OK && out.type==FVM_VALUE_NUMBER && out.number==2);
    CHECK(text_is(root,To16,value,"00ABCD41") && numeric(root,Pos,value,3));
    CHECK(fault(context,apply(root,Write16,value,"abc",out),NativeArgumentError));
    CHECK(fault(context,apply(root,Write64,value,"AR==",out),NativeArgumentError));
    CHECK(fault(context,apply(root,Create64,klass,"!!!!",out),NativeArgumentError));
    FVM_Value args[2];
    args[0]=value;
    fvm_value_string_bytes(&args[1],"ff\0a",4);
    CHECK(fault(context,call(root,Write16,2,args,out),NativeArgumentError));
    CHECK(text_is(root,To16,value,"00ABCD41") && numeric(root,Pos,value,3));
    CHECK(at(root,SetPos,value,6,out)==FVM_OK);
    CHECK(apply(root,Write64,value,"",out)==FVM_OK && out.number==0 && numeric(root,Length,value,4));
    CHECK(apply(root,Write64,value,"/w==",out)==FVM_OK && out.number==1);
    CHECK(text_is(root,To16,value,"00ABCD410000FF") && numeric(root,Pos,value,7));
    FVM_Value bound,creator,fresh;
    CHECK(call(root,Bind64,1,&value,bound)==FVM_OK);
    FVM_ObjectRootScope bind_root(context,bound.object);
    CHECK(call(root,BindCreate,1,&klass,creator)==FVM_OK);
    FVM_ObjectRootScope factory_root(context,creator.object);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    CHECK(apply(root,InvokeOne,creator,"aaBB",fresh)==FVM_OK);
    FVM_ObjectRootScope fresh_root(context,fresh.object);
    CHECK(text_is(root,To64,fresh,"qrs=") && numeric(root,Pos,fresh,2));
    CHECK(text_is(root,Invoke,bound,"AKvNQQAA/w=="));
    CHECK(fault(context,call(old,Invoke,1,&bound,out),NativeReferenceError));
    /* [GC:] EN: Share data while keeping each view's own cursor.
     * RU: Разделить данные между представлениями с независимыми курсорами. */
    {
        FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
        FVM_ExecutionWorkScope work(context);
        Script script(context,*plan,0,root,work);
        ByteArray *storage=byte_array(context,value);
        CHECK(storage && storage->set_shareable(script,true)==FVM_OK && storage->shared());
        CHECK(byte_array(context,empty)->attach_shared(*storage->shared_arena(),storage->shared_id())==FVM_OK);
    }
    CHECK(apply(root,Write16,empty,"aabb",out)==FVM_OK && out.number==2);
    CHECK(numeric(root,Pos,empty,2) && numeric(root,Pos,value,7));
    CHECK(text_is(root,To16,value,"AABBCD410000FF"));
    CHECK(fault(context,apply(root,Write64,empty,"AAAAA",out),NativeArgumentError));
    CHECK(text_is(root,To16,empty,"AABBCD410000FF") && numeric(root,Pos,empty,2));
    CHECK(fault(context,apply(old,InvokeOne,creator,"00",out),NativeReferenceError));
    return true;
}
}


/* EN: Both engines including pre-51 roots. RU: Оба движка и корни до AIR 51. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if(fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const FVM_AIRProfile profiles[]={FVM_AIR_33_1,FVM_AIR_50,FVM_AIR_51};
    const unsigned char versions[]={44,50,51};
    bool ok=true;
    for(unsigned int i=0;i<6 && ok;++i)
    {
        FVM_Context *context=0;
        FVM_ExecutionStats stats;
        stats.struct_size=sizeof(stats);
        const FVM_ExecutionMode mode=i%2?FVM_EXECUTION_JIT:FVM_EXECUTION_INTERPRETER;
        ok=fvm_context_create(runtime,&context)==FVM_OK && fvm_execution_set_mode(context,mode,0)==FVM_OK &&
            fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
            run(context,profiles[i/2],versions[i/2]) && fvm_gc_collect(context,0)==FVM_OK &&
            fvm_execution_get_stats(context,&stats)==FVM_OK && (mode==FVM_EXECUTION_JIT && fvm_jit_available()?
                stats.native_entries && !stats.fallbacks:stats.interpreter_entries && !stats.native_entries);
        std::printf("AIR binary text SWF%u mode=%d %s\n",versions[i/2],mode,ok?"PASS":"FAIL");
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
