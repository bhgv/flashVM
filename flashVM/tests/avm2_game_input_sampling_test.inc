/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original ABC timing and host-offer regression.
 * RU: Авторская проверка времени и предложений хоста через ABC.
 */


/* [GC:] EN: Assign interval in the chosen caller's own ABC.
 * RU: Записать интервал из собственного ABC вызывающего. */
FVM_Result interval(FVM_Object *clip,const FVM_Value &device,double milliseconds)
{
    const FVM_Value args[]={device,number(milliseconds)};
    FVM_Value out;
    return call(clip,SetInterval,2,args,out);
}


/* [GC:] EN: Real frame sampling, positive interval, stale clock, state
 * transitions, guest admission and transactional invalid offers.
 * RU: Выборки реального кадра, интервал, устаревшие часы, переходы,
 * допуск гостя и транзакционные отказы предложений. */
bool sampling(FVM_Object *clip,FVM_Object *old,const FVM_Value &klass)
{
    FVM_Context *context=clip->owner;
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    CHECK(plan && plan->entries.size()==1);
    FVM_Value callback=plan->entries[0].state.values[RecordEvent],device,axis,out;
    FVM_ObjectRootScope callback_root(context,callback.object);
    plan->entries[0].state.values[EventCount]=number(0);
    fvm_value_undefined(&plan->entries[0].state.values[LastEvent]);
    FVM_GameInputHandle handle=0;
    CHECK(fvm_game_input_set_available(context,1)==FVM_OK && attach(context,"pad-sampling",handle) &&
        at(clip,DeviceAt,klass,0,device)==FVM_OK);
    FVM_ObjectRootScope device_root(context,device.object);
    CHECK(at(clip,ControlAt,device,0,axis)==FVM_OK);
    FVM_ObjectRootScope axis_root(context,axis.object);
    int enabled=7;
    unsigned long requested=7;
    CHECK(fvm_game_input_get_sampling(context,handle,&enabled,&requested)==FVM_OK && !enabled && !requested &&
        present(clip,Has,device,"sampleInterval",true) && present(old,In,device,"sampleInterval",false) &&
        numeric(clip,ReadInterval,device,0) && fault(context,interval(clip,device,5),NativeError));
    double value=0.5;
    CHECK(fvm_game_input_offer(context,handle,0,1,&value)==FVM_UNSUPPORTED &&
        enable(clip,device,true)==FVM_OK && fault(context,interval(old,device,5)) &&
        fault(context,call(old,ReadInterval,1,&device,out)) &&
        fault(context,interval(clip,device,-1),NativeRangeError) &&
        numeric(clip,ReadInterval,device,0) && change_listener(clip,ListenEvent,axis,callback));
    CHECK(fvm_game_input_get_sampling(context,handle,&enabled,&requested)==FVM_OK && enabled && !requested &&
        fvm_game_input_offer(context,handle,1,1,&value)==FVM_OK && numeric(clip,Value,axis,0.25));
    value=0.75;
    CHECK(fvm_game_input_offer(context,handle,2,1,&value)==FVM_OK &&
        fvm_advance(context,0)==FVM_OK && numeric(clip,Value,axis,0.25) &&
        plan->entries[0].state.values[EventCount].number==0);
    value=2;
    CHECK(fvm_game_input_offer(context,handle,3,1,&value)==FVM_INVALID_ARGUMENT &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && change_result(clip,*plan,1,axis,0.75));
    value=-0.5;
    CHECK(fvm_game_input_offer(context,handle,2,1,&value)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && change_result(clip,*plan,2,axis,-0.5));
    CHECK(interval(clip,device,10.9)==FVM_OK && numeric(clip,ReadInterval,device,10) &&
        fvm_game_input_get_sampling(context,handle,&enabled,&requested)==FVM_OK && enabled && requested==10);
    value=0.0;
    CHECK(fvm_game_input_offer(context,handle,10,1,&value)==FVM_OK && numeric(clip,Value,axis,0));
    value=0.25;
    CHECK(fvm_game_input_offer(context,handle,19.5,1,&value)==FVM_OK && numeric(clip,Value,axis,0));
    CHECK(fvm_game_input_offer(context,handle,19,1,&value)==FVM_INVALID_ARGUMENT &&
        fvm_game_input_offer(context,handle,20,1,&value)==FVM_OK && numeric(clip,Value,axis,0.25));
    value=1;
    CHECK(interval(clip,device,10)==FVM_OK &&
        fvm_game_input_offer(context,handle,21,1,&value)==FVM_OK && numeric(clip,Value,axis,0.25) &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && change_result(clip,*plan,3,axis,0.25));
    /* EN: New interval resets the acceptance anchor; no duplicate from no offer.
     * RU: Новый интервал сбрасывает начало; без предложения нет повтора. */
    CHECK(interval(clip,device,5)==FVM_OK &&
        fvm_game_input_offer(context,handle,22,1,&value)==FVM_OK && numeric(clip,Value,axis,1) &&
        fvm_movieclip_advance(context,clip,2)==FVM_OK && change_result(clip,*plan,4,axis,1));
    value=-1;
    CHECK(fvm_game_input_set_usable(context,handle,0)==FVM_OK &&
        fvm_game_input_get_sampling(context,handle,&enabled,&requested)==FVM_OK && !enabled && requested==5 &&
        fvm_game_input_offer(context,handle,25,1,&value)==FVM_UNSUPPORTED &&
        fault(context,interval(clip,device,2),NativeError) &&
        fvm_game_input_set_usable(context,handle,1)==FVM_OK &&
        fvm_game_input_offer(context,handle,23,1,&value)==FVM_OK && numeric(clip,Value,axis,-1));
    CHECK(interval(clip,device,0)==FVM_OK);
    value=0.25;
    CHECK(fvm_game_input_offer(context,handle,24,1,&value)==FVM_OK &&
        enable(clip,device,false)==FVM_OK && enable(clip,device,true)==FVM_OK &&
        fvm_movieclip_advance(context,clip,1)==FVM_OK && numeric(clip,Value,axis,-1) &&
        plan->entries[0].state.values[EventCount].number==4);
    CHECK(fvm_game_input_offer(context,handle,25,1,&value)==FVM_OK);
    context->player9_system_paused=true;
    CHECK(fvm_movieclip_advance(context,clip,1)==FVM_OK && numeric(clip,Value,axis,-1));
    context->player9_system_paused=false;
    CHECK(fvm_movieclip_advance(context,clip,1)==FVM_OK && change_result(clip,*plan,5,axis,0.25));
    CHECK(interval(clip,device,2147483647.0)==FVM_OK && numeric(clip,ReadInterval,device,2147483647.0));
    CHECK(fvm_game_input_detach(context,handle)==FVM_OK && numeric(clip,ReadInterval,device,2147483647.0) &&
        fault(context,interval(clip,device,0),NativeError) &&
        fvm_game_input_get_sampling(context,handle,&enabled,&requested)==FVM_NOT_FOUND &&
        fvm_game_input_set_available(context,0)==FVM_OK);
    return true;
}
