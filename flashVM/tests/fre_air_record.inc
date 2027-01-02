/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise fixed public traits of an ABC class from an AIR extension.
 * RU: Проверить публичные члены класса ABC из расширения AIR.
 */
enum RecordName { Base = FirstSlot+End-1, Record, Access, IntName, Reject };
enum RecordMethod { Cinit = End, Iinit, ReadMethod, GetValue, SetValue, GetReject, SetReject, TotalMethods };


/* EN: Add the signatures, sealed GuestRecord traits and script class slot.
 * RU: Добавить сигнатуры, члены закрытого GuestRecord и слот класса в скрипте. */
void record_traits(Bytes &abc)
{
    const unsigned char script[] = {
        0,0,0,0, 1,0,0,0,0, 1,0,0,0,0, 0,0,0,0, 1,0,0,0,0, 0,0,0,0, 1,0,0,0,0,
        0,1,Record,Base,1,0,Iinit,6,Code,0,1,IntName,0,MethodName,1,0,ReadMethod,
        Access,2,0,GetValue,Access,3,0,SetValue,Reject,2,0,GetReject,Reject,3,0,SetReject,
        Cinit,0,1,0,End
    };
    abc.insert(abc.end(),script,script+sizeof(script));
}


/* EN: Throw on a falsy argument, otherwise store it in code. Both reject accessors throw.
 * RU: Ложный аргумент бросить, иначе сохранить в code. Оба аксессора reject бросают исключения. */
void record_bodies(Bytes &abc)
{
    const unsigned char init[] = {0x47};
    const unsigned char create[] = {0xd0,0x49,0,0xd1,0x11,2,0,0,0xd1,0x03,0xd0,0xd1,0x6d,1,0x47};
    const unsigned char read[] = {0xd0,0x6c,1,0xd1,0xa0,0x48};
    const unsigned char get[] = {0xd0,0x6c,1,0x48};
    const unsigned char set[] = {0xd0,0xd1,0x6d,1,0x47};
    const unsigned char failRead[] = {0xd0,0x6c,1,0x03};
    const unsigned char failWrite[] = {0xd1,0x03};
    body(abc,Cinit,1,1,2,2,init,sizeof(init));
    body(abc,Iinit,2,2,3,3,create,sizeof(create));
    body(abc,ReadMethod,2,2,3,3,read,sizeof(read));
    body(abc,GetValue,1,1,3,3,get,sizeof(get));
    body(abc,SetValue,2,2,3,3,set,sizeof(set));
    body(abc,GetReject,1,1,3,3,failRead,sizeof(failRead));
    body(abc,SetReject,1,2,3,3,failWrite,sizeof(failWrite));
}


/* [GC:] EN: Construct a separate object from an extension. A failed
 * constructor must not publish the receiver. RU: Создать отдельный объект
 * из расширения. Не выдавать получателя при исключении в конструкторе. */
bool record_create(FREObject original, FREObject arg, FREObject bad)
{
    const uint8_t name[] = "GuestRecord", other[] = "demo::GuestRecord", field[] = "code";
    FREObject result = original, thrown = original, zero = 0, value = 0;
    double scalar = 0;
    CHECK(FRENewObject(other,1,&arg,&result,&thrown) == FRE_NO_SUCH_NAME);
    CHECK(FRENewObject(name,1,&bad,&result,&thrown) == FRE_INVALID_OBJECT);
    CHECK(result == original && thrown == original);
    CHECK(FRENewObjectFromDouble(0,&zero) == FRE_OK);
    CHECK(FRENewObject(name,1,&zero,&result,&thrown) == FRE_ACTIONSCRIPT_ERROR);
    CHECK(result == original && FREGetObjectAsDouble(thrown,&scalar) == FRE_OK && scalar == 0);
    CHECK(FRENewObject(name,1,&zero,&result,0) == FRE_ACTIONSCRIPT_ERROR && result == original);
    thrown = original;
    CHECK(FRENewObject(name,1,&arg,&result,&thrown) == FRE_OK && thrown == original);
    CHECK(FREGetObjectProperty(result,field,&value,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(value,&scalar) == FRE_OK && scalar == 5);
    CHECK(FREGetObjectProperty(original,field,&value,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(value,&scalar) == FRE_OK && scalar == 7);
    return true;
}


/* EN: Check coercion, exception output and the original receiver after throw.
 * RU: Проверить приведение, выход исключения и исходного получателя после throw. */
bool record_access(FREObject receiver, FREObject bad, FREObject arg)
{
    const uint8_t field[] = "code", value[] = "value", method[] = "read", reject[] = "reject";
    FREObject out = receiver, thrown = receiver, number = 0;
    FREObjectType type;
    double scalar = 0;
    CHECK(record_create(receiver,arg,bad));
    CHECK(FREGetObjectType(receiver,&type) == FRE_OK && type == FRE_TYPE_OBJECT);
    CHECK(FREGetObjectProperty(receiver,method,&out,0) == FRE_NO_SUCH_NAME && out == receiver);
    CHECK(FRESetObjectProperty(receiver,value,bad,&thrown) == FRE_INVALID_OBJECT && thrown == receiver);
    CHECK(FRENewObjectFromDouble(11.9,&number) == FRE_OK);
    CHECK(FRESetObjectProperty(receiver,field,number,0) == FRE_OK);
    CHECK(FREGetObjectProperty(receiver,value,&out,&thrown) == FRE_OK && thrown == receiver);
    CHECK(FREGetObjectAsDouble(out,&scalar) == FRE_OK && scalar == 11);
    CHECK(FREGetObjectProperty(receiver,reject,&out,&thrown) == FRE_ACTIONSCRIPT_ERROR);
    CHECK(FREGetObjectAsDouble(thrown,&scalar) == FRE_OK && scalar == 11);
    CHECK(FRESetObjectProperty(receiver,reject,arg,&thrown) == FRE_ACTIONSCRIPT_ERROR);
    CHECK(FREGetObjectAsDouble(thrown,&scalar) == FRE_OK && scalar == 5);
    CHECK(FREGetObjectProperty(receiver,reject,&out,0) == FRE_ACTIONSCRIPT_ERROR);
    CHECK(FREGetObjectProperty(receiver,field,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(out,&scalar) == FRE_OK && scalar == 11);
    CHECK(FRESetObjectProperty(receiver,value,arg,0) == FRE_OK);
    CHECK(FRECallObjectMethod(receiver,method,1,&arg,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(out,&scalar) == FRE_OK && scalar == 10);
    return true;
}
