/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise native coordinates from actual FRE callbacks.
 * RU: Проверить встроенные координаты из настоящего обработчика FRE.
 */


/* EN: Check a Boolean result and the untouched exception token.
 * RU: Проверить логический результат и неизменность токена исключения. */
bool predicate(FREObject object, const char *method, unsigned argc, FREObject args[], unsigned expected)
{
    FREObject result = 0, exception = object;
    uint32_t value = 2;
    return FRECallObjectMethod(object,name(method),argc,args,&result,&exception) == FRE_OK &&
        exception == object && FREGetObjectAsBool(result,&value) == FRE_OK && value == expected;
}


/* [GC:] EN: Check all admitted methods, half-open edges, aliases, rollback,
 * method identity and collection with live result tokens.
 * RU: Проверить все методы, полуоткрытые границы, совпадение операндов,
 * откат, личность обработчика и сборку мусора при живых токенах. */
bool geometry_calls(bool guest)
{
    FREObject n[6], point = 0, rect = 0, other = 0, result = 0, saved = 0;
    const double values[] = {3,4,6,8,10,DBL_MAX};
    for (unsigned i = 0; i < 6; ++i)
    {
        CHECK(FRENewObjectFromDouble(values[i],n+i) == FRE_OK);
    }
    CHECK(FRENewObject(name("Point"),2,n,&point,0) == FRE_OK);
    CHECK(FRECallObjectMethod(point,name("clone"),0,0,&saved,0) == FRE_OK);
    CHECK(predicate(point,"equals",1,&saved,1));
    CHECK(FRECallObjectMethod(point,name("add"),1,&point,&result,0) == FRE_OK);
    CHECK(field(result,"x",6) && field(result,"y",8) && field(point,"x",3));
    CHECK(FRECallObjectMethod(point,name("normalize"),1,n+4,&result,0) == FRE_OK && !result);
    CHECK(field(point,"x",6) && field(point,"y",8));
    CHECK(FRECallObjectMethod(point,name("subtract"),1,&saved,&result,0) == FRE_OK);
    CHECK(predicate(saved,"equals",1,&result,1));
    CHECK(FRECallObjectMethod(point,name("offset"),2,n,0,0) == FRE_OK);
    CHECK(field(point,"x",9) && field(point,"y",12));
    CHECK(FRENewObject(name("Rectangle"),4,n,&rect,0) == FRE_OK);
    CHECK(FRECallObjectMethod(rect,name("clone"),0,0,&other,0) == FRE_OK);
    CHECK(predicate(rect,"equals",1,&other,1) && predicate(rect,"containsRect",1,&rect,1));
    CHECK(predicate(rect,"contains",2,n,1) && predicate(rect,"containsPoint",1,&point,0));
    CHECK(FRECallObjectMethod(other,name("offsetPoint"),1,&saved,0,0) == FRE_OK);
    CHECK(predicate(rect,"intersects",1,&other,1) && predicate(rect,"containsRect",1,&other,0));
    CHECK(FRECallObjectMethod(rect,name("intersection"),1,&other,&result,0) == FRE_OK);
    if (!guest)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(field(result,"x",6) && field(result,"y",8) && field(result,"width",3) && field(result,"height",4));
    CHECK(FRECallObjectMethod(rect,name("union"),1,&other,&result,0) == FRE_OK);
    CHECK(field(result,"x",3) && field(result,"width",9) && field(result,"height",12));
    CHECK(FRECallObjectMethod(other,name("offset"),2,n,&result,0) == FRE_OK && !result);
    CHECK(predicate(rect,"intersects",1,&other,0));
    CHECK(FRECallObjectMethod(rect,name("intersection"),1,&other,&result,0) == FRE_OK);
    CHECK(predicate(result,"isEmpty",0,0,1) && field(result,"x",0));
    CHECK(FRECallObjectMethod(other,name("setEmpty"),0,0,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(other,name("union"),1,&rect,&result,0) == FRE_OK);
    CHECK(predicate(result,"equals",1,&rect,1));
    CHECK(FRECallObjectMethod(other,name("inflatePoint"),1,&saved,0,0) == FRE_OK);
    CHECK(field(other,"width",6) && field(other,"y",-4));
    CHECK(FRECallObjectMethod(other,name("inflate"),2,n,0,0) == FRE_OK);
    CHECK(field(other,"x",-6) && field(other,"height",16));
    FREObject exception = point, overflow[] = {n[0],n[5]};
    result = point;
    CHECK(FRECallObjectMethod(rect,name("inflate"),2,overflow,&result,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(rect,name("offset"),1,n,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(rect,name("offsetPoint"),1,&rect,&result,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(point,name("union"),1,&rect,&result,0) == FRE_NO_SUCH_NAME);
    CHECK(FRECallObjectMethod(rect,name("toString"),0,0,&result,0) == FRE_NO_SUCH_NAME);
    FVM_Object *owner = fvm_fre::current->find(rect)->object;
    owner->attributes["height"] = FVM_PROPERTY_READ_ONLY;
    CHECK(FRECallObjectMethod(rect,name("inflate"),2,n,&result,&exception) == FRE_READ_ONLY);
    owner->attributes.erase("height");
    owner->watchers["y"] = owner;
    CHECK(FRECallObjectMethod(rect,name("offset"),2,n,&result,0) == FRE_ILLEGAL_STATE);
    owner->watchers.erase("y");
    owner->properties.set("containsRect",number(1));
    CHECK(FRECallObjectMethod(rect,name("containsRect"),1,&rect,&result,0) == FRE_NO_SUCH_NAME);
    owner->properties.erase("containsRect");
    FVM_NativeEntry &method = owner->prototype->methods["offset"];
    const FVM_NativeEntry original = method;
    method = owner->prototype->methods["inflate"];
    const FREResult status = FRECallObjectMethod(rect,name("offset"),2,n,&result,&exception);
    method = original;
    CHECK(status == FRE_NO_SUCH_NAME && result == point && exception == point);
    CHECK(field(rect,"x",3) && field(rect,"y",4) && field(rect,"width",6) && field(rect,"height",8));
    return true;
}


/* [GC:] EN: Two rectangles use twelve value cells, including roots and tokens.
 * RU: Два прямоугольника занимают двенадцать ячеек с корнями и токенами. */
FREObject geometry_call_budget(FREContext, void *, uint32_t, FREObject[])
{
    FREObject rect = 0;
    probe.valid = false;
    if (FRENewObject(name("Rectangle"),0,0,&rect,0) != FRE_OK)
    {
        return 0;
    }
    FREObject result = rect, exception = rect;
    const FREResult status = FRECallObjectMethod(rect,name("union"),1,&rect,&result,&exception);
    probe.valid = exception == rect && (probe.short_budget ?
        status == FRE_INSUFFICIENT_MEMORY && result == rect : status == FRE_OK && result && result != rect);
    return probe.valid && !probe.short_budget ? result : 0;
}
