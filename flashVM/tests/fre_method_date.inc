/* Copyright (c) 2027 bhgv
 * [GC:] EN: Date members on live callback tokens in both FlashVM engines.
 * RU: Свойства и методы Date на токенах обработчика в обоих режимах FlashVM.
 */


/* EN: Read one named property from an object and compare it as Number to expected.
 * RU: Прочитать свойство объекта по имени и сравнить Number с expected. */
bool numeric_field(FREObject receiver, const char *property, double expected)
{
    FREObject out = sentinel();
    double number = 0;
    CHECK(FREGetObjectProperty(receiver,name(property),&out,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(out,&number) == FRE_OK && number == expected);
    return true;
}


/* [GC:] EN: Test the millisecond epoch, local components, normalization,
 * transient tokens, both AMF date encodings and rejection without mutation.
 * RU: Проверить эпоху, местное время, нормализацию, временные токены,
 * оба формата AMF и сохранность даты при ошибке. */
bool date_fields()
{
    FREObject date = 0, out = sentinel(), exception = sentinel(), bytes = 0;
    FREObjectType type = FRE_TYPE_NULL;
    FREObject args[8] = {0};
    CHECK(FRENewObject(name("Date"),0,0,&date,0) == FRE_OK);
    CHECK(FREGetObjectType(date,&type) == FRE_OK && type == FRE_TYPE_OBJECT);
    CHECK(FRENewObjectFromDouble(0,&args[0]) == FRE_OK);
    CHECK(FRENewObject(name("Date"),1,args,&date,&exception) == FRE_OK && exception == sentinel());
    CHECK(numeric_field(date,"time",0) && numeric_field(date,"dayUTC",4) && numeric_field(date,"fullYearUTC",1970));
    CHECK(get(date,"valueOf",0) && get(date,"getUTCDate",1));
    CHECK(FRENewObjectFromDouble(2024,&args[0]) == FRE_OK);
    CHECK(FRENewObjectFromDouble(1,&args[1]) == FRE_OK);
    CHECK(FRENewObjectFromDouble(29,&args[2]) == FRE_OK);
    CHECK(FRENewObject(name("Date"),3,args,&date,0) == FRE_OK);
    CHECK(numeric_field(date,"date",29) && get(date,"getMonth",1) && get(date,"getFullYear",2024));
    CHECK(FRECallObjectMethod(date,name("setUTCFullYear"),3,args,&out,0) == FRE_OK);
    CHECK(numeric_field(date,"monthUTC",1) && numeric_field(date,"dateUTC",29));
    CHECK(FRENewObjectFromDouble(24,&args[0]) == FRE_OK);
    CHECK(FRENewObjectFromDouble(0,&args[1]) == FRE_OK);
    args[2] = args[1];
    args[3] = args[1];
    CHECK(FRECallObjectMethod(date,name("setUTCHours"),4,args,&out,0) == FRE_OK);
    double time = 0;
    CHECK(FREGetObjectAsDouble(out,&time) == FRE_OK && time == 1709251200000.0);
    CHECK(numeric_field(date,"monthUTC",2) && numeric_field(date,"dateUTC",1));
    CHECK(FRESetObjectProperty(date,name("millisecondsUTC"),args[0],0) == FRE_OK);
    CHECK(get(date,"getTime",time+24));
    for (unsigned int encoding = 0; encoding <= 3; encoding += 3)
    {
        CHECK(FRENewObject(name("ByteArray"),0,0,&bytes,0) == FRE_OK);
        CHECK(FRENewObjectFromUint32(encoding,&args[0]) == FRE_OK);
        CHECK(FRESetObjectProperty(bytes,name("objectEncoding"),args[0],0) == FRE_OK);
        CHECK(FRECallObjectMethod(bytes,name("writeObject"),1,&date,0,0) == FRE_OK);
        CHECK(at(bytes,encoding ? 10 : 11) && seek(bytes,0));
        CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,0) == FRE_OK);
        CHECK(get(out,"getTime",time+24) && numeric_field(out,"millisecondsUTC",24));
        CHECK(FRESetObjectProperty(out,name("time"),args[1],0) == FRE_OK);
        CHECK(get(out,"valueOf",0) && get(date,"getTime",time+24));
    }
    out = sentinel();
    CHECK(FRENewObject(name("Date"),8,args,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Date"),1,&bytes,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(date,name("setTime"),1,&out,&out,&exception) == FRE_INVALID_OBJECT);
    CHECK(FRECallObjectMethod(date,name("setTime"),2,args,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(date,name("toString"),0,0,&out,&exception) == FRE_NO_SUCH_NAME);
    CHECK(FRESetObjectProperty(date,name("dayUTC"),args[0],0) == FRE_NO_SUCH_NAME);
    CHECK(FRESetObjectProperty(date,name("time"),bytes,0) == FRE_TYPE_MISMATCH);
    CHECK(FREGetObjectProperty(date,name("unknown"),&out,&exception) == FRE_NO_SUCH_NAME);
    CHECK(out == sentinel() && exception == sentinel() && get(date,"getTime",time+24));
    CHECK(FRENewObjectFromDouble(-1234.75,&args[0]) == FRE_OK);
    CHECK(FRECallObjectMethod(date,name("setTime"),1,args,0,0) == FRE_OK && get(date,"getTime",-1234));
    return true;
}


/* EN: One allocating setter or constructor at the precise token boundary.
 * RU: Проверить запись с результатом или конструктор на точной границе токена. */
FREObject date_edge(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject result = sentinel(), exception = sentinel();
    const FREResult status = argc == 1 ? FRENewObject(name("Date"),1,argv,&result,&exception) :
        FRECallObjectMethod(argv[0],name("setTime"),1,argv+1,&result,&exception);
    passed = exception == sentinel() && (short_budget ?
        status == FRE_INSUFFICIENT_MEMORY && result == sentinel() : status == FRE_OK && result && result != sentinel());
    return passed && !short_budget ? result : 0;
}


/* [GC:] EN: Inspect owner values after the callback. A failed result token
 * must not publish the new timestamp. RU: Проверить значения после вызова.
 * При нехватке места для результата нельзя публиковать новую дату. */
bool date_budget(FVM_Context *owner, bool creating)
{
    FVM_Value args[2], out;
    CHECK(fvm_date_calendar::timestamp(owner,17,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    args[1] = number(42);
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,date_edge,0,creating ? 1 : 2,creating ? args+1 : args,&out) == FVM_OK);
    CHECK(passed && args[0].object->resource_result.number == (!creating && !short_budget ? 42 : 17));
    return short_budget || (creating ? fvm_date_calendar::native(owner,out) && out.object->resource_result.number == 42 :
        out.type == FVM_VALUE_NUMBER && out.number == 42);
}
