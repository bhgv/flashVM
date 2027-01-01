/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise typed geometry across a real FRE frame.
 * RU: Проверить типизированную геометрию в настоящем вызове FRE.
 */


/* EN: Check a direct field, without a guest conversion.
 * RU: Проверить собственное поле без скриптового преобразования. */
bool field(FREObject object, const char *key, double expected)
{
    FREObject value = 0;
    double number = 0;
    return FREGetObjectProperty(object,name(key),&value,0) == FRE_OK &&
        FREGetObjectAsDouble(value,&number) == FRE_OK && number == expected;
}


/* [GC:] EN: Verify aliases, omitted coordinates, GC roots and exact field
 * selection. The result remains a native Rectangle after token extraction.
 * RU: Проверить имена, значения по умолчанию, корни и выбор полей.
 * При извлечении из массива сохраняется тип Rectangle. */
bool exercise_geometry(bool guest)
{
    FREObject point = 0, rectangle = 0, array = 0, flag = 0;
    FREObject args[4];
    CHECK(FRENewObjectFromDouble(-1.25,args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(2,args+1) == FRE_OK);
    CHECK(FRENewObjectFromInt32(12,args+2) == FRE_OK);
    CHECK(FRENewObjectFromDouble(4.5,args+3) == FRE_OK);
    CHECK(FRENewObjectFromBool(1,&flag) == FRE_OK);
    CHECK(FRENewObject(name("flash.geom::Point"),1,args,&point,0) == FRE_OK);
    CHECK(typed(point,FRE_TYPE_OBJECT) && field(point,"x",-1.25) && field(point,"y",0));
    CHECK(FRENewObject(name("flash.geom.Rectangle"),4,args,&rectangle,0) == FRE_OK);
    CHECK(typed(rectangle,FRE_TYPE_OBJECT) && field(rectangle,"width",12) && field(rectangle,"height",4.5));
    FREObject prior = point, exception = flag;
    CHECK(FRENewObject(name("Point"),3,args,&prior,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Rectangle"),1,&flag,&prior,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FREGetObjectProperty(point,name("width"),&prior,&exception) == FRE_NO_SUCH_NAME);
    CHECK(FREGetObjectProperty(rectangle,name("bottomRight"),&prior,0) == FRE_NO_SUCH_NAME);
    CHECK(FRESetObjectProperty(rectangle,name("x"),flag,&exception) == FRE_TYPE_MISMATCH);
    CHECK(prior == point && exception == flag && field(rectangle,"x",-1.25));
    CHECK(FRESetObjectProperty(rectangle,name("x"),args[1],0) == FRE_OK);
    CHECK(FRENewObject(name("Array"),1,&rectangle,&array,0) == FRE_OK);
    if (!guest)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    FREObject cell = 0;
    CHECK(FREGetArrayElementAt(array,0,&cell) == FRE_OK && field(cell,"x",2));
    CHECK(FRENewObject(name("flash.geom.Point"),0,0,&point,0) == FRE_OK && field(point,"x",0));
    CHECK(FRENewObject(name("flash.geom::Rectangle"),0,0,&rectangle,0) == FRE_OK && field(rectangle,"height",0));
    return true;
}


/* [GC:] EN: Require four fields plus token and root. Keep both outputs
 * unchanged one byte below the boundary.
 * RU: Требуются четыре поля, токен и корень. При нехватке байта оба
 * выхода сохраняются. */
FREObject geometry_budget(FREContext, void *, uint32_t, FREObject[])
{
    FREObject result = reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
    FREObject prior = result, exception = result;
    const FREResult status = FRENewObject(name("Rectangle"),0,0,&result,&exception);
    probe.valid = exception == prior && (probe.short_budget ?
        status == FRE_INSUFFICIENT_MEMORY && result == prior : status == FRE_OK && result && result != prior);
    return probe.valid && !probe.short_budget ? result : 0;
}
