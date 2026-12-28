/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original mixed-domain test of FP11.5 local ByteArray CAS semantics.
 * RU: Собственный тест CAS локальной ByteArray FP11.5 в смешанных доменах.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/domain_memory.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CAS:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;
enum Slot
{
    CasInt=1, CasLength, Capture, Invoke, Has, In, Write, Wrong, End
};


/* EN: Construct independent ABC closures for both operations and reflective access.
 * RU: Построить независимые ABC-замыкания обеих операций и рефлексии. */
Bytes film(unsigned char version)
{
    const char *names[]={"atomicCompareAndSwapIntAt","atomicCompareAndSwapLength","hasOwnProperty"};
    const unsigned int n=sizeof(names)/sizeof(*names);
    const unsigned char prefix[]={16,0,46,0,0,0,0};
    Bytes abc(prefix,prefix+sizeof(prefix));
    abc.push_back(n+End);
    for (size_t i=0;i<n;++i)
    {
        avm2_test::string(abc,names[i]);
    }
    for (unsigned int i=1;i<End;++i)
    {
        char label[32];
        std::sprintf(label,"closure%u",i);
        avm2_test::string(abc,label);
    }
    const unsigned char ns[]={2,0x16,0,0};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    abc.push_back(n+End);
    for (unsigned int i=1;i<n+End;++i)
    {
        const unsigned char q[]={7,1,static_cast<unsigned char>(i)};
        abc.insert(abc.end(),q,q+sizeof(q));
    }
    abc.push_back(End);
    const unsigned char argc[]={0,4,3,1,4,1,1,2,1};
    for (unsigned int i=0;i<End;++i)
    {
        abc.push_back(argc[i]);
        abc.insert(abc.end(),argc[i]+3,0);
    }
    const unsigned char script[]={0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned char trait[]={static_cast<unsigned char>(n+i),0,static_cast<unsigned char>(i),0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned char code[]={0xd0,0x40,static_cast<unsigned char>(i),0x6d,static_cast<unsigned char>(i)};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    avm2_test::body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char cas[]={0xd1,0xd2,0xd3,0x62,4,0x46,1,3,0x48};
    const unsigned char length[]={0xd1,0xd2,0xd3,0x46,2,2,0x48};
    const unsigned char capture[]={0xd1,0x66,1,0x48};
    const unsigned char invoke[]={0xd1,0x20,0xd2,0xd3,0x62,4,0x41,3,0x48};
    const unsigned char has[]={0xd1,0x2c,1,0x46,3,1,0x48};
    const unsigned char in[]={0x2c,1,0xd1,0xb4,0x48};
    const unsigned char write[]={0xd1,0xd2,0x61,1,0x47};
    const unsigned char wrong[]={0xd1,0x46,2,0,0x48};
    avm2_test::body(abc,CasInt,5,5,1,1,cas,sizeof(cas));
    avm2_test::body(abc,CasLength,3,4,1,1,length,sizeof(length));
    avm2_test::body(abc,Capture,1,2,1,1,capture,sizeof(capture));
    avm2_test::body(abc,Invoke,5,5,1,1,invoke,sizeof(invoke));
    avm2_test::body(abc,Has,2,2,1,1,has,sizeof(has));
    avm2_test::body(abc,In,2,2,1,1,in,sizeof(in));
    avm2_test::body(abc,Write,2,3,1,1,write,sizeof(write));
    avm2_test::body(abc,Wrong,1,2,1,1,wrong,sizeof(wrong));
    return avm2_test::movie(abc,0,false,version);
}


/* EN: Invoke a rooted closure with the declaring caller's effective API profile.
 * RU: Вызвать удерживаемое замыкание с эффективным профилем его домена. */
FVM_Result call(FVM_Object *clip,Slot slot,size_t count,const FVM_Value *args,FVM_Value &out)
{
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size()!=1 || plan->entries[0].state.values.size()!=End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[slot].object,receiver,count,args,1024*1024,0,work,out);
}


/* EN: Verify exact exception ID and reset pending error.
 * RU: Проверить точный ID исключения и очистить ошибку. */
bool fault(FVM_Context *context,FVM_Result result,int expected)
{
    FVM_Value error,id;
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(context,&error)==FVM_OK &&
        error.type==FVM_VALUE_OBJECT && fvm_object_get(context,error.object,"errorID",&id)==FVM_OK &&
        id.type==FVM_VALUE_NUMBER && id.number==expected);
    CHECK(fvm_exception_clear(context)==FVM_OK);
    return true;
}


/* EN: Verify original return value as signed int, not a Boolean.
 * RU: Проверить прежнее значение как int, а не Boolean. */
bool number(const FVM_Value &value,double expected)
{
    return value.type==FVM_VALUE_NUMBER && value.number==expected;
}


/* [GC:] EN: Check both operations on a local ByteArray, snapshots, cursor, resize limits,
 * signed coercion and old-profile denial including a captured method.
 * RU: Проверить обе операции локальной ByteArray, снимки, курсор, предел размера,
 * приведение int и отказ старому профилю, в том числе захваченному методу. */
bool run(FVM_Context *c,FVM_ExecutionMode mode)
{
    const Bytes parent=film(18),old=film(17);
    FVM_Object *root=0,*older=0;
    CHECK(fvm_load_memory(c,&parent[0],parent.size())==FVM_OK &&
        fvm_standard_install(c)==FVM_OK && fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(c,&old[0],old.size(),"legacy",&older)==FVM_OK &&
        fvm_gc_pin(c,older)==FVM_OK && fvm_movieclip_advance(c,older,1)==FVM_OK);
    FVM_Value value,args[4],out,bound;
    CHECK(new_byte_array(c,3,value)==FVM_OK);
    FVM_ObjectRootScope br(c,value.object);
    ByteArray &b=*byte_array(c,value);
    const int32_t initial[]={-32,0x12345678};
    const unsigned char *data=reinterpret_cast<const unsigned char *>(initial);
    b.data.assign(data,data+sizeof(initial));
    b.position=6;
    b.little=false;
    args[0]=value;
    fvm_value_number(args+1,0);
    fvm_value_number(args+2,-32);
    fvm_value_number(args+3,4294967295.0); // ToInt32 -> -1.
    CHECK(call(root,Has,1,args,out)==FVM_OK && out.boolean && call(root,In,1,args,out)==FVM_OK && out.boolean);
    CHECK(call(older,Has,1,args,out)==FVM_OK && !out.boolean && call(older,In,1,args,out)==FVM_OK && !out.boolean);
    CHECK(fault(c,call(older,CasInt,4,args,out),1069) && fault(c,call(older,Capture,1,args,out),1069));
    CHECK(fault(c,call(root,Wrong,1,args,out),1063));
    CHECK(call(root,Capture,1,args,bound)==FVM_OK && bound.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope bound_root(c,bound.object);
    args[0]=bound;
    CHECK(fault(c,call(older,Invoke,4,args,out),1069));
    CHECK(call(root,Invoke,4,args,out)==FVM_OK && number(out,-32));
    args[0]=value;
    CHECK(call(root,CasInt,4,args,out)==FVM_OK && number(out,-1) && b.position==6 && !b.little);
    const int32_t after[]={-1,0x12345678};
    CHECK(!std::memcmp(b.data.begin(),after,sizeof(after)));
    // Native word layout is independent of the ByteArray's stream endian.
    b.little=true;
    fvm_value_number(args+1,4);
    fvm_value_number(args+2,0x12345678);
    fvm_value_number(args+3,-2147483648.0);
    CHECK(call(root,CasInt,4,args,out)==FVM_OK && number(out,0x12345678) && b.position==6);
    const int32_t changed[]={-1,static_cast<int32_t>(-2147483647-1)};
    CHECK(!std::memcmp(b.data.begin(),changed,sizeof(changed)));
    fvm_value_number(args+1,-4);
    CHECK(fault(c,call(root,CasInt,4,args,out),2004));
    fvm_value_number(args+1,1);
    CHECK(fault(c,call(root,CasInt,4,args,out),2004));
    fvm_value_number(args+1,8);
    CHECK(fault(c,call(root,CasInt,4,args,out),1506));
    CHECK(b.data.size()==8 && b.position==6 && !std::memcmp(b.data.begin(),changed,sizeof(changed)));
    fvm_value_number(args+1,7);
    fvm_value_number(args+2,10);
    CHECK(fault(c,call(older,CasLength,3,args,out),1069));
    CHECK(call(root,CasLength,3,args,out)==FVM_OK && number(out,8) && b.data.size()==8);
    fvm_value_number(args+1,8);
    CHECK(call(root,CasLength,3,args,out)==FVM_OK && number(out,8) && b.data.size()==10 &&
        b.position==6 && b.data[8]==0 && b.data[9]==0 && !std::memcmp(b.data.begin(),changed,sizeof(changed)));
    fvm_value_number(args+1,10);
    fvm_value_number(args+2,-1);
    CHECK(fault(c,call(root,CasLength,3,args,out),1506) && b.position==6 && b.data.size()==10);
    fvm_value_number(args+2,2147483647);
    CHECK(call(root,CasLength,3,args,out)==FVM_OUT_OF_MEMORY && b.data.size()==10 && b.position==6);
    fvm_value_number(args+2,4);
    CHECK(call(root,CasLength,3,args,out)==FVM_OK && number(out,10) && b.data.size()==4 && b.position==4);
    fvm_value_number(args+1,0);
    fvm_value_number(args+2,1);
    CHECK(fault(c,call(root,Write,2,args,out),1074) && fault(c,call(older,Write,2,args,out),1056));
    // An attached domainMemory subscription prohibits shrinking below its minimum.
    b.data.resize(1024);
    FVM_Object *domain=fvm_avm2_bound_domain(root->resource_result.object);
    CHECK(domain && set_domain_memory(*domain,value)==FVM_OK);
    fvm_value_number(args+1,1024);
    fvm_value_number(args+2,4);
    CHECK(fault(c,call(root,CasLength,3,args,out),1506) && b.data.size()==1024);
    CHECK(fvm_gc_collect(c,0)==FVM_OK);
    FVM_ExecutionStats stats;
    stats.struct_size=sizeof(stats);
    CHECK(fvm_execution_get_stats(c,&stats)==FVM_OK &&
        (mode==FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries));
    CHECK(fvm_gc_unpin(c,older)==FVM_OK);
    return true;
}
}


/* EN: Run both modes in fresh contexts, reporting exact engine outcome.
 * RU: Запустить оба режима в новых контекстах, вывести результат каждого. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for (size_t i=0;i<2 && ok;++i)
    {
        if (i && !fvm_jit_available())
        {
            break;
        }
        FVM_Context *c=0;
        ok=fvm_context_create(runtime,&c)==FVM_OK && fvm_execution_set_mode(c,modes[i],0)==FVM_OK && run(c,modes[i]);
        std::printf("ByteArray local CAS mode %d: %s\n",modes[i],ok?"PASS":"FAIL");
        fvm_context_destroy(c);
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
