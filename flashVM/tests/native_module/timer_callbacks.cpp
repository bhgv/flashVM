/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise AVM2 lease registration, cancellation and owner polling.
 * RU: Проверить регистрацию, отмену и опрос lease в AVM2.
 */
#include "timer_callbacks.hpp"
#include "../../src/avm2/bound_method.hpp"
#include "../../src/avm2/domain_resource.hpp"
#include "../../src/avm2/timer.hpp"
#include "../../src/core/object_root_scope.hpp"
#include "../../src/standard/movieclip_storage.hpp"
#include "../../src/standard/base_state.hpp"
#include "../../src/standard/timer_schedule.hpp"
#include "../../src/standard/timers.hpp"
#include "../../ports/thread_port.h"
#include "flashvm/gc.h"
#include "flashvm/timers.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"native timer:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;


/* EN: Run a core utility via guest Function.apply, retaining its input array.
 * RU: Вызвать утилиту через Function.apply из ABC, удерживая массив аргументов. */
bool schedule(FVM_Object *root,const FVM_Value &utility,const FVM_Value &callback,
    double delay,GuestMember apply,FVM_Value &id)
{
    FVM_Context *context=root->owner;
    FVM_Object *array=0;
    CHECK(fvm_array_create_like(context,0,3,&array,true)==FVM_OK);
    FVM_ObjectRootScope keep(context,array);
    CHECK(fvm_array_store_own(context,array,0,callback)==FVM_OK);
    CHECK(fvm_array_store_own(context,array,1,number(delay))==FVM_OK);
    CHECK(fvm_array_store_own(context,array,2,number(2))==FVM_OK);
    const FVM_Value args[]={utility,object(0),object(array)};
    const FVM_Result result=apply(root,args,id);
    if (result!=FVM_OK)
    {
        std::fprintf(stderr,"timer schedule callback status %d\n",result);
    }
    CHECK(result==FVM_OK && id.type==FVM_VALUE_NUMBER && id.number>0);
    return true;
}


/* EN: Run clear through direct original ABC call. RU: Отменить через прямой ABC. */
bool cancel(FVM_Object *root,const FVM_Value &utility,const FVM_Value &id,GuestMember direct)
{
    const FVM_Value args[]={utility,object(0),id};
    FVM_Value out;
    CHECK(direct(root,args,out)==FVM_OK && out.type==FVM_VALUE_UNDEFINED);
    return true;
}


/* EN: Wait beyond 1 ms, then check delivery status and batch count.
 * RU: Дождаться срока 1 мс, проверить результат и размер порции. */
bool poll(FVM_Context *context,FVM_Result status,unsigned int count)
{
    fvm_port_thread_sleep_us(25000);
    unsigned int delivered=0;
    const FVM_Result result=fvm_timers_poll(context,&delivered);
    if (result!=status || delivered!=count)
    {
        std::fprintf(stderr,"timer poll status=%d count=%u expected=%d/%u\n",result,delivered,status,count);
        return false;
    }
    return true;
}


/* EN: A live callback may itself return NOT_FOUND; distinguish it from revoke.
 * RU: Живой callback может вернуть NOT_FOUND; отличать его от отзыва. */
FVM_Result missing(FVM_Context *,FVM_Object *,unsigned int,const FVM_Value *,FVM_Value *,void *data)
{
    ++*static_cast<unsigned int *>(data);
    return FVM_NOT_FOUND;
}
}


bool timer_callbacks(FVM_Object *root, State &state, const FVM_Value &callback,
    GuestMember direct, GuestMember apply)
{
    FVM_Context *context=root->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    CHECK(plan);
    FVM_Value timeout,interval,clear_timeout,clear_interval;
    /* EN: Bind the same verified flash.utils intrinsics that getlex resolves.
     * RU: Связать те же проверенные flash.utils, которые разрешает getlex. */
    FVM_ExecutionWorkScope work(context);
    Script script(context,*plan,0,root,work);
    CHECK(bind_timer_utility(script,NativeSetTimeout,timeout)==FVM_OK);
    FVM_ObjectRootScope keep_timeout(context,timeout.object);
    CHECK(bind_timer_utility(script,NativeSetInterval,interval)==FVM_OK);
    FVM_ObjectRootScope keep_interval(context,interval.object);
    CHECK(bind_timer_utility(script,NativeClearTimeout,clear_timeout)==FVM_OK);
    FVM_ObjectRootScope keep_clear_timeout(context,clear_timeout.object);
    CHECK(bind_timer_utility(script,NativeClearInterval,clear_interval)==FVM_OK);
    FVM_ObjectRootScope keep_clear_interval(context,clear_interval.object);
    const unsigned int before=state.calls;
    FVM_Value once,repeating,stopped,legacy;
    CHECK(schedule(root,timeout,callback,1,apply,once));
    CHECK(schedule(root,interval,callback,1,apply,repeating));
    CHECK(schedule(root,timeout,callback,60000,apply,stopped));
    CHECK(cancel(root,clear_timeout,stopped,direct));
    CHECK(!fvm_timer_pending(context,static_cast<unsigned long>(stopped.number)));
    const FVM_Value legacy_args[]={callback,number(60000),number(2)};
    CHECK(fvm_builtin_set_timeout(context,0,3,legacy_args,&legacy,0)==FVM_OK);
    CHECK(cancel(root,clear_timeout,legacy,direct));
    CHECK(fvm_timer_pending(context,static_cast<unsigned long>(legacy.number)));
    CHECK(fvm_builtin_clear_timeout(context,0,1,&legacy,&stopped,0)==FVM_OK);
    CHECK(!fvm_timer_pending(context,static_cast<unsigned long>(legacy.number)));
    CHECK(fvm_gc_collect(context,0)==FVM_OK && poll(context,FVM_OK,2) && state.calls==before+2);
    CHECK(cancel(root,clear_interval,repeating,direct) && poll(context,FVM_OK,0));
    CHECK(state.calls==before+2 && state.blocked==state.calls);

    unsigned int calls=0;
    FVM_NativeLease lease=0;
    FVM_Value live,failed;
    CHECK(fvm_native_lease_register(context,"timerMissing",12,missing,&calls,0,&lease)==FVM_OK);
    CHECK(fvm_get_global(context,"timerMissing",&live)==FVM_OK);
    FVM_ObjectRootScope keep_live(context,live.object);
    CHECK(schedule(root,timeout,live,1,apply,failed));
    CHECK(poll(context,FVM_NOT_FOUND,1) && calls==1);
    CHECK(fvm_native_lease_revoke(context,lease)==FVM_OK);
    CHECK(schedule(root,timeout,callback,60000,apply,once));
    CHECK(schedule(root,interval,callback,60000,apply,repeating));
    CHECK(fvm_timer_pending(context,static_cast<unsigned long>(once.number)) &&
        fvm_timer_pending(context,static_cast<unsigned long>(repeating.number)));
    return true;
}


bool revoked_timer_callbacks(FVM_Object *root, State &state)
{
    FVM_Context *context=root->owner;
    const unsigned int before=state.calls;
    unsigned long wait=100;
    int pending=0;
    CHECK(fvm_timers_next_delay(context,100,&wait,&pending)==FVM_OK && pending && !wait);
    CHECK(poll(context,FVM_OK,0) && state.calls==before);
    CHECK(fvm_timers_next_delay(context,100,&wait,&pending)==FVM_OK && !pending && wait==100);
    return true;
}
