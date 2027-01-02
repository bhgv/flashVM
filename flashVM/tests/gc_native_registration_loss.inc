/* Copyright (c) 2027 bhgv
 * [GC:] EN: Native registration replacement and lease revocation are actual
 * owner root losses even if no new objects are allocated.
 * RU: Замена нативной регистрации и отзыв lease снимают корни владельца,
 * даже если новых объектов не выделяется.
 */


/* EN: No-op native callback; never retain an argument. RU: Пустой callback. */
static FVM_Result idle_callback(FVM_Context *,FVM_Object *,unsigned int,const FVM_Value *,FVM_Value *out,void *)
{
    fvm_value_undefined(out);
    return FVM_OK;
}


/* EN: No-op stack callback. RU: Пустой стековый callback. */
static FVM_Result idle_stack(FVM_Context *,FVM_Stack *stack,void *)
{
    return fvm_stack_clear(stack);
}


/* EN: Empty Lua-like callback. RU: Пустой Lua-подобный callback. */
static int idle_cfunction(FVM_Stack *)
{
    return 0;
}


/* [GC:] EN: Compare identical registrations, actual replacement and revoke.
 * Resume only after clearing every registration; the worker should detach the
 * captures without requiring another managed allocation.
 * RU: Сравнить повтор регистрации, замену и отзыв. Возобновить после снятия
 * всех регистраций; сборщик должен освободить захваты без новых объектов. */
static void registrations(FVM_Runtime *runtime)
{
    FVM_Context *context=0;
    CHECK(fvm_context_create(runtime,&context)==FVM_OK);
    CHECK(fvm_gc_mode(context,FVM_GC_SUSPENDED)==FVM_OK);
    FVM_Object *first=object(context),*second=object(context),*third=object(context),*capture=object(context);
    FVM_Object *stack_capture=object(context);
    CHECK(fvm_register_function_rooted(context,"ownerCapture",idle_callback,0,first)==FVM_OK);
    CHECK(fvm_register_constructor_rooted(context,"OwnerConstructor",idle_callback,0,second)==FVM_OK);
    CHECK(fvm_stack_register_rooted(context,"ownerStack",idle_stack,0,third)==FVM_OK);
    CHECK(fvm_stack_register_cfunction(context,"ownerCFunction",idle_cfunction,stack_capture)==FVM_OK);
    FVM_Value cached;
    CHECK(fvm_get_global(context,"ownerCapture",&cached)==FVM_OK && cached.type==FVM_VALUE_OBJECT);
    FVM_NativeLease lease=0;
    FVM_Object *fn=0;
    CHECK(fvm_native_lease_create(context,idle_callback,0,capture,&fn,&lease)==FVM_OK);
    CHECK(fvm_gc_pin(context,fn)==FVM_OK);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    const size_t initial=context->objects.size();
    CHECK(context->gc_background.loss_debt==0 && context->gc_allocations==0);
    CHECK(fvm_register_function_rooted(context,"ownerCapture",idle_callback,0,first)==FVM_OK);
    CHECK(fvm_register_constructor_rooted(context,"OwnerConstructor",idle_callback,0,second)==FVM_OK);
    CHECK(fvm_stack_register_rooted(context,"ownerStack",idle_stack,0,third)==FVM_OK);
    CHECK(fvm_stack_register_cfunction(context,"ownerCFunction",idle_cfunction,stack_capture)==FVM_OK);
    CHECK(context->gc_background.loss_debt==0);
    CHECK(fvm_register_function_rooted(context,"ownerCapture",idle_callback,0,0)==FVM_OK);
    CHECK(fvm_register_constructor_rooted(context,"OwnerConstructor",idle_callback,0,0)==FVM_OK);
    CHECK(fvm_stack_register_rooted(context,"ownerStack",idle_stack,0,0)==FVM_OK);
    CHECK(fvm_stack_register_cfunction(context,"ownerCFunction",idle_cfunction,0)==FVM_OK);
    CHECK(context->gc_background.loss_debt==5);
    CHECK(fvm_native_lease_revoke(context,lease)==FVM_OK);
    CHECK(context->gc_background.loss_debt==7);
    CHECK(fvm_native_lease_revoke(context,lease)==FVM_NOT_FOUND);
    CHECK(context->gc_background.loss_debt==7 && context->gc_allocations==0);
    CHECK(fvm_gc_mode(context,100)==FVM_OK);
    FVM_GCBackgroundStats before,after;
    fvm_gc_background_stats(context,&before);
    for (unsigned int turn=0;turn<3000 && !fvm_gc_background_idle(context);++turn)
    {
        CHECK(fvm_gc_background_step(context,0)==FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    fvm_gc_background_stats(context,&after);
    CHECK(fvm_gc_background_idle(context) && context->gc_background.loss_debt==0);
    CHECK(after.submitted==before.submitted+1 && after.completed==before.completed+1);
    CHECK(context->objects.size()+6==initial);
    CHECK(fvm_gc_unpin(context,fn)==FVM_OK);
    fvm_context_destroy(context);
    puts("PASS native registration/lease ownership loss");
}
