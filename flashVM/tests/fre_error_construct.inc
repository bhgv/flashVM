/* Copyright (c) 2027 bhgv
 * [GC:] EN: Check error identity, exact memory charge and message lifetime.
 * RU: Проверить тип ошибки, точную стоимость и время жизни сообщения.
 */


/* [GC:] EN: Keep the output sentinel intact until successful construction.
 * RU: Сохранять выходной маркер до успешного создания. */
bool exercise_errors(FREObject sentinel, bool guest)
{
    const uint8_t message[] = {'a',0,'b',0};
    FREObject result = sentinel, thrown = sentinel, args[2], field = 0;
    CHECK(FRENewObjectFromUTF8(sizeof(message),message,args) == FRE_OK);
    CHECK(FRENewObjectFromDouble(1.5,args+1) == FRE_OK);
    CHECK(FRENewObject(name("flash.errors.TypeError"),0,0,&result,&thrown) == FRE_NO_SUCH_NAME);
    CHECK(FRENewObject(name("IOError"),0,0,&result,0) == FRE_NO_SUCH_NAME);
    CHECK(FRENewObject(name("Error"),3,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Error"),1,&sentinel,&result,0) == FRE_INVALID_OBJECT);
    CHECK(FRENewObject(name("TypeError"),1,args+1,&result,0) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObject(name("Error"),2,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromDouble(2147483648.0,args+1) == FRE_OK);
    CHECK(FRENewObject(name("Error"),2,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromDouble(-2147483648.0,args+1) == FRE_OK);
    size_t &available = fvm_fre::current->available;
    const size_t cost = sizeof(FVM_Object)+6U*sizeof(FVM_Value)+sizeof(message);
    const size_t saved = available;
    CHECK(saved > cost);
    available = cost-1;
    CHECK(FRENewObject(name("flash.errors.IOError"),2,args,&result,&thrown) == FRE_INSUFFICIENT_MEMORY);
    CHECK(result == sentinel && thrown == sentinel && available == cost-1);
    available = cost;
    CHECK(FRENewObject(name("flash.errors::IOError"),2,args,&result,&thrown) == FRE_OK);
    CHECK(!available && thrown == sentinel);
    available = saved-cost;
    CHECK(fvm_gc_collect(probe.owner,0) == (guest ? FVM_INVALID_ARGUMENT : FVM_OK));
    CHECK(typed(result,FRE_TYPE_OBJECT));
    CHECK(FREGetObjectProperty(result,name("message"),&field,0) == FRE_OK);
    const uint8_t *copy = 0;
    uint32_t length = 0;
    CHECK(FREGetObjectAsUTF8(field,&length,&copy) == FRE_OK && length == sizeof(message));
    CHECK(!std::memcmp(copy,message,length));
    double code = 0;
    CHECK(FREGetObjectProperty(result,name("errorID"),&field,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(field,&code) == FRE_OK && code == -2147483648.0);
    CHECK(FRENewObject(name("RangeError"),0,0,&result,0) == FRE_OK);
    CHECK(FREGetObjectProperty(result,name("errorID"),&field,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(field,&code) == FRE_OK && code == 0);
    CHECK(FRENewObject(name("Error"),1,args,&result,0) == FRE_OK);
    return FRENewObject(name("flash.errors.EOFError"),0,0,&result,0) == FRE_OK;
}
