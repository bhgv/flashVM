/* Copyright (c) 2026 bhgv
 * [GC:] EN: Independent parent/child SWF fixtures for standard Worker lifecycle and transport.
 * RU: Независимые SWF родителя и потомка для цикла жизни и транспорта Worker.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/native_library.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/avm2/standard_message_channel.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/avm1_connections.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "thread_port.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Worker:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;
enum Slot
{
    Lookup = 1, Current, Domain, Create, Start, Stop, State, Primordial, List, Set, Get,
    Has, Bind, Invoke, Listen, Received, Constant, Supported, EventConstant,
    MakeChannel, Send, SendLimit, Receive, ReceiveBlock, Close, Available, ChannelConstant,
    ChannelEventConstant, ChannelStateConstant, ChannelListen, ChannelReceived, BindSend, StateListen, StateReceived, End
};

/* EN: One original ABC, with dynamic named-class lookup to test older callers as well.
 * RU: Один собственный ABC, с динамическим поиском классов для старых вызывающих. */
Bytes film(unsigned char version, int child)
{
    const char *names[] = {"getDefinitionByName","flash.utils","current","createWorker","start",
        "terminate","state","isPrimordial","listWorkers","setSharedProperty","getSharedProperty",
        "hasOwnProperty","flash.system::Worker","flash.system::WorkerDomain","payload",
        "answer","child","addEventListener","workerState","eventCount","flash.system::WorkerState","target","RUNNING","isSupported","flash.events::Event","WORKER_STATE",
        "createMessageChannel","send","receive","close","messageAvailable","flash.system::MessageChannelState",
        "OPEN","CHANNEL_MESSAGE","CHANNEL_STATE","channelMessage","channelState","incoming","outgoing","notice",
        "flash.system::MessageChannel","waiting","stateNotice"};
    const unsigned int names_count = sizeof(names) / sizeof(*names);
    const unsigned char prefix[] = {16,0,46,0,0,0,0};
    Bytes abc(prefix,prefix+sizeof(prefix));
    abc.push_back(names_count+End);
    for (size_t i=0;i<names_count;++i) avm2_test::string(abc,names[i]);
    for (unsigned int i=1;i<End;++i)
    {
        char label[32];
        std::sprintf(label,"closure%u",i);
        avm2_test::string(abc,label);
    }
    const unsigned char ns[] = {3,0x16,0,0x16,2,0};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    abc.push_back(names_count+End);
    for (unsigned int i=1;i<names_count+End;++i)
    {
        const unsigned char q[] = {7,static_cast<unsigned char>(i==1?2:1),static_cast<unsigned char>(i)};
        abc.insert(abc.end(),q,q+sizeof(q));
    }
    abc.push_back(End);
    const unsigned char argc[] = {0,1,1,1,2,1,1,1,1,1,3,2,2,1,1,2,1,1,1,1,2,2,3,1,1,1,1,1,1,1,2,1,1,2,1};
    for (unsigned int i=0;i<End;++i)
    {
        abc.push_back(argc[i]);
        abc.insert(abc.end(),argc[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned int i=1;i<End;++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(names_count+i),0,static_cast<unsigned char>(i),0,0};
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
    if (child == 1)
    {
        // Worker.current.setSharedProperty("answer", Worker.current.getSharedProperty("payload"))
        const unsigned char code[] = {0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,16,
            0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,15,0x46,11,1,0x4f,10,2,
            // Worker.current.setSharedProperty("child", Worker.current.isPrimordial)
            0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,17,0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x66,8,0x4f,10,2};
        init.insert(init.end(),code,code+sizeof(code));
    }
    if (child >= 2)
    {
        // Worker.current.setSharedProperty("waiting",true); echo three packets and close.
        const unsigned char code[] = {0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,42,0x26,0x4f,10,2,
            0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,38,0x46,11,1,0xd5,
            0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,39,0x46,11,1,0xd6,
            0xd2,0xd1,0x26,0x46,29,1,0x4f,28,1,
            0xd2,0xd1,0x26,0x46,29,1,0x24,1,0x4f,28,2,
            0xd2,0xd1,0x26,0x46,29,1,0x24,1,0x4f,28,2,
            0xd2,0x4f,30,0};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    avm2_test::body(abc,0,5,child>=2?3:1,0,1,&init[0],init.size());
    const unsigned char lookup[]={0x5d,1,0xd1,0x46,1,1,0x48};
    const unsigned char current[]={0xd1,0x66,3,0x48};
    const unsigned char create[]={0xd1,0xd2,0x46,4,1,0x48};
    const unsigned char start[]={0xd1,0x46,5,0,0x48};
    const unsigned char stop[]={0xd1,0x46,6,0,0x48};
    const unsigned char state[]={0xd1,0x66,7,0x48};
    const unsigned char primordial[]={0xd1,0x66,8,0x48};
    const unsigned char list[]={0xd1,0x46,9,0,0x48};
    const unsigned char set[]={0xd1,0xd2,0xd3,0x46,10,2,0x48};
    const unsigned char get[]={0xd1,0xd2,0x46,11,1,0x48};
    const unsigned char has[]={0xd1,0xd2,0x46,12,1,0x48};
    const unsigned char bind[]={0xd1,0x66,5,0x48};
    const unsigned char invoke[]={0xd1,0x20,0x41,0,0x48};
    const unsigned char listen[]={0xd1,0x2c,19,0xd2,0x4f,18,2,0x47};
    // Event callback: event.target.setSharedProperty("eventCount", event.target.state).
    const unsigned char received[]={0xd1,0x66,22,0x2c,20,0xd1,0x66,22,0x66,7,0x4f,10,2,0x47};
    const unsigned char constant[]={0xd1,0x66,23,0x48};
    const unsigned char supported[]={0xd1,0x66,24,0x48};
    const unsigned char event_constant[]={0xd1,0x66,26,0x48};
    const unsigned char make_channel[]={0xd1,0xd2,0x46,27,1,0x48};
    const unsigned char send[]={0xd1,0xd2,0x46,28,1,0x48};
    const unsigned char send_limit[]={0xd1,0xd2,0xd3,0x46,28,2,0x48};
    const unsigned char receive[]={0xd1,0x46,29,0,0x48};
    const unsigned char receive_block[]={0xd1,0x26,0x46,29,1,0x48};
    const unsigned char close[]={0xd1,0x46,30,0,0x48};
    const unsigned char available[]={0xd1,0x66,31,0x48};
    const unsigned char channel_constant[]={0xd1,0x66,33,0x48};
    const unsigned char channel_event_constant[]={0xd1,0x66,34,0x48};
    const unsigned char channel_state_constant[]={0xd1,0x66,35,0x48};
    const unsigned char channel_listen[]={0xd1,0x2c,36,0xd2,0x4f,18,2,0x47};
    const unsigned char channel_received[]={0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,40,0xd1,0x66,22,0x66,7,0x4f,10,2,0x47};
    const unsigned char bind_send[]={0xd1,0x66,28,0x48};
    const unsigned char state_listen[]={0xd1,0x2c,37,0xd2,0x4f,18,2,0x47};
    const unsigned char state_received[]={0x5d,1,0x2c,13,0x46,1,1,0x66,3,0x2c,43,0xd1,0x66,22,0x66,7,0x4f,10,2,0x47};
    const unsigned char *codes[]={0,lookup,current,current,create,start,stop,state,primordial,list,set,get,has,bind,invoke,listen,received,constant,supported,event_constant,make_channel,send,send_limit,receive,receive_block,close,available,channel_constant,channel_event_constant,channel_state_constant,channel_listen,channel_received,bind_send,state_listen,state_received};
    const size_t sizes[]={0,sizeof(lookup),sizeof(current),sizeof(current),sizeof(create),sizeof(start),sizeof(stop),sizeof(state),sizeof(primordial),sizeof(list),sizeof(set),sizeof(get),sizeof(has),sizeof(bind),sizeof(invoke),sizeof(listen),sizeof(received),sizeof(constant),sizeof(supported),sizeof(event_constant),sizeof(make_channel),sizeof(send),sizeof(send_limit),sizeof(receive),sizeof(receive_block),sizeof(close),sizeof(available),sizeof(channel_constant),sizeof(channel_event_constant),sizeof(channel_state_constant),sizeof(channel_listen),sizeof(channel_received),sizeof(bind_send),sizeof(state_listen),sizeof(state_received)};
    for (unsigned int i=1;i<End;++i)
        avm2_test::body(abc,i,5,argc[i]+1,1,1,codes[i],sizes[i]);
    return avm2_test::movie(abc,0,false,version);
}

/* EN: Invoke a closure in its declaring plan, keeping the caller profile.
 * RU: Вызвать замыкание в плане объявления с его профилем. */
FVM_Result call(FVM_Object *clip, Slot slot, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size()!=1 || plan->entries[0].state.values.size()!=End) return FVM_ERROR;
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[slot].object,receiver,count,args,1024*1024,0,work,out);
}

bool str(const FVM_Value &v,const char *s)
{
    return v.type==FVM_VALUE_STRING && fvm_value_string_size(&v)==std::strlen(s) && !std::memcmp(v.string,s,std::strlen(s));
}
bool fault(FVM_Context *c,FVM_Result result,int expected)
{
    FVM_Value error,id;
    CHECK(result==FVM_EXCEPTION && fvm_exception_get(c,&error)==FVM_OK && error.type==FVM_VALUE_OBJECT &&
        fvm_object_get(c,error.object,"errorID",&id)==FVM_OK && id.type==FVM_VALUE_NUMBER && id.number==expected);
    CHECK(fvm_exception_clear(c)==FVM_OK);
    return true;
}
bool run(FVM_Context *c, FVM_ExecutionMode mode)
{
    const Bytes parent=film(17,false), old=film(16,false), child=film(17,true);
    FVM_Object *root=0,*older=0;
    CHECK(fvm_load_memory(c,&parent[0],parent.size())==FVM_OK &&
        fvm_standard_install(c)==FVM_OK && fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(c,&old[0],old.size(),"old",&older)==FVM_OK &&
        fvm_gc_pin(c,older)==FVM_OK && fvm_movieclip_advance(c,older,1)==FVM_OK);
    FVM_Value args[3], klass, domain, primordial, worker, out;
    fvm_value_string(args,"flash.system::Worker");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && klass.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope kr(c,klass.object);
    CHECK(call(root,Current,1,&klass,primordial)==FVM_OK && primordial.type==FVM_VALUE_OBJECT);
    CHECK(call(root,Primordial,1,&primordial,out)==FVM_OK && out.boolean);
    CHECK(call(root,Supported,1,&klass,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(fault(c,call(older,Current,1,&klass,out),1069));
    CHECK(call(older,Lookup,1,args,out)==FVM_EXCEPTION && fvm_exception_clear(c)==FVM_OK);
    fvm_value_string(args,"flash.system::WorkerState");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Constant,1,&klass,out)==FVM_OK && str(out,"running"));
    fvm_value_string(args,"flash.events::Event");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,EventConstant,1,&klass,out)==FVM_OK && str(out,"workerState"));
    fvm_value_string(args,"flash.system::WorkerDomain");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Domain,1,&klass,domain)==FVM_OK && domain.type==FVM_VALUE_OBJECT);
    CHECK(call(root,List,1,&domain,out)==FVM_OK && vector_value(c,out) && vector_value(c,out)->type==VectorStandardWorkerType &&
        vector_value(c,out)->elements.size()==1 && vector_value(c,out)->elements[0].object==primordial.object);
    FVM_Value byte;
    CHECK(new_byte_array(c,3,byte)==FVM_OK);
    FVM_ObjectRootScope br(c,byte.object);
    ByteArray *b=byte_array(c,byte);
    b->data.assign(&child[0],&child[0]+child.size());
    args[0]=domain; args[1]=byte;
    CHECK(call(root,Create,2,args,worker)==FVM_OK && worker.type==FVM_VALUE_OBJECT);
    b->data.clear(); // Child must execute copied SWF, not this source.
    CHECK(fault(c,call(root,Create,2,args,out),2004));
    CHECK(call(root,State,1,&worker,out)==FVM_OK && str(out,"new"));
    args[0]=worker; fvm_value_string(args+1,"payload"); const char payload[]={'a',0,'b'};
    CHECK(fvm_value_string_bytes(args+2,payload,sizeof(payload))==FVM_OK && call(root,Set,3,args,out)==FVM_OK);
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    args[0]=worker; args[1]=plan->entries[0].state.values[Received];
    CHECK(call(root,Listen,2,args,out)==FVM_OK);
    CHECK(call(root,Bind,1,&worker,out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope bound(c,out.object);
    CHECK(fault(c,call(older,Invoke,1,&out,klass),1069));
    CHECK(call(root,Start,1,&worker,out)==FVM_OK);
    CHECK(fault(c,call(root,Start,1,&worker,out),1511));
    bool running=false;
    for (unsigned int i=0;i<400;++i)
    {
        CHECK(fvm_avm1_poll_connections(c,0)==FVM_OK && call(root,State,1,&worker,out)==FVM_OK);
        if (str(out,"running"))
        {
            args[0]=worker; fvm_value_string(args+1,"eventCount");
            CHECK(call(root,Get,2,args,out)==FVM_OK);
            if (str(out,"running")) { running=true; break; }
        }
        if (str(out,"terminated")) break;
        fvm_port_thread_sleep_us(5000);
    }
    CHECK(running);
    CHECK(call(root,List,1,&domain,out)==FVM_OK && vector_value(c,out)->elements.size()==2 &&
        vector_value(c,out)->elements[1].object==worker.object);
    args[0]=worker; fvm_value_string(args+1,"answer");
    CHECK(call(root,Get,2,args,out)==FVM_OK && out.type==FVM_VALUE_STRING &&
        fvm_value_string_size(&out)==sizeof(payload) && !std::memcmp(out.string,payload,sizeof(payload)));
    fvm_value_string(args+1,"child");
    CHECK(call(root,Get,2,args,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && !out.boolean);
    CHECK(fvm_gc_collect(c,0)==FVM_OK && call(root,Stop,1,&worker,out)==FVM_OK && out.boolean);
    bool ended=false;
    for (unsigned int i=0;i<400;++i)
    {
        CHECK(fvm_avm1_poll_connections(c,0)==FVM_OK && call(root,State,1,&worker,out)==FVM_OK);
        if (str(out,"terminated"))
        {
            args[0]=worker; fvm_value_string(args+1,"eventCount");
            CHECK(call(root,Get,2,args,out)==FVM_OK);
            if (str(out,"terminated")) { ended=true; break; }
        }
        fvm_port_thread_sleep_us(5000);
    }
    CHECK(ended && call(root,Stop,1,&worker,out)==FVM_OK && !out.boolean);
    CHECK(call(root,List,1,&domain,out)==FVM_OK && vector_value(c,out)->elements.size()==1);
    {
        StandardWorkerRecord *record=standard_worker_record(*c->standard_workers,worker.object);
        CHECK(record);
        StandardWorkerLock lock(*record->group);
        CHECK(mode==FVM_EXECUTION_JIT ? record->stats.native_entries && !record->stats.fallbacks :
            record->stats.interpreter_entries && !record->stats.native_entries);
    }
    // Per-worker property limit and object rejection.
    args[0]=worker; fvm_value_string(args+1,"object"); args[2]=worker;
    CHECK(fault(c,call(root,Set,3,args,out),2004));
    for (size_t i=4;i<StandardWorkerPropertyLimit;++i)
    {
        char key[24]; std::sprintf(key,"key%lu",static_cast<unsigned long>(i));
        fvm_value_string(args+1,key); fvm_value_number(args+2,i);
        CHECK(call(root,Set,3,args,out)==FVM_OK);
    }
    fvm_value_string(args+1,"overflow"); CHECK(call(root,Set,3,args,out)==FVM_OUT_OF_MEMORY);
    fvm_value_string(args+1,"payload"); CHECK(call(root,Set,3,args,out)==FVM_OK);
    std::string too_long(StandardWorkerStringLimit+1,'x');
    CHECK(fvm_value_string_bytes(args+1,too_long.data(),too_long.size())==FVM_OK &&
        fault(c,call(root,Set,3,args,out),2004));
    fvm_value_string(args+1,"payload");
    CHECK(fvm_value_string_bytes(args+2,too_long.data(),too_long.size())==FVM_OK &&
        fault(c,call(root,Set,3,args,out),2004));
    // Capacity boundary: retired identity cannot be reused.
    b->data.assign(&child[0],&child[0]+child.size()); args[0]=domain; args[1]=byte;
    FVM_Value second;
    CHECK(call(root,Create,2,args,second)==FVM_OK && call(root,Start,1,&second,out)==FVM_OK);
    for (size_t i=3;i<StandardWorkerLimit;++i)
        CHECK(call(root,Create,2,args,out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
    CHECK(call(root,Create,2,args,out)==FVM_OK && out.type==FVM_VALUE_NULL);
    CHECK(fvm_gc_unpin(c,older)==FVM_OK);
    // Successful root reload retires all worker IDs, including unstarted records.
    FVM_ObjectRootScope retained(c,worker.object);
    const unsigned char invalid[]={0,1,2};
    CHECK(fvm_load_memory(c,invalid,sizeof(invalid))!=FVM_OK && c->standard_workers!=0);
    CHECK(fvm_load_memory(c,&parent[0],parent.size())==FVM_OK && c->standard_workers==0);
    CHECK(fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fault(c,call(root,State,1,&worker,out),1069));
    fvm_value_string(args,"flash.system::WorkerDomain");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Domain,1,&klass,domain)==FVM_OK &&
        call(root,List,1,&domain,out)==FVM_OK && vector_value(c,out)->elements.size()==1);
    // Leave a running child for context teardown to cancel and join.
    args[0]=domain; args[1]=byte;
    CHECK(call(root,Create,2,args,worker)==FVM_OK && call(root,Start,1,&worker,out)==FVM_OK);
    return true;
}
/* [GC:] EN: Exercise two real SWF contexts, FIFO, AMF3 graph identity, wait/close and limits.
 * RU: Проверить два SWF-контекста, FIFO, граф AMF3, ожидание/закрытие и лимиты. */
bool run_channels(FVM_Context *c, FVM_ExecutionMode mode)
{
    const Bytes parent=film(17,0), old=film(16,0), child=film(17,2);
    FVM_Object *root=0,*older=0;
    CHECK(fvm_load_memory(c,&parent[0],parent.size())==FVM_OK &&
        fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fvm_movieclip_load_swf(c,&old[0],old.size(),"legacy",&older)==FVM_OK &&
        fvm_gc_pin(c,older)==FVM_OK && fvm_movieclip_advance(c,older,1)==FVM_OK);
    FVM_Value args[3], klass, domain, primordial, worker, incoming, outgoing, out, byte;
    fvm_value_string(args,"flash.system::Worker");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Current,1,&klass,primordial)==FVM_OK);
    fvm_value_string(args,"flash.system::WorkerDomain");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,Domain,1,&klass,domain)==FVM_OK);
    fvm_value_string(args,"flash.system::MessageChannelState");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK && call(root,ChannelConstant,1,&klass,out)==FVM_OK && str(out,"open"));
    CHECK(fault(c,call(older,ChannelConstant,1,&klass,out),1069));
    fvm_value_string(args,"flash.events::Event");
    CHECK(call(root,Lookup,1,args,klass)==FVM_OK &&
        call(root,ChannelEventConstant,1,&klass,out)==FVM_OK && str(out,"channelMessage") &&
        call(root,ChannelStateConstant,1,&klass,out)==FVM_OK && str(out,"channelState"));
    CHECK(new_byte_array(c,3,byte)==FVM_OK);
    FVM_ObjectRootScope br(c,byte.object);
    byte_array(c,byte)->data.assign(&child[0],&child[0]+child.size());
    args[0]=domain; args[1]=byte;
    CHECK(call(root,Create,2,args,worker)==FVM_OK);
    args[0]=primordial; args[1]=worker;
    CHECK(call(root,MakeChannel,2,args,incoming)==FVM_OK && library_value_id(c,incoming)==NativeStandardMessageChannel);
    args[0]=worker; args[1]=primordial;
    CHECK(call(root,MakeChannel,2,args,outgoing)==FVM_OK);
    CHECK(call(root,State,1,&incoming,out)==FVM_OK && str(out,"open"));
    CHECK(call(root,Available,1,&outgoing,out)==FVM_OK && !out.boolean);
    CHECK(call(root,Receive,1,&outgoing,out)==FVM_OK && out.type==FVM_VALUE_NULL);
    CHECK(fault(c,call(older,State,1,&incoming,out),1069));
    args[0]=worker; fvm_value_string(args+1,"incoming"); args[2]=incoming;
    CHECK(call(root,Set,3,args,out)==FVM_OK && call(root,Get,2,args,out)==FVM_OK && out.object==incoming.object);
    fvm_value_string(args+1,"outgoing"); args[2]=outgoing;
    CHECK(call(root,Set,3,args,out)==FVM_OK);
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    args[0]=outgoing; args[1]=plan->entries[0].state.values[ChannelReceived];
    CHECK(call(root,ChannelListen,2,args,out)==FVM_OK);
    args[1]=plan->entries[0].state.values[StateReceived];
    CHECK(call(root,StateListen,2,args,out)==FVM_OK);
    CHECK(call(root,BindSend,1,&incoming,out)==FVM_OK && fault(c,call(older,Invoke,1,&out,klass),1069));
    // Copy an object graph containing a self-cycle and independent ByteArray.
    FVM_Object *graph=0;
    CHECK(fvm_object_create(c,&graph)==FVM_OK);
    FVM_ObjectRootScope gr(c,graph);
    FVM_Value graph_value, data, original;
    fvm_value_undefined(&graph_value); graph_value.type=FVM_VALUE_OBJECT; graph_value.object=graph;
    CHECK(new_byte_array(c,3,data)==FVM_OK);
    FVM_ObjectRootScope dr(c,data.object);
    const unsigned char bytes[]={1,0,3};
    byte_array(c,data)->data.assign(bytes,bytes+sizeof(bytes));
    CHECK(fvm_object_set(c,graph,"self",&graph_value)==FVM_OK &&
        fvm_object_set(c,graph,"bin",&data)==FVM_OK);
    fvm_value_number(&original,42);
    CHECK(fvm_object_set(c,graph,"number",&original)==FVM_OK);
    // Verify copying through shared properties as well as over a real queue.
    args[0]=worker; fvm_value_string(args+1,"graph"); args[2]=graph_value;
    CHECK(call(root,Set,3,args,out)==FVM_OK && call(root,Get,2,args,out)==FVM_OK &&
        out.type==FVM_VALUE_OBJECT && out.object!=graph);
    FVM_ObjectRootScope received_root(c,out.object);
    CHECK(fvm_object_get(c,out.object,"self",&original)==FVM_OK && original.object==out.object);
    args[0]=incoming; args[1]=graph_value;
    CHECK(call(root,Send,2,args,out)==FVM_OK);
    CHECK(call(root,Available,1,&incoming,out)==FVM_OK && out.boolean);
    CHECK(fault(c,call(older,Send,2,args,out),1069));
    args[0]=outgoing;
    CHECK(call(root,Send,2,args,out)==FVM_EXCEPTION && fvm_exception_clear(c)==FVM_OK);
    CHECK(call(root,Receive,1,&incoming,out)==FVM_EXCEPTION && fvm_exception_clear(c)==FVM_OK);
    fvm_value_number(&original,99); CHECK(fvm_object_set(c,graph,"number",&original)==FVM_OK);
    byte_array(c,data)->data[0]=8;
    CHECK(fvm_gc_collect(c,0)==FVM_OK && call(root,Start,1,&worker,out)==FVM_OK);
    args[0]=incoming; const char embedded[]={'q',0,'z'};
    CHECK(fvm_value_string_bytes(args+1,embedded,sizeof(embedded))==FVM_OK);
    fvm_value_number(args+2,1);
    CHECK(call(root,SendLimit,3,args,out)==FVM_OK);
    args[1]=incoming; CHECK(call(root,SendLimit,3,args,out)==FVM_OK);
    CHECK(call(root,ReceiveBlock,1,&outgoing,out)==FVM_OK &&
        out.type==FVM_VALUE_OBJECT && out.object!=graph);
    FVM_ObjectRootScope echoed(c,out.object);
    CHECK(fvm_object_get(c,out.object,"self",&original)==FVM_OK && original.object==out.object);
    CHECK(fvm_object_get(c,out.object,"number",&original)==FVM_OK && original.number==42);
    CHECK(fvm_object_get(c,out.object,"bin",&original)==FVM_OK && byte_array(c,original) &&
        byte_array(c,original)->data.size()==3 && byte_array(c,original)->data[0]==1);
    CHECK(call(root,ReceiveBlock,1,&outgoing,out)==FVM_OK && out.type==FVM_VALUE_STRING &&
        fvm_value_string_size(&out)==sizeof(embedded) && !std::memcmp(out.string,embedded,sizeof(embedded)));
    bool closing=false;
    for (unsigned int i=0;i<200;++i)
    {
        CHECK(fvm_avm1_poll_connections(c,0)==FVM_OK && call(root,State,1,&outgoing,out)==FVM_OK);
        if (str(out,"closing")) { closing=true; break; }
        fvm_port_thread_sleep_us(5000);
    }
    CHECK(closing && call(root,ReceiveBlock,1,&outgoing,out)==FVM_OK && out.object==incoming.object);
    CHECK(call(root,State,1,&outgoing,out)==FVM_OK && str(out,"closed"));
    CHECK(call(root,Receive,1,&outgoing,out)==FVM_EXCEPTION && fvm_exception_clear(c)==FVM_OK);
    bool noticed=false;
    for (unsigned int i=0;i<200;++i)
    {
        CHECK(fvm_avm1_poll_connections(c,0)==FVM_OK);
        args[0]=primordial; fvm_value_string(args+1,"notice");
        CHECK(call(root,Get,2,args,out)==FVM_OK);
        if (str(out,"open") || str(out,"closing") || str(out,"closed"))
        {
            fvm_value_string(args+1,"stateNotice");
            CHECK(call(root,Get,2,args,out)==FVM_OK);
            if (str(out,"closed")) { noticed=true; break; }
        }
        fvm_port_thread_sleep_us(5000);
    }
    CHECK(noticed);
    // Fill an independent FIFO and close while nonempty; receiver retirement drops it.
    FVM_Value full;
    args[0]=primordial; args[1]=worker;
    CHECK(call(root,MakeChannel,2,args,full)==FVM_OK);
    args[0]=full; fvm_value_number(args+1,123);
    for (size_t i=0;i<StandardChannelQueueLimit;++i)
        CHECK(call(root,Send,2,args,out)==FVM_OK);
    CHECK(call(root,Send,2,args,out)==FVM_OUT_OF_MEMORY);
    CHECK(call(root,Close,1,&full,out)==FVM_OK && call(root,State,1,&full,out)==FVM_OK && str(out,"closing"));
    CHECK(call(root,Send,2,args,out)==FVM_EXCEPTION && fvm_exception_clear(c)==FVM_OK);
    CHECK(call(root,Stop,1,&worker,out)==FVM_OK && out.boolean);
    CHECK(call(root,State,1,&full,out)==FVM_OK && str(out,"closed"));
    CHECK(call(root,Available,1,&full,out)==FVM_OK && !out.boolean);
    for (unsigned int i=0;i<200;++i)
    {
        CHECK(fvm_avm1_poll_connections(c,0)==FVM_OK && call(root,State,1,&worker,out)==FVM_OK);
        if (str(out,"terminated")) break;
        fvm_port_thread_sleep_us(5000);
    }
    {
        StandardWorkerRecord *record=standard_worker_record(*c->standard_workers,worker.object);
        CHECK(record);
        StandardWorkerLock lock(*record->group);
        CHECK(mode==FVM_EXECUTION_JIT ? record->stats.native_entries && !record->stats.fallbacks :
            record->stats.interpreter_entries && !record->stats.native_entries);
    }
    // Start another worker that blocks in receive(true), then cancel through root replacement.
    args[0]=domain; args[1]=byte;
    FVM_Value waiter;
    CHECK(call(root,Create,2,args,waiter)==FVM_OK);
    args[0]=primordial; args[1]=waiter;
    CHECK(call(root,MakeChannel,2,args,incoming)==FVM_OK);
    args[0]=waiter; args[1]=primordial;
    CHECK(call(root,MakeChannel,2,args,outgoing)==FVM_OK);
    args[0]=waiter; fvm_value_string(args+1,"incoming"); args[2]=incoming;
    CHECK(call(root,Set,3,args,out)==FVM_OK);
    fvm_value_string(args+1,"outgoing"); args[2]=outgoing;
    CHECK(call(root,Set,3,args,out)==FVM_OK && call(root,Start,1,&waiter,out)==FVM_OK);
    // Stable IDs are never recycled, even for closed channels.
    args[0]=primordial; args[1]=waiter;
    for (size_t i=c->standard_workers->group->channel_count;i<StandardChannelLimit;++i)
        CHECK(call(root,MakeChannel,2,args,out)==FVM_OK);
    CHECK(call(root,MakeChannel,2,args,out)==FVM_OUT_OF_MEMORY);
    args[0]=waiter;
    bool waiting=false;
    for (unsigned int i=0;i<200;++i)
    {
        fvm_value_string(args+1,"waiting");
        CHECK(call(root,Get,2,args,out)==FVM_OK);
        if (out.type==FVM_VALUE_BOOLEAN && out.boolean) { waiting=true; break; }
        fvm_port_thread_sleep_us(5000);
    }
    CHECK(waiting && fvm_gc_unpin(c,older)==FVM_OK);
    FVM_ObjectRootScope stale(c,incoming.object);
    CHECK(fvm_load_memory(c,&parent[0],parent.size())==FVM_OK && !c->standard_workers &&
        fvm_swf_root(c,&root)==FVM_OK && fvm_movieclip_advance(c,root,1)==FVM_OK);
    CHECK(fault(c,call(root,State,1,&incoming,out),1069));
    return true;
}

}

int main()
{
    FVM_Config config; FVM_Runtime *runtime=0;
    if (fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK) return 1;
    const FVM_ExecutionMode modes[]={FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok=true;
    for (size_t i=0;i<2 && ok;++i)
    {
        if (i && !fvm_jit_available()) break;
        FVM_Context *c=0;
        ok=fvm_context_create(runtime,&c)==FVM_OK &&
            fvm_execution_set_mode(c,modes[i],0)==FVM_OK && run(c,modes[i]) && run_channels(c,modes[i]);
        std::printf("standard Worker mode %d: %s\n",modes[i],ok?"PASS":"FAIL");
        fvm_context_destroy(c);
    }
    fvm_runtime_destroy(runtime);
    return ok?0:1;
}
