/* Copyright (c) 2027 bhgv
 * [GC:] EN: Distinguish cancellation, one-shot delivery and rearmed intervals.
 * RU: Различать отмену, одноразовую доставку и действующий интервал.
 */


/* [GC:] EN: Check that cancellation alone schedules collection, and that
 * an unchanged pending interval does not charge its copied arguments.
 * RU: Проверить отмену как повод сборки, и отсутствие потерь при
 * копировании аргументов остающегося в очереди интервала. */
static void retirement(FVM_Runtime *runtime)
{
    FVM_Context *context=timer_context(runtime);
    CHECK(fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED)==FVM_OK);
    CHECK(fvm_gc_mode(context,FVM_GC_SUSPENDED)==FVM_OK);
    TimerProbe probe;
    FVM_Object *arg=0;
    CHECK(fvm_object_create(context,&arg)==FVM_OK);
    FVM_Value values[]={timer_function(context,&probe),timer_number(5),timer_object(arg),timer_number(0)};
    CHECK(fvm_value_string(&values[3],"cancelled-owned-text")==FVM_OK);
    const FVM_Value interval=timer_call(context,"setInterval",4,values);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    const size_t initial=context->objects.size();
    CHECK(context->gc_background.loss_debt==0);
    CHECK(timer_poll(context,1005)==1 && probe.calls==1);
    CHECK(context->gc_background.loss_debt==0);
    timer_call(context,"clearInterval",1,&interval);
    CHECK(context->gc_background.loss_debt==3 && context->gc_allocations==0);
    timer_call(context,"clearInterval",1,&interval);
    CHECK(context->gc_background.loss_debt==3);
    CHECK(fvm_gc_mode(context,100)==FVM_OK);
    FVM_GCBackgroundStats before,after;
    fvm_gc_background_stats(context,&before);
    for (unsigned int turn=0;turn<3000 && !fvm_gc_background_idle(context);++turn)
    {
        CHECK(fvm_gc_background_step(context,0)==FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    fvm_gc_background_stats(context,&after);
    CHECK(fvm_gc_background_idle(context) && !context->gc_background.loss_debt);
    CHECK(after.submitted==before.submitted+1 && after.completed==before.completed+1);
    CHECK(context->objects.size()+2==initial);
    for (unsigned int turn=0;turn<128;++turn)
    {
        CHECK(fvm_gc_background_step(context,0)==FVM_OK);
    }
    fvm_gc_background_stats(context,&before);
    CHECK(before.submitted==after.submitted);
    fvm_context_destroy(context);
    puts("PASS timer cancellation without allocations and quiet repeat");
}
