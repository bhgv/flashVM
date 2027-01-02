/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise script calls with a live AIR lease and without one.
 * RU: Проверить вызовы скрипта с действующим кадром AIR и без него.
 */
FVM_Result run(FVM_Object *, Slot, const FVM_Value *, FVM_Value &);
FVM_Context *bounded_guest; /* Temporary limit probe / Временная проверка лимита. */
Slot guest_case; /* Selected closure / Выбранное замыкание. */
bool guest_ok; /* Checked the complete call / Проверен весь вызов. */


/* EN: Probe receiver, bad arguments, result and exception channels.
 * RU: Проверить получателя, ошибки аргументов, результат и исключение. */
bool guest_probe(FREObject receiver, FREObject &result)
{
    const uint8_t name[] = "read";
    const uint8_t missing[] = "code";
    const uint8_t text[] = {'a',0,'b',0};
    FREObject arg = 0;
    CHECK(FRENewObjectFromDouble(5,&arg) == FRE_OK);
    FREObject out = receiver, thrown = receiver;
    if (bounded_guest)
    {
        unsigned long &limit = bounded_guest->runtime->config.instruction_limit;
        const unsigned long normal = limit;
        limit = bounded_guest->avm1_steps+3;
        const FREResult status = FRECallObjectMethod(receiver,name,1,&arg,&out,&thrown);
        limit = normal;
        CHECK(status == FRE_ILLEGAL_STATE && out == receiver && thrown == receiver);
        CHECK(FRECallObjectMethod(receiver,name,1,&arg,0,0) == FRE_ILLEGAL_STATE);
        result = arg;
        return true;
    }
    if (guest_case == End)
    {
        CHECK(FRECallObjectMethod(receiver,name,1,&arg,&out,&thrown) == FRE_ILLEGAL_STATE);
        return out == receiver && thrown == receiver;
    }
    FREObject bad = reinterpret_cast<FREObject>(&starts);
    CHECK(FRECallObjectMethod(receiver,name,1,&bad,&out,&thrown) == FRE_INVALID_OBJECT);
    CHECK(FRECallObjectMethod(receiver,missing,0,0,&out,&thrown) == FRE_NO_SUCH_NAME);
    CHECK(out == receiver && thrown == receiver);
    if (guest_case == StoreValue)
    {
        CHECK(FRENewObjectFromUTF8(sizeof(text),text,&arg) == FRE_OK);
        CHECK(FRECallObjectMethod(receiver,name,1,&arg,&out,&thrown) == FRE_OK);
        CHECK(!out && thrown == receiver);
        return true;
    }
    double number = 0;
    if (guest_case == ThrowError)
    {
        CHECK(FRECallObjectMethod(receiver,name,1,&arg,&out,&thrown) == FRE_ACTIONSCRIPT_ERROR);
        FREObjectType type;
        CHECK(out == receiver && thrown != receiver && FREGetObjectType(thrown,&type) == FRE_OK);
        CHECK(type == FRE_TYPE_OBJECT);
        const uint8_t label[] = "name", detail[] = "message", id[] = "errorID", stack[] = "getStackTrace";
        const uint8_t *bytes = 0;
        uint32_t length = 0;
        CHECK(FREGetObjectProperty(thrown,stack,&out,0) == FRE_NO_SUCH_NAME && out == receiver);
        CHECK(FRESetObjectProperty(thrown,id,arg,0) == FRE_READ_ONLY);
        CHECK(FRESetObjectProperty(thrown,label,arg,0) == FRE_READ_ONLY);
        CHECK(FREGetObjectProperty(thrown,label,&out,0) == FRE_OK);
        CHECK(FREGetObjectAsUTF8(out,&length,&bytes) == FRE_OK && length == sizeof("TypeError"));
        CHECK(!std::memcmp(bytes,"TypeError",length));
        CHECK(FREGetObjectProperty(thrown,detail,&out,0) == FRE_OK);
        CHECK(FREGetObjectAsUTF8(out,&length,&bytes) == FRE_OK && length > 1);
        CHECK(FREGetObjectProperty(thrown,id,&out,0) == FRE_OK);
        CHECK(FREGetObjectAsDouble(out,&number) == FRE_OK && number == 1009);
        result = thrown;
        return true;
    }
    if (guest_case == ThrowValue)
    {
        CHECK(FRECallObjectMethod(receiver,name,1,&arg,&out,&thrown) == FRE_ACTIONSCRIPT_ERROR);
        CHECK(out == receiver && FREGetObjectAsDouble(thrown,&number) == FRE_OK && number == 5);
        CHECK(FRECallObjectMethod(receiver,name,1,&arg,0,0) == FRE_ACTIONSCRIPT_ERROR);
        result = thrown;
        return true;
    }
    CHECK(FRECallObjectMethod(receiver,name,1,&arg,&out,&thrown) == FRE_OK);
    CHECK(thrown == receiver && FREGetObjectAsDouble(out,&number) == FRE_OK && number == 12);
    CHECK(FRECallObjectMethod(receiver,name,1,&out,&result,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(result,&number) == FRE_OK && number == 19);
    if (guest_case == MakeRecord)
    {
        return record_access(receiver,bad,arg);
    }
    return true;
}


/* EN: Feed the sole payload to the probe and pass its result to the VM.
 * RU: Проверить единственный объект и передать результат в VM. */
FREObject guest_bridge(FREContext, void *, uint32_t argc, FREObject *argv)
{
    FREObject result = 0;
    guest_ok = argc == 1 && guest_probe(argv[0],result);
    return result;
}


/* [GC:] EN: Use a new payload on each run. Keep it through a collection
 * after the native handles expire. RU: Каждый раз создавать новый объект.
 * Удержать его при сборке после истечения нативных токенов. */
bool guest_calls(FVM_Object *root, const FVM_Value &target, FVM_Object *saved)
{
    FVM_Context *owner = root->owner;
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    for (unsigned int slot = Compute; slot < End; ++slot)
    {
        FVM_Value args[2], pair[2], value;
        args[0] = plan->entries[0].state.values[slot];
        fvm_value_number(args+1,7);
        pair[0] = target;
        const FVM_Result ready = slot == MakeRecord ? run(root,MakeRecord,0,pair[1]) : run(root,Payload,args,pair[1]);
        CHECK(ready == FVM_OK && pair[1].type == FVM_VALUE_OBJECT);
        FVM_ObjectRootScope pin(owner,pair[1].object);
        guest_case = End;
        guest_ok = false;
        CHECK(fvm_value_string(args,"bridge") == FVM_OK);
        args[1] = pair[1];
        CHECK(fvm_function_invoke(owner,saved,0,2,args,&value) == FVM_OK && guest_ok);
        guest_case = static_cast<Slot>(slot);
        if (slot == Compute || slot == MakeRecord)
        {
            bounded_guest = owner;
            guest_ok = false;
            const FVM_Result stopped = run(root,Bridge,pair,value);
            bounded_guest = 0;
            CHECK(stopped == FVM_ERROR && guest_ok && !owner->exception_pending);
        }
        guest_ok = false;
        CHECK(run(root,Bridge,pair,value) == FVM_OK && guest_ok && !owner->exception_pending);
        if (slot == ThrowError)
        {
            CHECK(value.type == FVM_VALUE_OBJECT && value.object);
            CHECK(fvm_avm2::error_value_id(*value.object) == fvm_avm2::NativeTypeError);
            FVM_ObjectRootScope retained(owner,value.object);
            CHECK(fvm_gc_collect(owner,0) == FVM_OK);
            CHECK(fvm_object_get(owner,value.object,"errorID",&value) == FVM_OK && value.number == 1009);
            continue;
        }
        CHECK(fvm_gc_collect(owner,0) == FVM_OK);
        if (slot == StoreValue)
        {
            CHECK(fvm_object_get(owner,pair[1].object,"code",&value) == FVM_OK);
            CHECK(value.type == FVM_VALUE_STRING && value.string_size == 3 && !std::memcmp(value.string,"a\0b",3));
        }
        else
        {
            CHECK(value.type == FVM_VALUE_NUMBER && value.number == (slot == ThrowValue ? 5 : 19));
        }
    }
    return true;
}
