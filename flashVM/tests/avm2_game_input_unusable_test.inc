/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original guest handlers for host usability transitions.
 * RU: Авторские гостевые обработчики изменений доступности хоста.
 */


/* [GC:] EN: Subscribe/unsubscribe the distinct deviceUnusable event.
 * RU: Установить/снять подписку отдельно на deviceUnusable. */
bool unusable_listener(FVM_Object *clip,Method method,const FVM_Value &source,const FVM_Value &callback)
{
    FVM_Value args[]={source,source,callback},out;
    fvm_value_string(&args[1],"deviceUnusable");
    return call(clip,method,3,args,out)==FVM_OK;
}


/* [GC:] EN: Verify unrelated listeners, initial unavailable attachment, stable
 * identity, recovery without removal, enable restoration and coalescing.
 * RU: Проверить отдельные подписки, подключение недоступного устройства,
 * идентичность, восстановление без удаления, enabled и схлопывание. */
bool unusable_events(FVM_Object *clip,const FVM_Value &klass)
{
    FVM_Context *context=clip->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    CHECK(plan && plan->entries.size()==1);
    FVM_Value callback=plan->entries[0].state.values[RecordEvent],source,other,device,axis,out;
    FVM_ObjectRootScope callback_root(context,callback.object);
    plan->entries[0].state.values[EventCount]=number(0);
    fvm_value_undefined(&plan->entries[0].state.values[LastEvent]);
    CHECK(call(clip,Construct,1,&klass,source)==FVM_OK);
    FVM_ObjectRootScope source_root(context,source.object);
    CHECK(call(clip,Construct,1,&klass,other)==FVM_OK);
    FVM_ObjectRootScope other_root(context,other.object);
    CHECK(lifecycle_listener(clip,ListenEvent,source,callback) &&
        unusable_listener(clip,ListenEvent,source,callback) &&
        unusable_listener(clip,ListenEvent,other,callback));
    FVM_GameInputHandle handle=0;
    CHECK(fvm_game_input_set_available(context,1)==FVM_OK && attach(context,"pad-unusable",handle) &&
        fvm_game_input_set_usable(context,handle,0)==FVM_OK && at(clip,DeviceAt,klass,0,device)==FVM_OK);
    FVM_ObjectRootScope device_root(context,device.object);
    CHECK(at(clip,ControlAt,device,0,axis)==FVM_OK);
    FVM_ObjectRootScope control_root(context,axis.object);
    CHECK(numeric(clip,NumDevices,klass,1) && flag(clip,Enabled,device,false) &&
        enable(clip,device,true)==FVM_OK && flag(clip,Enabled,device,false) &&
        fault(context,call(clip,Value,1,&axis,out),NativeIOError) &&
        plan->entries[0].state.values[EventCount].number==0);
    CHECK(fvm_advance(context,0)==FVM_OK && lifecycle_result(clip,*plan,3,"deviceUnusable",other.object,device.object));
    CHECK(fvm_game_input_set_usable(context,handle,0)==FVM_OK &&
        fvm_advance(context,0)==FVM_OK && plan->entries[0].state.values[EventCount].number==3);
    double sample=0.75;
    CHECK(fvm_game_input_publish(context,handle,1,&sample)==FVM_UNSUPPORTED &&
        fvm_game_input_set_usable(context,handle,1)==FVM_OK &&
        fvm_advance(context,0)==FVM_OK && plan->entries[0].state.values[EventCount].number==3 &&
        flag(clip,Enabled,device,true) && numeric(clip,Value,axis,0.25));
    CHECK(at(clip,DeviceAt,klass,0,out)==FVM_OK && out.object==device.object);
    CHECK(change_listener(clip,ListenEvent,axis,callback) &&
        fvm_game_input_publish(context,handle,1,&sample)==FVM_OK &&
        fvm_game_input_set_usable(context,handle,0)==FVM_OK &&
        fvm_game_input_set_usable(context,handle,1)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && plan->entries[0].state.values[EventCount].number==3);
    sample=1;
    CHECK(fvm_game_input_publish(context,handle,1,&sample)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK &&
        change_result(clip,*plan,4,axis,1));
    CHECK(fvm_game_input_set_usable(context,handle,0)==FVM_OK &&
        fvm_gc_collect(context,0)==FVM_OK && fvm_advance(context,0)==FVM_OK &&
        lifecycle_result(clip,*plan,6,"deviceUnusable",other.object,device.object) &&
        flag(clip,Enabled,device,false));
    CHECK(enable(clip,device,false)==FVM_OK && fvm_game_input_set_usable(context,handle,1)==FVM_OK &&
        fvm_advance(context,0)==FVM_OK && flag(clip,Enabled,device,false) &&
        plan->entries[0].state.values[EventCount].number==6);
    CHECK(fvm_game_input_set_usable(context,handle,0)==FVM_OK &&
        fvm_advance(context,0)==FVM_OK && lifecycle_result(clip,*plan,8,"deviceUnusable",other.object,device.object));
    CHECK(fvm_game_input_detach(context,handle)==FVM_OK && fvm_advance(context,0)==FVM_OK &&
        lifecycle_result(clip,*plan,9,"deviceRemoved",source.object,device.object) &&
        numeric(clip,NumDevices,klass,0));
    CHECK(lifecycle_listener(clip,UnlistenEvent,source,callback) &&
        unusable_listener(clip,UnlistenEvent,source,callback) &&
        unusable_listener(clip,UnlistenEvent,other,callback) && fvm_game_input_set_available(context,0)==FVM_OK);
    return true;
}
