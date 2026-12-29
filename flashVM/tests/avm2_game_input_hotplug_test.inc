/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original guest handlers for host connection transitions.
 * RU: Авторские гостевые обработчики изменений подключений хоста.
 */


/* [GC:] EN: Register or remove both lifecycle events on one guest source.
 * RU: Зарегистрировать или снять подписки двух событий одного источника. */
bool lifecycle_listener(FVM_Object *clip, Method method, const FVM_Value &source,
                        const FVM_Value &callback)
{
    FVM_Value args[]={source,source,callback},out;
    fvm_value_string(&args[1],"deviceAdded");
    CHECK(call(clip,method,3,args,out)==FVM_OK);
    fvm_value_string(&args[1],"deviceRemoved");
    CHECK(call(clip,method,3,args,out)==FVM_OK);
    return true;
}


/* [GC:] EN: Check both the guest-recorded count and concrete event payload.
 * RU: Проверить записанное гостем число и конкретные данные события. */
bool lifecycle_result(FVM_Object *clip,FVM_AVM2Movie &plan,unsigned int count,
                      const char *name,FVM_Object *target,FVM_Object *device)
{
    const FVM_Value last=plan.entries[0].state.values[LastEvent];
    CHECK(plan.entries[0].state.values[EventCount].number==count && last.type==FVM_VALUE_OBJECT &&
        load_name(load_slot(last.object,EventName),name));
    FVM_Value out;
    CHECK(call(clip,EventTarget,1,&last,out)==FVM_OK && out.object==target);
    CHECK(call(clip,Parent,1,&last,out)==FVM_OK && out.object==device);
    return true;
}


/* [GC:] EN: Verify snapshot delivery, two independent sources, identity,
 * detach retention, provider shutdown, no duplicates, and weak source lifetime.
 * RU: Проверить доставку снимков, два источника, идентичность, отключение,
 * остановку провайдера, отсутствие дублей и слабое время жизни. */
bool hotplug(FVM_Object *clip,const FVM_Value &klass)
{
    FVM_Context *context=clip->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    CHECK(plan && plan->entries.size()==1);
    FVM_Value callback=plan->entries[0].state.values[RecordEvent],source,device,out;
    FVM_ObjectRootScope callback_root(context,callback.object);
    plan->entries[0].state.values[EventCount]=number(0);
    fvm_value_undefined(&plan->entries[0].state.values[LastEvent]);
    CHECK(fvm_game_input_set_available(context,1)==FVM_OK);
    FVM_GameInputHandle handle=0;
    CHECK(attach(context,"pad-hotplug",handle));
    CHECK(at(clip,DeviceAt,klass,0,device)==FVM_OK);
    CHECK(call(clip,Construct,1,&klass,source)==FVM_OK);
    FVM_ObjectRootScope root(context,source.object);
    CHECK(lifecycle_listener(clip,ListenEvent,source,callback));
    CHECK(plan->entries[0].state.values[EventCount].number==0);
    FVM_Value second;
    CHECK(call(clip,Construct,1,&klass,second)==FVM_OK);
    FVM_WeakObjectRef second_weak(*second.object);
    fvm_detail::vector<FVM_Value> retained;
    FVM_ValueVectorRootScope retired_roots(context,retained);
    {
        FVM_ObjectRootScope second_root(context,second.object);
        CHECK(lifecycle_listener(clip,ListenEvent,second,callback));
        CHECK(fvm_advance(context,0)==FVM_OK &&
            lifecycle_result(clip,*plan,2,"deviceAdded",second.object,device.object));
        CHECK(fvm_advance(context,0)==FVM_OK && plan->entries[0].state.values[EventCount].number==2);
        CHECK(enable(clip,device,true)==FVM_OK);
        CHECK(fvm_game_input_detach(context,handle)==FVM_OK &&
            plan->entries[0].state.values[EventCount].number==2);
        /* [GC:] Prior snapshots, not the live registry, retain the retired identity.
         * RU: Старую идентичность удерживают прежние снимки, не живой реестр. */
        fvm_value_undefined(&plan->entries[0].state.values[LastEvent]);
        CHECK(fvm_gc_collect(context,0)==FVM_OK && fvm_advance(context,0)==FVM_OK &&
            lifecycle_result(clip,*plan,4,"deviceRemoved",second.object,device.object));
        CHECK(text_is(clip,ReadId,device,"pad-hotplug") && flag(clip,Enabled,device,false));
        retained.push_back(device);
        /* [GC:] Leave both listeners registered: the context must not root the source.
         * RU: Оставить обе подписки: контекст не должен удерживать источник. */
        fvm_value_undefined(&plan->entries[0].state.values[LastEvent]);
    }
    CHECK(fvm_gc_collect(context,0)==FVM_OK && !second_weak.get());
    /* EN: A connection wholly between safe points coalesces away.
     * RU: Подключение целиком между безопасными точками схлопывается. */
    FVM_GameInputHandle transient=0,replacement=0;
    CHECK(attach(context,"pad-transient",transient) && fvm_game_input_detach(context,transient)==FVM_OK);
    CHECK(fvm_advance(context,0)==FVM_OK && plan->entries[0].state.values[EventCount].number==4);
    CHECK(attach(context,"pad-hotplug",replacement) && replacement!=handle &&
        at(clip,DeviceAt,klass,0,out)==FVM_OK && out.object!=device.object);
    CHECK(fvm_advance(context,0)==FVM_OK &&
        lifecycle_result(clip,*plan,5,"deviceAdded",source.object,out.object));
    const FVM_Value fresh=out;
    CHECK(fvm_game_input_set_available(context,0)==FVM_OK && fvm_advance(context,0)==FVM_OK &&
        lifecycle_result(clip,*plan,6,"deviceRemoved",source.object,fresh.object));
    CHECK(fvm_advance(context,0)==FVM_OK && plan->entries[0].state.values[EventCount].number==6);
    CHECK(lifecycle_listener(clip,UnlistenEvent,source,callback));
    CHECK(fvm_advance(context,0)==FVM_OK && fvm_game_input_set_available(context,1)==FVM_OK &&
        attach(context,"pad-resubscribe",replacement) && fvm_advance(context,0)==FVM_OK &&
        plan->entries[0].state.values[EventCount].number==6);
    CHECK(lifecycle_listener(clip,ListenEvent,source,callback) && at(clip,DeviceAt,klass,0,out)==FVM_OK);
    CHECK(fvm_advance(context,0)==FVM_OK &&
        lifecycle_result(clip,*plan,7,"deviceAdded",source.object,out.object));
    CHECK(lifecycle_listener(clip,UnlistenEvent,source,callback) && fvm_game_input_set_available(context,0)==FVM_OK);
    return true;
}
