/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original guest handlers for frame-coalesced control changes.
 * RU: Авторские гостевые обработчики кадровых изменений контролов.
 */


/* [GC:] EN: Subscribe or unsubscribe one actual AS3 callback.
 * RU: Установить или снять один действительный обработчик AS3. */
bool change_listener(FVM_Object *clip, Method method, const FVM_Value &control,
                     const FVM_Value &callback)
{
    FVM_Value args[]={control,control,callback},out;
    fvm_value_string(&args[1],"change");
    return call(clip,method,3,args,out)==FVM_OK;
}


/* [GC:] EN: Verify event count, target, type, and live newest value.
 * RU: Проверить число событий, получателя, тип и последнее живое значение. */
bool change_result(FVM_Object *clip,FVM_AVM2Movie &plan,unsigned int count,
                   const FVM_Value &control,double value)
{
    const FVM_Value last=plan.entries[0].state.values[LastEvent];
    CHECK(plan.entries[0].state.values[EventCount].number==count && last.type==FVM_VALUE_OBJECT &&
        load_name(load_slot(last.object,EventName),"change"));
    FVM_Value out;
    CHECK(call(clip,EventTarget,1,&last,out)==FVM_OK && out.object==control.object &&
        numeric(clip,Value,control,value));
    return true;
}


/* [GC:] EN: Two axes, multiple samples, paused and disabled transitions,
 * invalid snapshots, callback reenable during the batch, and detach.
 * RU: Две оси, несколько выборок, пауза и enabled, ошибочные снимки,
 * повторное включение из обработчика в пачке, отключение. */
bool control_changes(FVM_Object *clip,const FVM_Value &klass)
{
    FVM_Context *context=clip->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    CHECK(plan && plan->entries.size()==1);
    FVM_Value callback=plan->entries[0].state.values[RecordEvent],cycle=plan->entries[0].state.values[CycleEnable];
    FVM_ObjectRootScope callback_root(context,callback.object),cycle_root(context,cycle.object);
    plan->entries[0].state.values[EventCount]=number(0);
    fvm_value_undefined(&plan->entries[0].state.values[LastEvent]);
    FVM_GameInputControlInfo axes[2];
    std::memset(axes,0,sizeof(axes));
    for(unsigned int i=0;i<2;++i)
    {
        axes[i].struct_size=sizeof(axes[i]);
        std::strcpy(axes[i].id,i?"AXIS_1":"AXIS_0");
        axes[i].minimum=-1;
        axes[i].maximum=1;
    }
    FVM_GameInputHandle handle=0;
    CHECK(fvm_game_input_set_available(context,1)==FVM_OK &&
        fvm_game_input_attach(context,"pad-change","Frame axes",2,axes,&handle)==FVM_OK);
    FVM_Value device,a,b;
    CHECK(at(clip,DeviceAt,klass,0,device)==FVM_OK &&
        at(clip,ControlAt,device,0,a)==FVM_OK && at(clip,ControlAt,device,1,b)==FVM_OK);
    FVM_ObjectRootScope device_root(context,device.object),a_root(context,a.object),b_root(context,b.object);
    CHECK(change_listener(clip,ListenEvent,a,callback) && change_listener(clip,ListenEvent,b,callback));
    double values[]={0.5,0};
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK && enable(clip,device,true)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && plan->entries[0].state.values[EventCount].number==0);
    values[0]=-0.5;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK);
    values[0]=0.5;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK && enable(clip,device,true)==FVM_OK &&
        fvm_advance(context,0)==FVM_OK && plan->entries[0].state.values[EventCount].number==0 &&
        fvm_gc_collect(context,0)==FVM_OK && fvm_movieclip_advance(context,clip,1)==FVM_OK &&
        change_result(clip,*plan,1,a,0.5));
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK &&
        fvm_movieclip_advance(context,clip,2)==FVM_OK && change_result(clip,*plan,1,a,0.5));
    values[0]=1;
    values[1]=-0.25;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK);
    context->player9_system_paused=true;
    CHECK(fvm_movieclip_advance(context,clip,1)==FVM_OK && plan->entries[0].state.values[EventCount].number==1);
    context->player9_system_paused=false;
    CHECK(fvm_movieclip_advance(context,clip,1)==FVM_OK &&
        change_result(clip,*plan,3,b,-0.25) && numeric(clip,Value,a,1));
    values[0]=0;
    values[1]=2;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_INVALID_ARGUMENT &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && change_result(clip,*plan,3,b,-0.25) &&
        numeric(clip,Value,a,1));
    /* EN: Disable/re-enable from the first guest handler cancels the second
     * control's already captured change; later changes still deliver normally.
     * RU: Переключение enabled первым обработчиком отменяет второе снятое
     * изменение; последующие изменения доставляются нормально. */
    CHECK(change_listener(clip,ListenEvent,a,cycle));
    values[1]=0;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && change_result(clip,*plan,4,a,0) &&
        flag(clip,Enabled,device,true) && numeric(clip,Value,b,0));
    CHECK(change_listener(clip,UnlistenEvent,a,cycle));
    values[1]=0.75;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && change_result(clip,*plan,5,b,0.75));
    values[0]=0.25;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK && enable(clip,device,false)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && enable(clip,device,true)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && plan->entries[0].state.values[EventCount].number==5);
    CHECK(change_listener(clip,UnlistenEvent,a,callback));
    values[0]=0.5;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && plan->entries[0].state.values[EventCount].number==5);
    CHECK(change_listener(clip,ListenEvent,a,callback) &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && plan->entries[0].state.values[EventCount].number==5);
    values[0]=0.25;
    CHECK(fvm_game_input_publish(context,handle,2,values)==FVM_OK && fvm_game_input_detach(context,handle)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && plan->entries[0].state.values[EventCount].number==5 &&
        flag(clip,Enabled,device,false) && fvm_game_input_set_available(context,0)==FVM_OK);
    return true;
}


/* EN: Probe the private capture boundary without executing a guest handler:
 * fresh host samples cannot join an in-progress dispatch; interrupted pending
 * bits survive until the next boundary.
 * RU: Проверить границу снимка: новые выборки не входят в текущую доставку,
 * недоставленные отметки сохраняются до следующей границы. */
bool native_change_boundary(FVM_Context *context)
{
    CHECK(fvm_game_input_set_available(context,1)==FVM_OK);
    FVM_GameInputHandle handle=0,tokens[FVM_GAME_INPUT_MAX_DEVICES];
    CHECK(attach(context,"pad-native-boundary",handle));
    double value=0.5;
    CHECK(fvm_game_input_publish(context,handle,1,&value)==FVM_OK &&
        fvm_game_input_frame_changes(context,tokens)==1 && tokens[0]==handle);
    value=0.75;
    CHECK(fvm_game_input_publish(context,handle,1,&value)==FVM_OK &&
        fvm_game_input_take_change(context,handle,0) && !fvm_game_input_take_change(context,handle,0));
    CHECK(fvm_game_input_frame_changes(context,tokens)==1 &&
        fvm_game_input_frame_changes(context,tokens)==1 && tokens[0]==handle &&
        fvm_game_input_take_change(context,handle,0) &&
        fvm_game_input_frame_changes(context,tokens)==0);
    value=1;
    CHECK(fvm_game_input_publish(context,handle,1,&value)==FVM_OK &&
        fvm_game_input_frame_changes(context,tokens)==1);
    fvm_game_input_clear_changes(context,handle);
    CHECK(!fvm_game_input_take_change(context,handle,0) &&
        fvm_game_input_frame_changes(context,tokens)==0 &&
        fvm_game_input_set_available(context,0)==FVM_OK);
    return true;
}
