/* Copyright (c) 2026 bhgv
 * [GC:] EN: Typed GameInputEvent guest fixture with mixed caller plans.
 * RU: Гостевая проверка GameInputEvent со смешанными планами вызова.
 */


/* [GC:] EN: Verify exact event class visibility; older callers cannot resolve it.
 * RU: Проверить точный допуск класса; старые вызывающие не разрешают его. */
bool event_admission(FVM_Object *modern,FVM_Object *old,bool allowed)
{
    FVM_Value klass;
    CHECK(fault(old->owner,resolve(old,"flash.events::GameInputEvent",klass)));
    const FVM_Result result=resolve(modern,"flash.events::GameInputEvent",klass);
    return allowed ? (result==FVM_OK && klass.type==FVM_VALUE_OBJECT) : fault(modern->owner,result);
}


/* [GC:] EN: Construct, clone, dispatch and check typed payload and old caller.
 * RU: Создать, клонировать, доставить и проверить тип поля и старый вызов. */
bool device_event(FVM_Object *modern,FVM_Object *old,const FVM_Value &input,const FVM_Value &device)
{
    FVM_Context *context=modern->owner;
    FVM_Value klass,out,event,clone,base,dispatcher;
    CHECK(resolve(modern,"flash.events::GameInputEvent",klass)==FVM_OK);
    FVM_ObjectRootScope klass_root(context,klass.object);
    CHECK(text_is(modern,ReadAdded,klass,"deviceAdded") && text_is(modern,ReadRemoved,klass,"deviceRemoved") &&
        text_is(modern,ReadUnusable,klass,"deviceUnusable"));
    CHECK(fault(context,call(old,ReadAdded,1,&klass,out)) && present(old,In,klass,"DEVICE_ADDED",false));
    FVM_Value args[]={klass,klass,device};
    fvm_value_string(&args[1],"deviceAdded");
    CHECK(call(modern,MakeDefault,2,args,event)==FVM_OK && event.type==FVM_VALUE_OBJECT);
    {
        FVM_ObjectRootScope root(context,event.object);
        CHECK(call(modern,Parent,1,&event,out)==FVM_OK && out.type==FVM_VALUE_NULL);
    }
    CHECK(fault(context,call(old,MakeDefault,2,args,out),NativeReferenceError));
    CHECK(call(modern,MakeEvent,3,args,event)==FVM_OK && event.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope root(context,event.object);
    CHECK(call(modern,Parent,1,&event,out)==FVM_OK && out.object==device.object);
    CHECK(fault(context,call(old,Parent,1,&event,out)) && present(old,In,event,"device",false));
    CHECK(present(modern,In,event,"device",true));
    CHECK(resolve(modern,"flash.events::Event",base)==FVM_OK);
    const FVM_Value check_base[]={event,base},check_type[]={event,klass};
    CHECK(call(modern,IsType,2,check_base,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(call(modern,IsType,2,check_type,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    FVM_Value assign[]={event,device};
    CHECK(fault(context,call(modern,WriteDevice,2,assign,out),NativeReferenceError));
    args[2]=number(1);
    CHECK(fault(context,call(modern,MakeEvent,3,args,out),NativeTypeError));
    args[2]=device;
    CHECK(call(modern,CloneEvent,1,&event,clone)==FVM_OK && clone.type==FVM_VALUE_OBJECT && clone.object!=event.object);
    FVM_ObjectRootScope clone_root(context,clone.object);
    const FVM_Value clone_type[]={clone,klass};
    CHECK(call(modern,IsType,2,clone_type,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(call(modern,Parent,1,&clone,out)==FVM_OK && out.object==device.object);
    CHECK(call(modern,StringEvent,1,&event,out)==FVM_OK && out.type==FVM_VALUE_STRING &&
        std::strstr(out.string,"GameInputEvent") && std::strstr(out.string,"deviceAdded"));
    CHECK(call(modern,Construct,1,&input,dispatcher)==FVM_OK && dispatcher.type==FVM_VALUE_OBJECT);
    FVM_ObjectRootScope dispatcher_root(context,dispatcher.object);
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(modern->resource_result.object));
    CHECK(plan && plan->entries.size()==1);
    const FVM_Value listener[]={dispatcher,args[1],plan->entries[0].state.values[ObserveEvent]};
    CHECK(call(modern,ListenEvent,3,listener,out)==FVM_OK && enable(modern,device,false)==FVM_OK);
    const FVM_Value dispatch[]={dispatcher,event};
    CHECK(call(modern,Dispatch,2,dispatch,out)==FVM_OK && out.type==FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(call(modern,EventTarget,1,&event,out)==FVM_OK && out.object==dispatcher.object && flag(modern,Enabled,device,true));
    CHECK(fvm_gc_collect(context,0)==FVM_OK && call(modern,Parent,1,&clone,out)==FVM_OK && out.object==device.object);
    /* [GC:] EN: A retired device must live through the event, not the live cache.
     * RU: Удалённое устройство удерживается событием, не кэшем подключений. */
    FVM_GameInputHandle handle=0;
    CHECK(attach(context,"pad-event",handle) && at(modern,DeviceAt,input,2,args[2])==FVM_OK);
    FVM_Object *retired=args[2].object;
    CHECK(call(modern,MakeEvent,3,args,out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
    FVM_Value retained=out;
    FVM_ObjectRootScope retained_root(context,retained.object);
    CHECK(fvm_game_input_detach(context,handle)==FVM_OK && fvm_gc_collect(context,0)==FVM_OK &&
        call(modern,Parent,1,&retained,out)==FVM_OK && out.object==retired && text_is(modern,ReadId,out,"pad-event"));
    return true;
}
