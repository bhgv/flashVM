/* Copyright (c) 2027 bhgv
 * [GC:] EN: Private FRE record creation, callback lifetime and exact budgets.
 * RU: Проверить создание записи FRE, срок действия и точные бюджеты.
 */


/* [GC:] EN: Retain a cyclic record, then add a second field via a new token.
 * RU: Удержать циклическую запись и добавить поле через новый токен. */
bool build_record(FREObject &record)
{
    FREObject value = 0, alias = 0, exception = record;
    CHECK(FRENewObject(name("Object"),0,0,&record,0) == FRE_OK);
    CHECK(FRENewObjectFromInt32(42,&value) == FRE_OK);
    CHECK(FRESetObjectProperty(record,name("self"),record,&exception) == FRE_OK && !exception);
    CHECK(FREGetObjectProperty(record,name("self"),&alias,0) == FRE_OK && alias != record);
    CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    CHECK(FRESetObjectProperty(alias,name("имя"),value,0) == FRE_OK);
    CHECK(FRESetObjectProperty(alias,name("7"),value,0) == FRE_OK);
    CHECK(read_number(record,"имя",42) && read_number(record,"7",42));
    CHECK(FRESetObjectProperty(record,name("__proto__"),value,0) == FRE_NO_SUCH_NAME);
    CHECK(FRESetObjectProperty(record,name("constructor"),value,0) == FRE_NO_SUCH_NAME);
    CHECK(FRESetObjectProperty(record,name("missing"),reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1)),0)
        == FRE_INVALID_OBJECT);
    CHECK(FREGetObjectProperty(record,name("missing"),&alias,0) == FRE_NO_SUCH_NAME);
    return true;
}


/* [GC:] EN: The next callback may replace an existing field only.
 * RU: В следующем вызове можно только заменить существующее поле. */
FREObject record_call(FREContext, void *, uint32_t argc, FREObject args[])
{
    FREObject result = 0;
    probe.valid = argc ? (FRESetObjectProperty(args[0],name("later"),0,0) == FRE_NO_SUCH_NAME &&
        FRESetObjectProperty(args[0],name("7"),0,0) == FRE_OK) : build_record(result);
    return result;
}


/* EN: One named field costs the slot plus its key and terminator.
 * RU: Для именного поля нужны ячейка, имя и нулевой терминатор. */
FREObject record_edge(FREContext, void *shortage, uint32_t, FREObject[])
{
    FREObject record = 0;
    probe.valid = FRENewObject(name("Object"),0,0,&record,0) == FRE_OK &&
        FRESetObjectProperty(record,name("key"),0,0) == (shortage ? FRE_INSUFFICIENT_MEMORY : FRE_OK);
    if (!shortage)
    {
        probe.valid = probe.valid && FRESetObjectProperty(record,name("key"),0,0) == FRE_OK;
    }
    return record;
}


/* [GC:] EN: Check persisted identity, revoked creation rights, exact and
 * one-byte-short memory limits without changing the owner after the test.
 * RU: Проверить сохранение объекта, отзыв права создания, точный бюджет
 * и нехватку байта. Восстановить настройки владельца. */
bool creation(FVM_Context *owner)
{
    CHECK(fvm_standard_install(owner) == FVM_OK);
    FVM_Value result, unused;
    CHECK(fvm_fre_invoke(owner,&probe,record_call,0,0,0,&result) == FVM_OK && probe.valid);
    CHECK(result.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope root(owner,result.object);
    CHECK(fvm_gc_collect(owner,0) == FVM_OK);
    CHECK(result.object->properties.get("self") && result.object->properties.get("self")->object == result.object);
    CHECK(fvm_fre_invoke(owner,&probe,record_call,0,1,&result,&unused) == FVM_OK && probe.valid);
    CHECK(result.object->indexed.get(7)->type == FVM_VALUE_NULL && !result.object->properties.get("later"));
    const unsigned long prior = owner->runtime->config.memory_limit_bytes;
    for (unsigned i = 0; i < 2; ++i)
    {
        owner->runtime->config.memory_limit_bytes = 3U*sizeof(FVM_Value) + 4U - i;
        CHECK(fvm_fre_invoke(owner,&probe,record_edge,i ? &probe : 0,0,0,&unused) == FVM_OK && probe.valid);
        CHECK(unused.type == FVM_VALUE_OBJECT && !!unused.object->properties.get("key") == !i);
    }
    owner->runtime->config.memory_limit_bytes = prior;
    return true;
}
