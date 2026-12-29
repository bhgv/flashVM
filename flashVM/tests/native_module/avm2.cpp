/* Copyright (c) 2026 bhgv
 * [GC:] EN: Pass a real module's revocable Function to original AVM2 ABC.
 * RU: Передавать отзываемую Function реального модуля в авторский ABC AVM2.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1 /* RTLD_NOLOAD on supported POSIX loaders / RTLD_NOLOAD. */
#endif
#include "contract.h"
#include "event_callbacks.hpp"
#include "timer_callbacks.hpp"
#include "text_callbacks.hpp"
#include "../avm2_fixture.hpp"
#include "../../src/avm2/bound_method.hpp"
#include "../../src/avm2/domain_resource.hpp"
#include "../../src/avm2/host_bindings.hpp"
#include "../../src/avm2/native_lease_call.hpp"
#include "../../src/avm2/vector_value.hpp"
#include "../../src/avm1/encoding_constants.h"
#include "../../src/core/object_root_scope.hpp"
#include "../../src/core/execution_work_scope.hpp"
#include "../../src/standard/base_state.hpp"
#include "../../src/standard/movieclip_storage.hpp"
#include "flashvm/air.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include "flashvm/table.h"
#include <cstdio>
#include <cstring>
#include <dlfcn.h>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"native AVM2:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

enum Method
{
    Direct=1, StaticCall, StaticApply, LateCall, LateApply, TypeOf, IsFunction,
    Length, LateLength, LateOne, NewRegex, End
};
enum Name
{
    CallKey=1, ApplyKey, LengthKey, FunctionKey, RegExpKey, FirstTrait, LateKey=FirstTrait+End-1
};
const unsigned char counts[] = {0,3,3,3,4,4,1,1,1,2,3,2}; /* Argument counts / Число аргументов. */


/* EN: Source-only ABC exercises direct call, fixed and computed members,
 * runtime type and length; no SDK or prebuilt SWF.
 * RU: ABC из исходника проверяет прямой вызов, обычные и вычисляемые члены,
 * тип и length; без SDK или готового SWF. */
Bytes film(unsigned char version)
{
    const char *names[] = {"call","apply","length","Function","RegExp","direct","staticCall",
        "staticApply","lateCall","lateApply","typeOf","isFunction","lengthOf","lateLength","lateOne","newRegex"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,LateKey};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i=0;i<sizeof(names)/sizeof(*names);++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[] = {2,0x16,0,2,1,1,LateKey+1};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i=1;i<LateKey;++i)
    {
        const unsigned char key[] = {7,1,i};
        abc.insert(abc.end(),key,key+sizeof(key));
    }
    const unsigned char late[] = {0x1b,1};
    abc.insert(abc.end(),late,late+sizeof(late));
    abc.push_back(End);
    for (size_t i=0;i<End;++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i=1;i<End;++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(FirstTrait+i-1),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char closure[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),closure,closure+sizeof(closure));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char direct[] = {0xd1,0xd2,0xd3,0x41,1,0x48};
    const unsigned char call[] = {0xd1,0xd2,0xd3,0x46,CallKey,2,0x48};
    const unsigned char apply[] = {0xd1,0xd2,0xd3,0x46,ApplyKey,2,0x48};
    const unsigned char lateCall[] = {0xd1,0xd2,0xd3,0x62,4,0x46,LateKey,2,0x48};
    const unsigned char lateApply[] = {0xd1,0xd2,0xd3,0x62,4,0x46,LateKey,2,0x48};
    const unsigned char typeOf[] = {0xd1,0x95,0x48};
    const unsigned char isFunction[] = {0xd1,0xb2,FunctionKey,0x48};
    const unsigned char length[] = {0xd1,0x66,LengthKey,0x48};
    const unsigned char lateLength[] = {0xd1,0xd2,0x66,LateKey,0x48};
    const unsigned char lateOne[] = {0xd1,0xd2,0xd3,0x46,LateKey,1,0x48};
    const unsigned char newRegex[] = {0x60,RegExpKey,0xd1,0xd2,0x42,2,0x48};
    const unsigned char *code[] = {direct,call,apply,lateCall,lateApply,typeOf,isFunction,length,lateLength,lateOne,newRegex};
    const size_t sizes[] = {sizeof(direct),sizeof(call),sizeof(apply),sizeof(lateCall),
        sizeof(lateApply),sizeof(typeOf),sizeof(isFunction),sizeof(length),sizeof(lateLength),sizeof(lateOne),sizeof(newRegex)};
    for (unsigned char i=1;i<End;++i)
    {
        body(abc,i,5,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return movie(abc,0,false,version);
}


/* [GC:] EN: Enter the verified method from an owner root, sharing a work scope.
 * RU: Войти в проверенный метод из корня владельца с общим бюджетом работы. */
FVM_Result guest(FVM_Object *clip, Method method, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size()!=1 || plan->entries[0].state.values.size()!=End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[method].object,receiver,
        counts[method],args,1024*1024,0,work,out);
}


/* EN: Call computed members from ABC. RU: Вызвать вычисляемые члены из ABC. */
FVM_Result guest_one(FVM_Object *root, const FVM_Value *args, FVM_Value &out)
{
    return guest(root,LateOne,args,out);
}


FVM_Result guest_two(FVM_Object *root, const FVM_Value *args, FVM_Value &out)
{
    return guest(root,LateCall,args,out);
}


/* EN: Invoke timer intrinsics as Functions from ABC. RU: Вызвать утилиты таймеров из ABC. */
FVM_Result guest_direct(FVM_Object *root, const FVM_Value *args, FVM_Value &out)
{
    return guest(root,Direct,args,out);
}


FVM_Result guest_apply(FVM_Object *root, const FVM_Value *args, FVM_Value &out)
{
    return guest(root,StaticApply,args,out);
}


/* EN: Construct RegExp in ABC. RU: Создать RegExp из ABC. */
FVM_Result guest_regex(FVM_Object *root,const FVM_Value *args,FVM_Value &out)
{
    return guest(root,NewRegex,args,out);
}


/* EN: Construct a borrowed string literal. RU: Создать заимствованный литерал. */
FVM_Value text(const char *value)
{
    FVM_Value result;
    fvm_value_string(&result,value);
    return result;
}


/* EN: Verify a numeric guest result. RU: Проверить число результата ABC. */
bool answer(FVM_Object *root, Method method, const FVM_Value *args, double expected)
{
    FVM_Value out;
    fvm_value_undefined(&out);
    const FVM_Result status=guest(root,method,args,out);
    if (status!=FVM_OK || out.type!=FVM_VALUE_NUMBER || out.number!=expected)
    {
        std::fprintf(stderr,"method=%d status=%d type=%d expected=%g\n",method,status,out.type,expected);
        return false;
    }
    return true;
}


/* EN: Check error identity and clear it before the next method.
 * RU: Проверить класс исключения и очистить перед следующим методом. */
bool type_error(FVM_Context *context, FVM_Result status)
{
    FVM_Value error;
    CHECK(status==FVM_EXCEPTION && fvm_exception_get(context,&error)==FVM_OK &&
        error.type==FVM_VALUE_OBJECT && error_value_id(*error.object)==NativeTypeError);
    return fvm_exception_clear(context)==FVM_OK;
}


struct Probe
{
    FVM_Context *owner; /* Expected caller / Ожидаемый вызывающий. */
    FVM_Object *receiver; /* Expected borrowed self / Ожидаемый self. */
    FVM_Object *argument; /* Expected borrowed value / Ожидаемый аргумент. */
    unsigned int calls; /* Callback entries / Входы. */
};


/* [GC:] EN: Host lease receives the exact owner, object receiver and argument.
 * Return counted bytes using the standard C result snapshot.
 * RU: Lease хоста получает точного владельца, receiver и аргумент;
 * вернуть байты с длиной через штатный снимок результата. */
FVM_Result probe(FVM_Context *context,FVM_Object *receiver,unsigned int argc,
    const FVM_Value *argv,FVM_Value *out,void *userdata)
{
    Probe *p=static_cast<Probe *>(userdata);
    if (context!=p->owner || receiver!=p->receiver || argc!=1 ||
        argv[0].type!=FVM_VALUE_OBJECT || argv[0].object!=p->argument)
    {
        return FVM_ERROR;
    }
    ++p->calls;
    return fvm_value_string_bytes(out,"x\0y",3);
}


/* EN: Check a collection result's length, specialization and contents.
 * RU: Проверить длину, специализацию и содержимое результата. */
bool collection_values(FVM_Context *context, const FVM_Value &value, bool vector,
    const double *expected, size_t count)
{
    CHECK(value.type==FVM_VALUE_OBJECT && value.object);
    FVM_ObjectRootScope keep(context,value.object);
    VectorValue *typed=vector_value(context,value);
    CHECK(vector?(typed && typed->type==VectorIntType && typed->elements.size()==count):
        (value.object->resource_kind==FVM_RESOURCE_ARRAY && value.object->resource_result.number==count));
    for (size_t i=0;i<count;++i)
    {
        FVM_Value item;
        if (vector)
        {
            item=typed->elements[i];
        }
        else
        {
            CHECK(fvm_table_get_index(context,value.object,static_cast<unsigned long>(i),&item)==FVM_OK);
        }
        CHECK(item.type==FVM_VALUE_NUMBER && item.number==expected[i]);
    }
    return true;
}


/* [GC:] EN: Call real module functions from all existing collection visitor
 * methods using the same computed call property ABC. Keep receiver/source
 * rooted and compare exact early termination, coercion and sort results.
 * RU: Вызвать реальные функции модуля во всех существующих методах обхода
 * через вычисляемый callproperty ABC. Удерживать получателя/источник;
 * проверить ранний выход, преобразования и сортировку. */
bool collections(FVM_Object *root, State &state, FVM_Object *receiver,
    const FVM_Value &map, const FVM_Value &predicate, bool vector)
{
    FVM_Context *context=root->owner;
    FVM_Value source,out;
    const double initial[]={1,3,2}, mapped[]={41,43,42}, filtered[]={3}, ordered[]={1,2,3};
    if (vector)
    {
        CHECK(new_vector(context,VectorIntType,3,false,source)==FVM_OK);
    }
    else
    {
        FVM_Object *array=0;
        CHECK(fvm_array_create_like(context,0,3,&array,true)==FVM_OK);
        source=object(array);
    }
    FVM_ObjectRootScope keep(context,source.object);
    for (size_t i=0;i<3;++i)
    {
        if (vector)
        {
            vector_value(context,source)->elements[i]=number(initial[i]);
        }
        else
        {
            CHECK(fvm_array_store_own(context,source.object,static_cast<unsigned long>(i),number(initial[i]))==FVM_OK);
        }
    }
    state.collection=source.object;
    state.receiver=receiver;
    FVM_Value args[]={source,text("map"),map,object(receiver)};
    const unsigned int before=state.calls;
    args[3]=number(1);
    CHECK(type_error(context,guest(root,LateCall,args,out)) && state.calls==before);
    args[3]=object(receiver);
    CHECK(guest(root,LateCall,args,out)==FVM_OK && collection_values(context,out,vector,mapped,3));
    CHECK(state.calls==before+3);
    args[1]=text("forEach");
    CHECK(guest(root,LateCall,args,out)==FVM_OK && out.type==FVM_VALUE_UNDEFINED && state.calls==before+6);
    args[2]=predicate;
    args[1]=text("filter");
    CHECK(guest(root,LateCall,args,out)==FVM_OK && collection_values(context,out,vector,filtered,1));
    CHECK(state.calls==before+9);
    args[1]=text("some");
    CHECK(guest(root,LateCall,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean && state.calls==before+11);
    args[1]=text("every");
    CHECK(guest(root,LateCall,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !out.boolean && state.calls==before+12);
    CHECK(collection_values(context,source,vector,initial,3));
    if (!vector)
    {
        args[1]=text("sort");
        args[2]=map;
        args[3]=number(0);
        CHECK(guest(root,LateCall,args,out)==FVM_OK && out.type==FVM_VALUE_OBJECT && out.object==source.object &&
            collection_values(context,source,false,ordered,3) && state.calls>before+12);
    }
    CHECK(state.blocked==state.calls);
    state.receiver=0;
    state.collection=0;
    return true;
}


/* [GC:] EN: Verify real DSO invocation, no implicit arbitrary native callback,
 * primitive receiver rejection, type/arity, budgets and saved revocation.
 * RU: Проверить DSO, отсутствие неявного допуска обычных callbacks, отказ
 * primitive receiver, тип/арность, бюджеты и отзыв сохранённых функций. */
bool run(FVM_Context *context, const char *path, unsigned char version, State &state, Probe &p)
{
    const Bytes image=film(version);
    FVM_Object *root=0;
    CHECK((version==51?fvm_air_load_memory(context,FVM_AIR_51,&image[0],image.size()):
        fvm_load_memory(context,&image[0],image.size()))==FVM_OK);
    CHECK(fvm_standard_install(context)==FVM_OK && fvm_swf_root(context,&root)==FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,&state,&state.module)==FVM_OK);
    CHECK(fvm_native_module_register(state.module,1,0)==FVM_OK);
    FVM_Value function,out;
    CHECK(fvm_get_global(context,"moduleAdd",&function)==FVM_OK && function.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope saved(context,function.object);
    FVM_Value absent;
    fvm_value_undefined(&absent);
    absent.type=FVM_VALUE_NULL;
    FVM_Object *array=0,*receiver=0;
    CHECK(fvm_array_create_like(context,0,1,&array,true)==FVM_OK);
    FVM_ObjectRootScope keep_array(context,array);
    CHECK(fvm_array_store_own(context,array,0,number(2))==FVM_OK);
    CHECK(fvm_object_create(context,&receiver)==FVM_OK);
    FVM_ObjectRootScope keep_receiver(context,receiver);
    const FVM_Value direct[]={function,absent,number(2)};
    const FVM_Value applied[]={function,object(receiver),object(array)};
    const FVM_Value late_call[]={function,text("call"),object(receiver),number(2)};
    const FVM_Value late_apply[]={function,text("apply"),object(receiver),object(array)};
    CHECK(answer(root,Direct,direct,42));
    CHECK(answer(root,StaticCall,direct,42));
    CHECK(answer(root,StaticApply,applied,42));
    CHECK(answer(root,LateCall,late_call,42));
    CHECK(answer(root,LateApply,late_apply,42));
    CHECK(state.calls==5 && state.blocked==5);
    CHECK(guest(root,TypeOf,&function,out)==FVM_OK && out.type==FVM_VALUE_STRING &&
        fvm_value_string_size(&out)==8 && !std::memcmp(out.string,"function",8));
    CHECK(guest(root,IsFunction,&function,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(answer(root,Length,&function,0));
    const FVM_Value length[]={function,text("length")};
    CHECK(answer(root,LateLength,length,0));
    const FVM_Value primitive[]={function,number(1),number(2)};
    CHECK(type_error(context,guest(root,Direct,primitive,out)));
    CHECK(state.calls==5);
    {
        FVM_ExecutionWorkScope work(context);
        CHECK(invoke_native_lease(context,function.object,absent,1,direct+2,
            sizeof(FVM_Value),0,work,out)==FVM_OUT_OF_MEMORY);
        CHECK(invoke_native_lease(context,function.object,absent,1,direct+2,
            1024,FVM_AVM1_MAX_SCRIPT_DEPTH,work,out)==FVM_ERROR);
    }
    CHECK(state.calls==5);
    p.owner=context;
    p.receiver=receiver;
    p.argument=array;
    p.calls=0;
    FVM_NativeLease lease=0;
    CHECK(fvm_register_function(context,"unleased",probe,&p)==FVM_OK);
    FVM_Value ordinary;
    CHECK(fvm_get_global(context,"unleased",&ordinary)==FVM_OK && ordinary.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope keep_ordinary(context,ordinary.object);
    const FVM_Value not_admitted[]={ordinary,object(receiver),object(array)};
    CHECK(type_error(context,guest(root,Direct,not_admitted,out)) && p.calls==0);
    CHECK(fvm_native_lease_register(context,"leased",6,probe,&p,0,&lease)==FVM_OK);
    FVM_Value imported;
    CHECK(fvm_get_global(context,"leased",&imported)==FVM_OK && imported.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope keep_imported(context,imported.object);
    const FVM_Value admitted[]={imported,object(receiver),object(array)};
    CHECK(guest(root,Direct,admitted,out)==FVM_OK && out.type==FVM_VALUE_STRING &&
        fvm_value_string_size(&out)==3 && !std::memcmp(out.string,"x\0y",3) && p.calls==1);
    CHECK(fvm_native_lease_revoke(context,lease)==FVM_OK);
    CHECK(guest(root,Direct,admitted,out)==FVM_NOT_FOUND && p.calls==1);
    const FVM_Value unleased_map[]={object(array),text("map"),ordinary,object(receiver)};
    CHECK(type_error(context,guest(root,LateCall,unleased_map,out)) && p.calls==1);
    CHECK(fvm_native_module_register(state.module,0,0)==FVM_OK);
    FVM_Value predicate;
    CHECK(fvm_get_global(context,"moduleSecond",&predicate)==FVM_OK && predicate.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope keep_predicate(context,predicate.object);
    CHECK(collections(root,state,receiver,function,predicate,false));
    if (version>=10)
    {
        CHECK(collections(root,state,receiver,function,predicate,true));
    }
    CHECK(event_callbacks(root,state,predicate,guest_one,guest_two));
    CHECK(timer_callbacks(root,state,function,guest_direct,guest_apply));
    CHECK(text_callbacks(root,state,predicate,guest_two,guest_regex));
    const unsigned int completed=state.calls;
    CHECK(fvm_native_module_close(state.module)==FVM_OK);
    state.module=0;
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
#ifdef RTLD_NOLOAD
    CHECK(!dlopen(path,RTLD_NOLOAD | RTLD_NOW));
#endif
    CHECK(guest(root,IsFunction,&function,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(guest(root,Direct,direct,out)==FVM_NOT_FOUND && state.calls==completed);
    CHECK(guest(root,StaticApply,applied,out)==FVM_NOT_FOUND && state.calls==completed);
    const FVM_Value revoked_map[]={object(array),text("map"),function,object(receiver)};
    CHECK(guest(root,LateCall,revoked_map,out)==FVM_NOT_FOUND && state.calls==completed);
    CHECK(revoked_event_callback(root,state,predicate,guest_two));
    CHECK(revoked_timer_callbacks(root,state));
    CHECK(revoked_text_callback(root,state,predicate,guest_two));
    return true;
}
}


/* EN: Run Player and AIR contexts in supported actual modes; outer host closes
 * any handle on failure while borrowed state is alive.
 * RU: Проверить Player и AIR в доступных движках; внешний хост при отказе
 * закрывает handle, пока заимствованное состояние ещё живо. */
int main(int argc,char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (argc!=2 || fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    bool ok=true;
    for (unsigned int i=0;i<6 && ok;++i)
    {
        const FVM_ExecutionMode mode=i%2?FVM_EXECUTION_JIT:FVM_EXECUTION_INTERPRETER;
        if (mode==FVM_EXECUTION_JIT && !fvm_jit_available())
        {
            continue;
        }
        State state;
        Probe p={0,0,0,0};
        std::memset(&state,0,sizeof(state));
        state.close=fvm_native_module_close;
        FVM_Context *context=0;
        FVM_ExecutionStats stats;
        stats.struct_size=sizeof(stats);
        const unsigned char version=i<2?9:i<4?10:51;
        ok=fvm_context_create(runtime,&context)==FVM_OK &&
            fvm_execution_set_mode(context,mode,0)==FVM_OK &&
            fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK &&
            run(context,argv[1],version,state,p) && fvm_execution_get_stats(context,&stats)==FVM_OK &&
            (mode==FVM_EXECUTION_JIT?stats.native_entries && !stats.fallbacks:
                stats.interpreter_entries && !stats.native_entries);
        if (context)
        {
            fvm_context_destroy(context);
        }
        if (state.module && fvm_native_module_close(state.module)!=FVM_OK)
        {
            ok=false;
        }
        std::printf("Native AVM2 SWF%u mode=%d callbacks=%u blocked=%u %s\n",
            version,mode,state.calls,state.blocked,ok?"PASS":"FAIL");
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
