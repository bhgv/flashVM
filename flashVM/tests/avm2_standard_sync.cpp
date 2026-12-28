/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF18 fixtures for Mutex, Condition and cross-worker synchronization.
 * RU: Собственные фикстуры SWF18 для Mutex, Condition и межпоточной синхронизации.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/standard_sync.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/avm1_connections.h"
#include "flashvm/exception.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include "thread_port.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Sync:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;
enum Slot
{
    Lookup = 1, Current, Create, Start, Stop, State, Set, Get, Construct0, Construct1,
    Lock, TryLock, Unlock, Wait, WaitTime, Notify, NotifyAll, Mutex, Supported, Bind, Invoke,
    MakeChannel, Send, Receive, End
};


/* EN: Emit independent root/child ABC; child mode 1 waits recursively, mode 2 retains ownership.
 * RU: Создать отдельный ABC корня/worker; режим 1 ожидает рекурсивно, режим 2 сохраняет владение. */
Bytes film(unsigned char version, int child)
{
    const char *names[] = {"getDefinitionByName","flash.utils","current","createWorker","start",
        "terminate","state","setSharedProperty","getSharedProperty","flash.system::Worker",
        "lock","tryLock","unlock","wait","notify","notifyAll","mutex","isSupported",
        "condition","waiting","result","done","channel","createMessageChannel","send","receive"};
    const unsigned int n = sizeof(names) / sizeof(*names);
    const unsigned char prefix[] = {16,0,46,0,0,0,0};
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
    const unsigned char ns[] = {3,0x16,0,0x16,2,0};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    abc.push_back(n+End);
    for (unsigned int i=1;i<n+End;++i)
    {
        const unsigned char q[] = {7,static_cast<unsigned char>(i==1?2:1),static_cast<unsigned char>(i)};
        abc.insert(abc.end(),q,q+sizeof(q));
    }
    abc.push_back(End);
    const unsigned char argc[] = {0,1,1,2,1,1,1,3,2,1,2,1,1,1,1,2,1,1,1,1,1,1,2,2,1};
    for (unsigned int i=0;i<End;++i)
    {
        abc.push_back(argc[i]);
        abc.insert(abc.end(),argc[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(n+i),0,static_cast<unsigned char>(i),0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned char code[] = {0xd0,0x40,static_cast<unsigned char>(i),0x6d,static_cast<unsigned char>(i)};
        init.insert(init.end(),code,code+sizeof(code));
    }
    if (child)
    {
        // current -> local1; mutex -> local2; lock twice; announce while holding.
        const unsigned char code[] = {0x5d,1,0x2c,10,0x46,1,1,0x66,3,0xd5,
            0xd1,0x2c,17,0x46,9,1,0xd6,
            0xd2,0x4f,11,0,0xd2,0x4f,11,0,
            0xd1,0x2c,20,0x26,0x4f,8,2};
        init.insert(init.end(),code,code+sizeof(code));
    }
    if (child==1)
    {
        // condition -> local3; result = wait(); unlock twice; send exact condition to parent.
        const unsigned char code[] = {0xd1,0x2c,19,0x46,9,1,0xd7,
            0xd1,0x2c,21,0xd3,0x46,14,0,0x4f,8,2,
            0xd2,0x4f,13,0,0xd2,0x4f,13,0,
            0xd1,0x2c,23,0x46,9,1,0xd3,0x4f,25,1,
            0xd1,0x2c,22,0x26,0x4f,8,2};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    avm2_test::body(abc,0,5,child?4:1,0,1,&init[0],init.size());
    const unsigned char lookup[]={0x5d,1,0xd1,0x46,1,1,0x48};
    const unsigned char current[]={0xd1,0x66,3,0x48};
    const unsigned char create[]={0xd1,0xd2,0x46,4,1,0x48};
    const unsigned char start[]={0xd1,0x46,5,0,0x48};
    const unsigned char stop[]={0xd1,0x46,6,0,0x48};
    const unsigned char state[]={0xd1,0x66,7,0x48};
    const unsigned char set[]={0xd1,0xd2,0xd3,0x46,8,2,0x48};
    const unsigned char get[]={0xd1,0xd2,0x46,9,1,0x48};
    const unsigned char construct0[]={0xd1,0x42,0,0x48};
    const unsigned char construct1[]={0xd1,0xd2,0x42,1,0x48};
    const unsigned char lock[]={0xd1,0x46,11,0,0x48};
    const unsigned char try_lock[]={0xd1,0x46,12,0,0x48};
    const unsigned char unlock[]={0xd1,0x46,13,0,0x48};
    const unsigned char wait[]={0xd1,0x46,14,0,0x48};
    const unsigned char wait_time[]={0xd1,0xd2,0x46,14,1,0x48};
    const unsigned char notify[]={0xd1,0x46,15,0,0x48};
    const unsigned char notify_all[]={0xd1,0x46,16,0,0x48};
    const unsigned char mutex[]={0xd1,0x66,17,0x48};
    const unsigned char supported[]={0xd1,0x66,18,0x48};
    const unsigned char bind[]={0xd1,0x66,11,0x48};
    const unsigned char invoke[]={0xd1,0x20,0x41,0,0x48};
    const unsigned char channel[]={0xd1,0xd2,0x46,24,1,0x48};
    const unsigned char send[]={0xd1,0xd2,0x46,25,1,0x48};
    const unsigned char receive[]={0xd1,0x26,0x46,26,1,0x48};
    const unsigned char *codes[]={0,lookup,current,create,start,stop,state,set,get,construct0,construct1,
        lock,try_lock,unlock,wait,wait_time,notify,notify_all,mutex,supported,bind,invoke,channel,send,receive};
    const size_t sizes[]={0,sizeof(lookup),sizeof(current),sizeof(create),sizeof(start),sizeof(stop),sizeof(state),sizeof(set),sizeof(get),
        sizeof(construct0),sizeof(construct1),sizeof(lock),sizeof(try_lock),sizeof(unlock),sizeof(wait),sizeof(wait_time),
        sizeof(notify),sizeof(notify_all),sizeof(mutex),sizeof(supported),sizeof(bind),sizeof(invoke),sizeof(channel),sizeof(send),sizeof(receive)};
    for (unsigned int i=1;i<End;++i)
    {
        avm2_test::body(abc,i,5,argc[i]+1,1,1,codes[i],sizes[i]);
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


/* EN: Create child, share identities, start, wait until child holds mutex.
 * RU: Создать worker, передать ID, запустить, дождаться владения mutex. */
bool launch(FVM_Object *root,const FVM_Value &domain,const FVM_Value &primordial,
    const FVM_Value &byte,const FVM_Value &mutex,const FVM_Value &condition,FVM_Value &worker,FVM_Value &channel)
{
    FVM_Value args[2],out;
    args[0]=domain;
    args[1]=byte;
    CHECK(call(root,Create,2,args,worker)==FVM_OK);
    args[0]=worker;
    args[1]=primordial;
    CHECK(call(root,MakeChannel,2,args,channel)==FVM_OK);
    CHECK(set(root,worker,"mutex",mutex) && set(root,worker,"condition",condition) && set(root,worker,"channel",channel));
    CHECK(call(root,Start,1,&worker,out)==FVM_OK && wait_flag(root,worker,"waiting"));
    return true;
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


/* [GC:] EN: Exercise profile boundaries, ownership, timeout, FIFO notifications, token transport and retirement.
 * RU: Проверить профили, владение, тайм-аут, FIFO, передачу ID и завершение. */
bool run(FVM_Context *c,FVM_ExecutionMode mode)
{
    const Bytes parent=film(18,0),old=film(17,0),child=film(18,1),owner=film(18,2);
    FVM_Object *root=0,*older=0;
    CHECK(fvm_load_memory(c,&parent[0],parent.size())==FVM_OK &&
        fvm_standard_install(c)==FVM_OK && fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(c,&old[0],old.size(),"legacy",&older)==FVM_OK &&
        fvm_gc_pin(c,older)==FVM_OK && fvm_movieclip_advance(c,older,1)==FVM_OK);
    FVM_Value args[3],klass,mutex,condition,domain,primordial,out,byte;
    fvm_value_string(args,"flash.concurrent::Mutex");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Supported,1,&klass,out)==FVM_OK && out.boolean);
    CHECK(fault(c,call(older,Lookup,1,args,out)));
    CHECK(fault(c,call(older,Construct0,1,&klass,out)));
    CHECK(call(root,Construct0,1,&klass,mutex)==FVM_OK && mutex.type==FVM_VALUE_OBJECT);
    CHECK(fault(c,call(older,Lock,1,&mutex,out)));
    CHECK(call(root,Bind,1,&mutex,out)==FVM_OK && fault(c,call(older,Invoke,1,&out,klass)));
    fvm_value_string(args,"flash.concurrent::Condition");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK);
    args[0]=klass;
    args[1]=mutex;
    CHECK(call(root,Construct1,2,args,condition)==FVM_OK && call(root,Mutex,1,&condition,out)==FVM_OK &&
        out.object==mutex.object);
    args[1]=condition;
    CHECK(fault(c,call(root,Construct1,2,args,out)));
    CHECK(fault(c,call(root,Unlock,1,&mutex,out)) && fault(c,call(root,Notify,1,&condition,out)) &&
        fault(c,call(root,Wait,1,&condition,out)));
    CHECK(call(root,Lock,1,&mutex,out)==FVM_OK && call(root,TryLock,1,&mutex,out)==FVM_OK && out.boolean);
    args[0]=condition;
    fvm_value_number(args+1,-2);
    CHECK(fault(c,call(root,WaitTime,2,args,out)));
    CHECK(call(root,Notify,1,&condition,out)==FVM_OK); // No stored notification / Нет сохранённого уведомления.
    fvm_value_number(args+1,0);
    CHECK(call(root,WaitTime,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    fvm_value_number(args+1,25);
    CHECK(call(root,WaitTime,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(call(root,Unlock,1,&mutex,out)==FVM_OK && call(root,Unlock,1,&mutex,out)==FVM_OK &&
        fault(c,call(root,Unlock,1,&mutex,out)));
    fvm_value_string(args,"flash.system::Worker");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Current,1,&klass,primordial)==FVM_OK);
    fvm_value_string(args,"flash.system::WorkerDomain");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Current,1,&klass,domain)==FVM_OK);
    CHECK(new_byte_array(c,3,byte)==FVM_OK);
    FVM_ObjectRootScope br(c,byte.object);
    byte_array(c,byte)->data.assign(&child[0],&child[0]+child.size());
    FVM_Value workers[3],channels[3];
    for (size_t i=0;i<3;++i)
    {
        CHECK(launch(root,domain,primordial,byte,mutex,condition,workers[i],channels[i]));
        // Acquiring after flag guarantees the child has entered the condition queue.
        CHECK(call(root,Lock,1,&mutex,out)==FVM_OK && call(root,Unlock,1,&mutex,out)==FVM_OK);
    }
    CHECK(fvm_gc_collect(c,0)==FVM_OK);
    CHECK(call(root,Lock,1,&mutex,out)==FVM_OK && call(root,Notify,1,&condition,out)==FVM_OK);
    // Inspect native FIFO under lock, rather than depending on scheduler timing.
    StandardSyncRecord *cond=standard_sync_record(*c->standard_workers,condition.object);
    StandardSyncRecord *mtx=standard_sync_record(*c->standard_workers,mutex.object);
    {
        StandardWorkerLock lock(*c->standard_workers->group);
        CHECK(cond && mtx && cond->queue.count==2 && mtx->queue.count==1 && mtx->queue.ids[0]==1);
    }
    CHECK(call(root,Unlock,1,&mutex,out)==FVM_OK && wait_flag(root,workers[0],"done"));
    CHECK(call(root,Receive,1,&channels[0],out)==FVM_OK && out.object==condition.object);
    CHECK(call(root,Lock,1,&mutex,out)==FVM_OK && call(root,NotifyAll,1,&condition,out)==FVM_OK);
    {
        StandardWorkerLock lock(*c->standard_workers->group);
        CHECK(cond->queue.count==0 && mtx->queue.count==2 && mtx->queue.ids[0]==2 && mtx->queue.ids[1]==3);
    }
    CHECK(call(root,Unlock,1,&mutex,out)==FVM_OK);
    for (size_t i=0;i<3;++i)
    {
        CHECK(wait_flag(root,workers[i],"done"));
        if (i)
        {
            CHECK(call(root,Receive,1,&channels[i],out)==FVM_OK && out.object==condition.object);
        }
        args[0]=workers[i];
        fvm_value_string(args+1,"result");
        CHECK(call(root,Get,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !out.boolean);
        CHECK(retire(root,workers[i],mode));
    }
    // A worker holding recursive mutex must prevent tryLock until actual retirement.
    byte_array(c,byte)->data.assign(&owner[0],&owner[0]+owner.size());
    FVM_Value holder,channel;
    CHECK(launch(root,domain,primordial,byte,mutex,condition,holder,channel));
    CHECK(call(root,TryLock,1,&mutex,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !out.boolean);
    CHECK(retire(root,holder,mode) && call(root,TryLock,1,&mutex,out)==FVM_OK && out.boolean);
    CHECK(call(root,Unlock,1,&mutex,out)==FVM_OK);
    // Old callers cannot import synchronization token from a worker property.
    args[0]=holder;
    fvm_value_string(args+1,"mutex");
    CHECK(fault(c,call(older,Get,2,args,out)));
    // Leave a waiting worker for root replacement to cancel/join.
    byte_array(c,byte)->data.assign(&child[0],&child[0]+child.size());
    CHECK(launch(root,domain,primordial,byte,mutex,condition,holder,channel));
    CHECK(call(root,Lock,1,&mutex,out)==FVM_OK && call(root,Unlock,1,&mutex,out)==FVM_OK);
    fvm_value_string(args,"flash.concurrent::Mutex");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK);
    for (size_t i=c->standard_workers->group->sync_count;i<StandardSyncLimit;++i)
    {
        CHECK(call(root,Construct0,1,&klass,out)==FVM_OK);
    }
    CHECK(call(root,Construct0,1,&klass,out)==FVM_OUT_OF_MEMORY);
    FVM_ObjectRootScope stale(c,mutex.object);
    CHECK(fvm_gc_unpin(c,older)==FVM_OK && fvm_load_memory(c,&parent[0],parent.size())==FVM_OK &&
        !c->standard_workers && fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fault(c,call(root,Lock,1,&mutex,out)));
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
        ok=fvm_context_create(runtime,&c)==FVM_OK && fvm_execution_set_mode(c,modes[i],0)==FVM_OK && run(c,modes[i]);
        std::printf("standard synchronization mode %d: %s\n",modes[i],ok?"PASS":"FAIL");
        fvm_context_destroy(c);
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
