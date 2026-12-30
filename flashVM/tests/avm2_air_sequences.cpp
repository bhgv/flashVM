/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original ABC regression for AIR 51 sequence members.
 * RU: Авторская проверка методов последовательностей AIR 51 через ABC.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/host_bindings.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/base_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/air.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "flashvm/movieclip.h"
#include "flashvm/property.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <limits>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"AIR sequences:%d: %s\n",__LINE__,#x); return false; } } while (0)
namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

enum Method { Start=1, EndWith, Includes, Empty, LateOne, LateZero, Read, In, Invoke, Bad, Length, Override, End };
enum Name { StartKey=1, EndKey, IncludesKey, EmptyKey, LengthKey, FirstTrait, LateKey=FirstTrait+End-1 };
const unsigned char counts[] = {0,2,2,2,1,3,2,2,2,3,1,1,1};


/* EN: Build public QName and runtime-name operations with actual guest closures.
 * RU: Собрать операции с публичным QName и динамическим именем через гостевые замыкания. */
Bytes film(unsigned char version)
{
    const char *names[] = {"startsWith","endsWith","includes","isEmpty","length",
        "StartFn","EndFn","IncludesFn","EmptyFn","LateOneFn","LateZeroFn","ReadFn","InFn",
        "InvokeFn","BadFn","LengthFn","OverrideFn"};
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
    const unsigned char start[] = {0xd1,0xd2,0x46,StartKey,1,0x48};
    const unsigned char end[] = {0xd1,0xd2,0x46,EndKey,1,0x48};
    const unsigned char includes[] = {0xd1,0xd2,0x46,IncludesKey,1,0x48};
    const unsigned char empty[] = {0xd1,0x46,EmptyKey,0,0x48};
    const unsigned char lateOne[] = {0xd1,0xd2,0xd3,0x46,LateKey,1,0x48};
    const unsigned char lateZero[] = {0xd1,0xd2,0x46,LateKey,0,0x48};
    const unsigned char read[] = {0xd1,0xd2,0x66,LateKey,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char invoke[] = {0xd1,0xd2,0xd3,0x41,1,0x48};
    const unsigned char bad[] = {0xd1,0x46,IncludesKey,0,0x48};
    const unsigned char len[] = {0xd1,0x66,LengthKey,0x48};
    const unsigned char overrideCode[] = {0x26,0x48};
    const unsigned char *code[] = {start,end,includes,empty,lateOne,lateZero,read,in,invoke,bad,len,overrideCode};
    const size_t sizes[] = {sizeof(start),sizeof(end),sizeof(includes),sizeof(empty),sizeof(lateOne),
        sizeof(lateZero),sizeof(read),sizeof(in),sizeof(invoke),sizeof(bad),sizeof(len),sizeof(overrideCode)};
    for (unsigned char i=1;i<End;++i)
    {
        body(abc,i,4,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return movie(abc,0,false,version);
}


/* [GC:] EN: Run guest code in the requesting domain. RU: Исполнить гостевой код в домене вызывающего. */
FVM_Result call(FVM_Object *clip, Method method, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size()!=1 || plan->entries[0].state.values.size()!=End)
    {
        std::fprintf(stderr,"bad plan: %p method=%d entries=%lu slots=%lu expected=%d\n",(void*)plan,method,plan?(unsigned long)plan->entries.size():0,plan && plan->entries.size()?(unsigned long)plan->entries[0].state.values.size():0,End);
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[method].object,receiver,
        counts[method],args,1024*1024,0,work,out);
}


/* EN: Construct counted values (also valid with embedded zero).
 * RU: Создать значения с длиной (включая нулевой байт). */
FVM_Value str(const char *text, size_t size=0)
{
    FVM_Value value;
    if (size)
    {
        fvm_value_string_bytes(&value,text,size);
    }
    else
    {
        fvm_value_string(&value,text);
    }
    return value;
}


/* [GC:] EN: Assert results and declared method visibility.
 * RU: Проверить результаты и видимость объявленных методов. */
bool boolean(FVM_Object *clip, Method method, const FVM_Value &receiver, const FVM_Value &arg,
             bool expected)
{
    const FVM_Value args[] = {receiver,arg};
    FVM_Value out;
    fvm_value_undefined(&out);
    FVM_Result result=call(clip,method,args,out);
    if (result != FVM_OK || out.type != FVM_VALUE_BOOLEAN || bool(out.boolean) != expected)
    {
        std::fprintf(stderr,"method=%d result=%d type=%d expected=%d\n",method,result,out.type,expected);
        return false;
    }
    return true;
}


/* EN: Assert exact error identity when a native member was denied.
 * RU: Проверить точный код исключения при запрете нативного метода. */
bool fault(FVM_Context *context, FVM_Result result, GlobalNative id=NativeReferenceError)
{
    FVM_Value error;
    if (id==NoNative && (result==FVM_NOT_FOUND || result==FVM_UNSUPPORTED))
    {
        return true;
    }
    if (result != FVM_EXCEPTION) { std::fprintf(stderr,"fault result=%d expected class=%d\n",result,id); }
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(context,&error)==FVM_OK &&
        error.type==FVM_VALUE_OBJECT && (id==NoNative || error_value_id(*error.object)==id));
    return fvm_exception_clear(context)==FVM_OK;
}


/* EN: Validate a string directly and through a runtime member name.
 * RU: Проверить строку прямым и динамическим вызовом. */
bool affix(FVM_Object *clip, Method method, const FVM_Value &receiver, const FVM_Value &needle, bool expected)
{
    CHECK(boolean(clip,method,receiver,needle,expected));
    const FVM_Value args[] = {receiver,str(method==Start?"startsWith":"endsWith"),needle};
    FVM_Value value;
    CHECK(call(clip,LateOne,args,value)==FVM_OK && value.type==FVM_VALUE_BOOLEAN && bool(value.boolean)==expected);
    return true;
}


/* [GC:] EN: Check both rooted collection types, including sparse length and loose equality.
 * RU: Проверить оба удерживаемых типа коллекций, включая разреженную длину и ==. */
bool collection(FVM_Context *context, FVM_Object *root, FVM_Object *old, const FVM_Value &value, bool exposed)
{
    CHECK(boolean(root,In,value,str("includes"),exposed));
    CHECK(boolean(root,In,value,str("isEmpty"),exposed));
    CHECK(boolean(old,In,value,str("includes"),false));
    FVM_Value out;
    const FVM_Value args[] = {value,str("includes"),str("1")};
    const bool vector=vector_value(context,value)!=0;
    CHECK(fault(context,call(old,LateOne,args,out),vector?NativeReferenceError:NoNative));
    if (!exposed)
    {
        return true;
    }
    CHECK(boolean(root,Includes,value,str("1"),true));
    CHECK(boolean(root,Includes,value,number(99),false));
    CHECK(boolean(root,Empty,value,str("unused"),false));
    const FVM_Value emptyArgs[] = {value,str("isEmpty")};
    CHECK(call(root,LateZero,emptyArgs,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !out.boolean);
    const FVM_Value extraArgs[] = {value,str("isEmpty"),number(1)};
    CHECK(fault(context,call(root,LateOne,extraArgs,out),NativeArgumentError));
    CHECK(call(root,LateOne,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(fault(context,call(root,Bad,args,out),NativeArgumentError));
    FVM_Value closure;
    CHECK(call(root,Read,args,closure)==FVM_OK && closure.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope retained(context,closure.object);
    CHECK(call(root,Length,&closure,out)==FVM_OK && out.type==FVM_VALUE_NUMBER && out.number==1);
    const FVM_Value invoke[] = {closure,value,str("1")};
    CHECK(fvm_gc_collect(context,0)==FVM_OK && call(root,Invoke,invoke,out)==FVM_OK &&
        out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(fault(context,call(old,Invoke,invoke,out)));
    return true;
}


/* [GC:] EN: Run guest SWF profiles and a Player child in the same context.
 * RU: Запустить профили SWF и дочерний Player в общем контексте. */
bool run(FVM_Context *context, FVM_AIRProfile profile, unsigned char version)
{
    const Bytes main=film(version), sub=film(43);
    FVM_Object *root=0,*old=0;
    CHECK(fvm_air_load_memory(context,profile,&main[0],main.size())==FVM_OK);
    CHECK(fvm_standard_install(context)==FVM_OK && fvm_swf_root(context,&root)==FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(context,&sub[0],sub.size(),"older",&old)==FVM_OK);
    FVM_ObjectRootScope retainedOld(context,old);
    CHECK(fvm_movieclip_advance(context,old,1)==FVM_OK);
    const bool exposed=profile==FVM_AIR_51;
    const FVM_Value text=str("abc"), args[]={text,str("startsWith"),str("a")};
    FVM_Value out;
    CHECK(fault(context,call(old,Start,args,out)));
    CHECK(fault(context,call(old,Read,args,out)));
    if (exposed)
    {
        CHECK(affix(root,Start,text,str("a"),true));
        CHECK(affix(root,EndWith,text,str("c"),true));
        CHECK(affix(root,Start,text,str("A"),false));
        CHECK(affix(root,EndWith,text,str("abcd"),false));
        CHECK(affix(root,Start,text,str(""),true) && affix(root,EndWith,str(""),str(""),true));
        CHECK(affix(root,Start,str("123"),number(12),true));
        CHECK(affix(root,Start,str("A\0B",3),str("A\0",2),true));
        CHECK(affix(root,EndWith,str("A\0B",3),str("\0B",2),true));
        CHECK(affix(root,Start,str("\xf0\x9f\x98\x80"),str("\xed\xa0\xbd"),true));
        CHECK(affix(root,EndWith,str("\xf0\x9f\x98\x80"),str("\xed\xb8\x80"),true));
        CHECK(fault(context,call(root,LateZero,args,out),NativeArgumentError));
        FVM_Value bound;
        CHECK(call(root,Read,args,bound)==FVM_OK && bound.type==FVM_VALUE_OBJECT);
        FVM_ObjectRootScope keep(context,bound.object);
        const FVM_Value invoke[]={bound,text,str("a")};
        CHECK(call(root,Invoke,invoke,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
        CHECK(fault(context,call(old,Invoke,invoke,out)));
    }
    else
    {
        CHECK(fault(context,call(root,Read,args,out)));
    }
    FVM_Object *array=0,*empty=0;
    CHECK(fvm_array_create_like(context,0,3,&array,true)==FVM_OK);
    FVM_ObjectRootScope keepArray(context,array);
    CHECK(fvm_array_store_own(context,array,2,number(1))==FVM_OK);
    CHECK(collection(context,root,old,object(array),exposed));
    FVM_Value vector;
    CHECK(new_vector(context,VectorIntType,1,false,vector)==FVM_OK);
    FVM_ObjectRootScope keepVector(context,vector.object);
    vector_value(context,vector)->elements.set(0, number(1));
    CHECK(collection(context,root,old,vector,exposed));
    CHECK(fvm_array_create_like(context,0,0,&empty,true)==FVM_OK);
    FVM_ObjectRootScope keepEmpty(context,empty);
    if (exposed)
    {
        CHECK(boolean(root,Empty,object(empty),str(""),true));
        CHECK(boolean(root,Includes,object(empty),number(1),false));
        FVM_Value emptyVector;
        CHECK(new_vector(context,VectorIntType,0,true,emptyVector)==FVM_OK);
        FVM_ObjectRootScope keepEmptyVector(context,emptyVector.object);
        CHECK(boolean(root,Empty,emptyVector,str(""),true));
        CHECK(boolean(root,Includes,emptyVector,number(1),false));
        CHECK(boolean(root,Includes,object(array),str("1"),true));
        FVM_Value undefined;
        fvm_value_undefined(&undefined);
        CHECK(boolean(root,Includes,object(array),undefined,true));
        FVM_Value nanVector;
        CHECK(new_vector(context,VectorNumberType,1,true,nanVector)==FVM_OK);
        FVM_ObjectRootScope keepNaN(context,nanVector.object);
        vector_value(context,nanVector)->elements.set(0, number(std::numeric_limits<double>::quiet_NaN()));
        CHECK(boolean(root,Includes,nanVector,vector_value(context,nanVector)->elements[0],false));
    }
    /* EN: New traits must not hide a dynamic user method in either profile.
     * RU: Новые трейты не должны скрывать динамический метод ни в одном профиле. */
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    const FVM_Value authored=plan->entries[0].state.values[Override];
    CHECK(fvm_object_set(context,array,"includes",&authored)==FVM_OK);
    CHECK(boolean(root,Includes,object(array),number(99),true));
    CHECK(boolean(old,Includes,object(array),number(99),true));
    return true;
}
}


/* EN: Exercise both engines at every supported AIR header. RU: Проверить оба движка для заголовков AIR. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const FVM_AIRProfile profiles[]={FVM_AIR_33_1,FVM_AIR_50,FVM_AIR_51};
    const unsigned char versions[]={44,50,51};
    bool ok=true;
    for (unsigned int i=0;i<6 && ok;++i)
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
        std::printf("AIR sequences SWF%u mode=%d %s\n",versions[i/2],mode,ok?"PASS":"FAIL");
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
