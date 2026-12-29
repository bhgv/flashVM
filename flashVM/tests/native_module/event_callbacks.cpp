/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise script and owner-loop delivery of leased event listeners.
 * RU: Проверить доставку событий в lease из сценария и цикла владельца.
 */
#include "event_callbacks.hpp"
#include "../../src/avm2/loader_state.hpp"
#include "../../src/core/object_root_scope.hpp"
#include "../../src/core/execution_work_scope.hpp"
#include "../../src/standard/movieclip_storage.hpp"
#include "flashvm/gc.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"native event:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;


/* EN: Borrow a literal. RU: Заимствовать литерал. */
FVM_Value text(const char *value)
{
    FVM_Value out;
    fvm_value_string(&out,value);
    return out;
}


/* EN: Deliver a native completion. RU: Доставить нативное завершение. */
FVM_Result complete(FVM_Object *root)
{
    FVM_ExecutionWorkScope work(root->owner);
    return dispatch_native_event(*root,LoadComplete,work);
}


/* EN: A dead weak registration must never reach this entry.
 * RU: Мёртвая слабая подписка не должна вызывать этот вход. */
FVM_Result unused(FVM_Context *,FVM_Object *,unsigned int,const FVM_Value *,FVM_Value *,void *)
{
    return FVM_ERROR;
}
}


bool event_callbacks(FVM_Object *root, State &state, const FVM_Value &callback,
    GuestMember one, GuestMember two)
{
    FVM_Context *context=root->owner;
    FVM_Value out;
    const FVM_Value type=text("complete");
    FVM_Value args[]={object(root),text("addEventListener"),type,callback};
    state.receiver=context->global;
    state.collection=0;
    const unsigned int before=state.calls;
    CHECK(two(root,args,out)==FVM_OK);
    CHECK(two(root,args,out)==FVM_OK); // Duplicate identity / Повтор идентичной подписки.
    FVM_Object *info=0;
    CHECK(event_table(*root,false,info)==FVM_OK && info && has_listener(info,type));
    CHECK(complete(root)==FVM_OK && state.calls==before+1);
    FVM_Object *event=0;
    CHECK(new_event(context,type,LoadComplete,0,event)==FVM_OK);
    FVM_ObjectRootScope keep_event(context,event);
    state.collection=event;
    const FVM_Value dispatch[]={object(root),text("dispatchEvent"),object(event)};
    CHECK(one(root,dispatch,out)==FVM_OK && state.calls==before+2);
    state.collection=0;
    args[1]=text("removeEventListener");
    CHECK(two(root,args,out)==FVM_OK && !has_listener(info,type));
    CHECK(complete(root)==FVM_OK && state.calls==before+2);
    FVM_Value weak[]={type,callback,number(0),number(0),number(1)};
    CHECK(loader_listeners(*root,info,text("addEventListener"),5,weak,out)==FVM_OK);
    CHECK(complete(root)==FVM_OK && state.calls==before+3);
    CHECK(two(root,args,out)==FVM_OK && !has_listener(info,type));
    /* EN: A revoked, otherwise unrooted gate must not survive via the weak table.
     * RU: Отозванный шлюз без иных корней не должен жить через слабую таблицу. */
    FVM_NativeLease lease=0;
    CHECK(fvm_native_lease_register(context,"eventWeak",9,unused,0,0,&lease)==FVM_OK);
    const FVM_Value weak_type=text("unusedLeasedEvent");
    weak[0]=weak_type;
    CHECK(fvm_get_global(context,"eventWeak",&weak[1])==FVM_OK);
    CHECK(loader_listeners(*root,info,text("addEventListener"),5,weak,out)==FVM_OK);
    CHECK(has_listener(info,weak_type) && fvm_native_lease_revoke(context,lease)==FVM_OK);
    fvm_value_undefined(&weak[1]);
    CHECK(fvm_gc_collect(context,0)==FVM_OK && !has_listener(info,weak_type));
    args[1]=text("addEventListener");
    CHECK(two(root,args,out)==FVM_OK && state.blocked==state.calls);
    return true;
}


bool revoked_event_callback(FVM_Object *root, State &state, const FVM_Value &callback, GuestMember two)
{
    FVM_Value out;
    const unsigned int before=state.calls;
    CHECK(complete(root)==FVM_NOT_FOUND && state.calls==before);
    const FVM_Value args[]={object(root),text("removeEventListener"),text("complete"),callback};
    CHECK(two(root,args,out)==FVM_OK);
    CHECK(complete(root)==FVM_OK && state.calls==before);
    return true;
}
