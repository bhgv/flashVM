/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF18 fixture for shared ByteArray across workers.
 * RU: Собственная фикстура SWF18 общей ByteArray между worker.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/standard_worker_state.hpp"
#include "../src/avm2/byte_array_shared.hpp"
#include "../src/avm2/domain_memory.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/avm1_connections.h"
#include "flashvm/exception.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include "thread_port.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "SharedBytes:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;
enum Slot
{
    Lookup=1, Current, Create, Start, Stop, State, Set, Get, ShareRead, ShareWrite,
    Cas, CasLength, Length, Position, SetPosition, MakeChannel, Send, Receive, Increment, LoadWord, WriteInt, ReadInt, WriteBytes, ReadBytes, IndexGet, IndexSet, Construct0, LoadBytes, Content, End
};


/* EN: Emit independent root and worker ABC with a CAS retry loop.
 * RU: Создать отдельные ABC корня и worker с циклом повторной CAS. */
Bytes film(unsigned char version, bool child)
{
    const char *names[]={"getDefinitionByName","flash.utils","current","createWorker","start",
        "terminate","state","setSharedProperty","getSharedProperty","flash.system::Worker",
        "shareable","atomicCompareAndSwapIntAt","atomicCompareAndSwapLength","length","position",
        "createMessageChannel","send","receive","bytes","channel","done",
        "writeInt","readInt","writeBytes","readBytes","0","loadBytes","content"};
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
    const unsigned char ns[]={3,0x16,0,0x16,2,0};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    abc.push_back(n+End);
    for (unsigned int i=1;i<n+End;++i)
    {
        const unsigned char q[]={7,static_cast<unsigned char>(i==1?2:1),static_cast<unsigned char>(i)};
        abc.insert(abc.end(),q,q+sizeof(q));
    }
    abc.push_back(End);
    const unsigned char argc[]={0,1,1,2,1,1,1,3,2,1,2,4,3,1,1,2,2,2,1,2,1,2,1,2,2,1,2,1,2,1};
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
    if (child)
    {
        // Worker current, receive bytes, run closure with 1000 increments, send same storage.
        const unsigned char seq[]={0x5d,1,0x2c,10,0x46,1,1,0x66,3,0xd5,
            0xd1,0x2c,19,0x46,9,1,0xd6,
            0xd0,0x6c,Increment,0x20,0xd2,0x25,0xe8,0x07,0x41,2,0x29,
            0xd1,0x2c,20,0x46,9,1,0xd2,0x4f,17,1,
            0xd1,0x2c,21,0x26,0x4f,8,2};
        init.insert(init.end(),seq,seq+sizeof(seq));
    }
    init.push_back(0x47);
    avm2_test::body(abc,0,6,child?3:1,0,1,&init[0],init.size());
    const unsigned char lookup[]={0x5d,1,0xd1,0x46,1,1,0x48};
    const unsigned char current[]={0xd1,0x66,3,0x48};
    const unsigned char create[]={0xd1,0xd2,0x46,4,1,0x48};
    const unsigned char start[]={0xd1,0x46,5,0,0x48};
    const unsigned char stop[]={0xd1,0x46,6,0,0x48};
    const unsigned char state[]={0xd1,0x66,7,0x48};
    const unsigned char set[]={0xd1,0xd2,0xd3,0x46,8,2,0x48};
    const unsigned char get[]={0xd1,0xd2,0x46,9,1,0x48};
    const unsigned char shared[]={0xd1,0x66,11,0x48};
    const unsigned char share[]={0xd1,0xd2,0x61,11,0x47};
    const unsigned char cas[]={0xd1,0xd2,0xd3,0x62,4,0x46,12,3,0x48};
    const unsigned char cas_length[]={0xd1,0xd2,0xd3,0x46,13,2,0x48};
    const unsigned char length[]={0xd1,0x66,14,0x48};
    const unsigned char pos[]={0xd1,0x66,15,0x48};
    const unsigned char setpos[]={0xd1,0xd2,0x61,15,0x47};
    const unsigned char channel[]={0xd1,0xd2,0x46,16,1,0x48};
    const unsigned char send[]={0xd1,0xd2,0x46,17,1,0x48};
    const unsigned char receive[]={0xd1,0x26,0x46,18,1,0x48};
    // local1 bytes, local2 remaining, local3 expected. Branches target byte zero.
    const unsigned char increment[]={0xd1,0x24,0,0x24,0xff,0x24,0xff,0x46,12,3,0xd7,
        0xd1,0x24,0,0xd3,0xd3,0xc0,0x46,12,3,0xd3,0x14,0xe7,0xff,0xff,
        0xd2,0xc1,0xd6,0xd2,0x11,0xdf,0xff,0xff,0x47};
    const unsigned char load[]={0xd1,0x37,0x48};
    const unsigned char write_int[]={0xd1,0xd2,0x46,22,1,0x48};
    const unsigned char read_int[]={0xd1,0x46,23,0,0x48};
    const unsigned char write_bytes[]={0xd1,0xd2,0x46,24,1,0x48};
    const unsigned char read_bytes[]={0xd1,0xd2,0x46,25,1,0x48};
    const unsigned char index_get[]={0xd1,0x66,26,0x48};
    const unsigned char index_set[]={0xd1,0xd2,0x61,26,0x47};
    const unsigned char construct0[]={0xd1,0x42,0,0x48};
    const unsigned char load_bytes[]={0xd1,0xd2,0x46,27,1,0x48};
    const unsigned char content[]={0xd1,0x66,28,0x48};
    const unsigned char *codes[]={0,lookup,current,create,start,stop,state,set,get,shared,share,
        cas,cas_length,length,pos,setpos,channel,send,receive,increment,load,write_int,read_int,write_bytes,read_bytes,index_get,index_set,construct0,load_bytes,content};
    const size_t sizes[]={0,sizeof(lookup),sizeof(current),sizeof(create),sizeof(start),sizeof(stop),sizeof(state),
        sizeof(set),sizeof(get),sizeof(shared),sizeof(share),sizeof(cas),sizeof(cas_length),sizeof(length),
        sizeof(pos),sizeof(setpos),sizeof(channel),sizeof(send),sizeof(receive),sizeof(increment),sizeof(load),sizeof(write_int),sizeof(read_int),sizeof(write_bytes),
        sizeof(read_bytes),sizeof(index_get),sizeof(index_set),sizeof(construct0),sizeof(load_bytes),sizeof(content)};
    for (unsigned int i=1;i<End;++i)
    {
        avm2_test::body(abc,i,6,i==Increment?4:argc[i]+1,1,1,codes[i],sizes[i]);
    }
    return avm2_test::movie(abc,0,false,version);
}


/* EN: Invoke guest closure in clip's declaring plan and active profile.
 * RU: Вызвать замыкание гостя в плане и профиле clip. */
FVM_Result call(FVM_Object *clip, Slot slot, size_t count, const FVM_Value *args, FVM_Value &out)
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


/* EN: Check and clear guest exception, preserving a clean state for next closure.
 * RU: Проверить и очистить исключение гостя для следующего замыкания. */
bool fault(FVM_Context *c,FVM_Result result)
{
    CHECK(result==FVM_EXCEPTION);
    CHECK(fvm_exception_clear(c)==FVM_OK);
    return true;
}


/* EN: Set detached property for the worker using actual guest closure.
 * RU: Установить отделённое свойство worker через замыкание гостя. */
bool set(FVM_Object *root,const FVM_Value &worker,const char *name,const FVM_Value &value)
{
    FVM_Value args[3],out;
    args[0]=worker;
    fvm_value_string(args+1,name);
    args[2]=value;
    CHECK(call(root,Set,3,args,out)==FVM_OK);
    return true;
}


/* EN: Poll a worker's boolean flag with bounded host wait.
 * RU: Опросить логическое свойство worker с ограниченным ожиданием хоста. */
bool wait_flag(FVM_Object *root,const FVM_Value &worker,const char *name)
{
    FVM_Value args[2],out;
    args[0]=worker;
    fvm_value_string(args+1,name);
    for (unsigned int i=0;i<400;++i)
    {
        CHECK(fvm_avm1_poll_connections(root->owner,0)==FVM_OK);
        CHECK(call(root,Get,2,args,out)==FVM_OK);
        if (out.type==FVM_VALUE_BOOLEAN && out.boolean)
        {
            return true;
        }
        fvm_port_thread_sleep_us(5000);
    }
    CHECK(false);
    return false;
}


/* EN: Request stop, wait for real termination, check child used the selected engine.
 * RU: Запросить остановку, дождаться завершения и проверить выбранный движок worker. */
bool retire(FVM_Object *root,const FVM_Value &worker,FVM_ExecutionMode mode)
{
    FVM_Value out;
    CHECK(call(root,Stop,1,&worker,out)==FVM_OK);
    StandardWorkerRecord *record=standard_worker_record(*root->owner->standard_workers,worker.object);
    CHECK(record);
    for (unsigned int i=0;i<400;++i)
    {
        CHECK(fvm_avm1_poll_connections(root->owner,0)==FVM_OK);
        {
            StandardWorkerLock lock(*record->group);
            if (standard_worker_phase(*record)==StandardTerminated)
            {
                CHECK(record->sandbox == (mode == FVM_EXECUTION_JIT ?
                    FVM_AVM2_LOCAL_NETWORK : FVM_AVM2_LOCAL_FILE));
                CHECK(mode==FVM_EXECUTION_JIT ? record->stats.native_entries && !record->stats.fallbacks :
                    record->stats.interpreter_entries && !record->stats.native_entries);
                return true;
            }
        }
        fvm_port_thread_sleep_us(5000);
    }
    CHECK(false);
    return false;
}


/* [GC:] EN: Use the guest Loader to replace a shared byte image with a
 * truncated movie and then recover. Both plans must retain their own versions.
 * RU: Заменить общий образ через гостевой Loader усечённым фильмом, затем
 * восстановить. Оба плана должны сохранить собственные версии. */
bool loader_pair(FVM_Context *context, unsigned char parent, unsigned char child)
{
    const Bytes main = film(parent, false);
    const Bytes nested = film(child, false);
    FVM_Object *root = 0;
    CHECK(fvm_load_memory(context, &main[0], main.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK);
    FVM_Value args[2], klass, loader, out;
    fvm_value_string(args, "flash.display::Loader");
    CHECK(call(root, Lookup, 1, args, klass) == FVM_OK && call(root, Construct0, 1, &klass, loader) == FVM_OK);
    FVM_ObjectRootScope retained(context, loader.object);
    for (unsigned int pass = 0; pass < 3; ++pass)
    {
        FVM_Value image;
        CHECK(new_byte_array(context, 3, image) == FVM_OK);
        FVM_ObjectRootScope held(context, image.object);
        const size_t size = nested.size() - (pass == 1 ? 1U : 0U);
        byte_array(context, image)->data.assign(&nested[0], &nested[0] + size);
        args[0] = image;
        fvm_value_boolean(args + 1, true);
        CHECK(call(root, ShareWrite, 2, args, out) == FVM_OK);
        args[0] = loader;
        args[1] = image;
        CHECK(call(root, LoadBytes, 2, args, out) == FVM_OK);
        {
            ByteArrayWriteAccess access(*byte_array(context, image));
            access.data()[3] = 0;
        }
        CHECK(fvm_gc_collect(context, 0) == FVM_OK);
        for (size_t tick = 0; tick < 8; ++tick)
        {
            CHECK(fvm_movieclip_advance(context, root, 1) == FVM_OK);
        }
        CHECK(call(root, Content, 1, &loader, out) == FVM_OK);
        FVM_AVM2Movie *outer = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
        CHECK(outer && outer->swf_version == parent);
        if (pass == 1)
        {
            CHECK(out.type == FVM_VALUE_NULL);
        }
        else
        {
            CHECK(out.type == FVM_VALUE_OBJECT && out.object);
            FVM_AVM2Movie *inner = fvm_avm2_domain_plan(fvm_avm2_bound_domain(out.object->resource_result.object));
            CHECK(inner && inner != outer && inner->swf_version == child);
            CHECK(call(out.object, Length, 1, &image, out) == FVM_OK && out.number == size);
        }
    }
    return true;
}


/* EN: Verify sharing, CAS contention, domain floor, detach, transport and lifecycle.
 * RU: Проверить общую память, конкуренцию CAS, минимум домена, отделение и транспорт. */
bool run(FVM_Context *c,FVM_ExecutionMode mode)
{
    const Bytes parent=film(18,false),old=film(17,false),child=film(18,true);
    FVM_Object *root=0,*older=0;
    CHECK(fvm_load_memory(c,&parent[0],parent.size())==FVM_OK &&
        fvm_standard_install(c)==FVM_OK && fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(c,&old[0],old.size(),"legacy",&older)==FVM_OK &&
        fvm_gc_pin(c,older)==FVM_OK && fvm_movieclip_advance(c,older,1)==FVM_OK);
    FVM_Value args[4],klass,domain,primordial,out,byte,shared;
    fvm_value_string(args,"flash.system::Worker");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Current,1,&klass,primordial)==FVM_OK);
    fvm_value_string(args,"flash.system::WorkerDomain");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Current,1,&klass,domain)==FVM_OK);
    CHECK(new_byte_array(c,3,byte)==FVM_OK && new_byte_array(c,3,shared)==FVM_OK);
    FVM_ObjectRootScope br(c,byte.object),sr(c,shared.object);
    byte_array(c,byte)->data.assign(&child[0],&child[0]+child.size());
    ByteArray *b=byte_array(c,shared);
    b->data.resize(1024);
    b->position=17;
    args[0]=shared;
    fvm_value_boolean(args+1,true);
    CHECK(call(root,ShareRead,1,args,out)==FVM_OK && !out.boolean);
    CHECK(fault(c,call(older,ShareRead,1,args,out)) && fault(c,call(older,ShareWrite,2,args,out)));
    CHECK(call(root,ShareWrite,2,args,out)==FVM_OK && b->shared() && b->data.empty());
    CHECK(call(root,ShareRead,1,args,out)==FVM_OK && out.boolean);
    FVM_Object *memory_domain=fvm_avm2_bound_domain(root->resource_result.object);
    FVM_Value application;
    CHECK(memory_domain && application_domain(*memory_domain,application)==FVM_OK &&
        set_domain_memory(*application.object,shared)==FVM_OK);
    args[0]=byte;
    fvm_value_boolean(args+1,true);
    CHECK(call(root,ShareWrite,2,args,out)==FVM_OK && byte_array(c,byte)->shared());
    FVM_Value workers[2],channels[2];
    for (size_t i=0;i<2;++i)
    {
        args[0]=domain;args[1]=byte;
        CHECK(call(root,Create,2,args,workers[i])==FVM_OK);
        args[0]=workers[i];args[1]=primordial;
        CHECK(call(root,MakeChannel,2,args,channels[i])==FVM_OK);
        CHECK(set(root,workers[i],"bytes",shared) && set(root,workers[i],"channel",channels[i]));
    }
    // Worker creation owns its decoded image: corrupt the shared source before start.
    {
        ByteArrayWriteAccess access(*byte_array(c,byte));
        access.data()[0]=0;
    }
    for (size_t i=0;i<2;++i)
    {
        CHECK(call(root,Start,1,&workers[i],out)==FVM_OK);
    }
    args[0]=shared;fvm_value_number(args+1,1000);
    CHECK(call(root,Increment,2,args,out)==FVM_OK);
    FVM_Value received;
    for (size_t i=0;i<2;++i)
    {
        CHECK(wait_flag(root,workers[i],"done"));
        CHECK(call(root,Receive,1,&channels[i],received)==FVM_OK && byte_array(c,received) &&
            byte_array(c,received)->shared_id()==b->shared_id());
        CHECK(call(root,Position,1,&received,out)==FVM_OK && out.number==0);
        CHECK(retire(root,workers[i],mode));
    }
    FVM_ObjectRootScope rr(c,received.object);
    fvm_value_number(args,0);
    CHECK(call(root,LoadWord,1,args,out)==FVM_OK && out.number==3000);
    CHECK(b->position==17);
    args[0]=received;fvm_value_number(args+1,1024);fvm_value_number(args+2,4);
    CHECK(fault(c,call(root,CasLength,3,args,out)));
    args[0]=shared;fvm_value_boolean(args+1,false);
    CHECK(call(root,ShareWrite,2,args,out)==FVM_OK && !b->shared() && b->data.size()==1024);
    args[0]=received;fvm_value_number(args+1,1024);fvm_value_number(args+2,4);
    CHECK(call(root,CasLength,3,args,out)==FVM_OK && out.number==1024);
    CHECK(call(root,Length,1,args,out)==FVM_OK && out.number==4 && b->data.size()==1024);
    fvm_value_number(args,0);
    CHECK(call(root,LoadWord,1,args,out)==FVM_OK && out.number==3000);
    args[0]=workers[0];fvm_value_string(args+1,"bytes");
    CHECK(fault(c,call(older,Get,2,args,out)));
    FVM_ExecutionStats stats;
    stats.struct_size=sizeof(stats);
    CHECK(fvm_execution_get_stats(c,&stats)==FVM_OK &&
        (mode==FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries));
    // Two owner-local facades of the same slot, then guarded copying to/from a local buffer.
    args[0]=workers[0];fvm_value_string(args+1,"bytes");
    FVM_Value alias,copy;
    CHECK(call(root,Get,2,args,alias)==FVM_OK && byte_array(c,alias)->shared_id()==byte_array(c,received)->shared_id());
    FVM_ObjectRootScope ar(c,alias.object);
    CHECK(new_byte_array(c,3,copy)==FVM_OK);
    FVM_ObjectRootScope cr(c,copy.object);
    args[0]=alias;fvm_value_number(args+1,0);
    CHECK(call(root,SetPosition,2,args,out)==FVM_OK);
    fvm_value_number(args+1,0x12345678);
    CHECK(call(root,WriteInt,2,args,out)==FVM_OK);
    args[0]=received;
    CHECK(call(root,ReadInt,1,args,out)==FVM_OK && out.number==0x12345678);
    fvm_value_number(args+1,0xab);
    CHECK(call(root,IndexSet,2,args,out)==FVM_OK && call(root,IndexGet,1,&alias,out)==FVM_OK && out.number==0xab);
    fvm_value_number(args+1,0);
    CHECK(call(root,SetPosition,2,args,out)==FVM_OK);
    args[1]=copy;
    CHECK(call(root,ReadBytes,2,args,out)==FVM_OK && byte_array(c,copy)->data.size()==4 &&
        byte_array(c,copy)->data[0]==0xab);
    byte_array(c,copy)->data[0]=0xcd;
    args[0]=alias;fvm_value_number(args+1,0);
    CHECK(call(root,SetPosition,2,args,out)==FVM_OK);
    args[1]=copy;
    CHECK(call(root,WriteBytes,2,args,out)==FVM_OK && call(root,IndexGet,1,&received,out)==FVM_OK && out.number==0xcd);
    CHECK(local_byte_array(c,copy)==byte_array(c,copy) && !local_byte_array(c,received));
    args[0]=copy;fvm_value_boolean(args+1,true);
    CHECK(fault(c,call(root,ShareWrite,2,args,out)));
    // Loader.loadBytes must own the admitted SWF before the source is modified.
    FVM_Value loader,load_image;
    CHECK(new_byte_array(c,3,load_image)==FVM_OK);
    FVM_ObjectRootScope image_root(c,load_image.object);
    byte_array(c,load_image)->data.assign(&parent[0],&parent[0]+parent.size());
    args[0]=load_image;fvm_value_boolean(args+1,true);
    CHECK(call(root,ShareWrite,2,args,out)==FVM_OK);
    fvm_value_string(args,"flash.display::Loader");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Construct0,1,&klass,loader)==FVM_OK);
    FVM_ObjectRootScope loader_root(c,loader.object);
    args[0]=loader;args[1]=load_image;
    CHECK(call(root,LoadBytes,2,args,out)==FVM_OK);
    {
        ByteArrayWriteAccess access(*byte_array(c,load_image));
        access.data()[0]=0;
    }
    for (size_t i=0;i<8;++i)
    {
        CHECK(fvm_movieclip_advance(c,root,1)==FVM_OK);
    }
    CHECK(call(root,Content,1,&loader,out)==FVM_OK && out.type==FVM_VALUE_OBJECT && out.object);
    CHECK(byte_array(c,load_image)->shared());
    fvm_value_boolean(args+1,true);
    // Published stable IDs are not recycled even when the facade is collected.
    for (size_t i=3;i<SharedByteLimit;++i)
    {
        CHECK(new_byte_array(c,3,args[0])==FVM_OK && call(root,ShareWrite,2,args,out)==FVM_OK);
    }
    CHECK(new_byte_array(c,3,args[0])==FVM_OK && call(root,ShareWrite,2,args,out)==FVM_OUT_OF_MEMORY);
    CHECK(fvm_gc_unpin(c,older)==FVM_OK && fvm_load_memory(c,&parent[0],parent.size())==FVM_OK &&
        !c->standard_workers && fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(call(root,Length,1,&received,out)==FVM_OK && out.number==4);
    return true;
}
}

/* EN: Run both engines with independent runtime contexts and print result.
 * RU: Запустить оба движка в независимых контекстах и вывести результат. */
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
        /* EN: Worker bytes inherit a file restriction, never the trusted host grant.
         * RU: Байты worker наследуют ограничение файлов, но не доверие хоста. */
        const FVM_AVM2LocalSandbox policy = i ? FVM_AVM2_LOCAL_TRUSTED : FVM_AVM2_LOCAL_FILE;
        ok = fvm_context_create(runtime, &c) == FVM_OK &&
            fvm_context_set_avm2_local_sandbox(c, policy) == FVM_OK &&
            fvm_execution_set_mode(c, modes[i], 0) == FVM_OK && run(c, modes[i]);
        const unsigned char versions[] = {18, 31, 32, 33};
        for (size_t v = 0; v < sizeof(versions) && ok; ++v)
        {
            ok = loader_pair(c, 33, versions[v]) && loader_pair(c, versions[v], 33);
        }
        std::printf("shared ByteArray and Loader replacements mode %d: %s\n",modes[i],ok?"PASS":"FAIL");
        fvm_context_destroy(c);
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
