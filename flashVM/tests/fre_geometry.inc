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
    CHECK(FREGetObjectProperty(rectangle,name("unknownCorner"),&prior,0) == FRE_NO_SUCH_NAME);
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


/* [GC:] EN: Exercise derived edges, independent corner copies, typed
 * setters and late failure without a partial origin or extent change.
 * RU: Проверить края, независимые копии углов, типы записи и отказ
 * в последнем поле без частичного изменения начала или размера. */
bool derived_calls(bool guest)
{
    FREObject n[4], p = 0, r = 0, corner = 0, size = 0;
    for (unsigned i = 0; i < 4; ++i)
    {
        CHECK(FRENewObjectFromUint32(i+3,n+i) == FRE_OK);
    }
    CHECK(FRENewObject(name("Point"),2,n,&p,0) == FRE_OK && field(p,"length",5));
    CHECK(FRENewObject(name("Rectangle"),4,n,&r,0) == FRE_OK);
    FREObject exception = r;
    CHECK(FRESetObjectProperty(p,name("length"),n[2],&exception) == FRE_READ_ONLY);
    CHECK(FREGetObjectProperty(r,name("topLeft"),&corner,&exception) == FRE_OK);
    CHECK(field(corner,"x",3) && field(corner,"y",4));
    CHECK(FREGetObjectProperty(r,name("size"),&size,&exception) == FRE_OK);
    CHECK(field(size,"x",5) && field(size,"y",6));
    CHECK(FRESetObjectProperty(r,name("topLeft"),size,&exception) == FRE_OK);
    CHECK(field(r,"left",5) && field(r,"top",6) && field(r,"right",8) && field(r,"bottom",10));
    CHECK(field(r,"width",3) && field(r,"height",4));
    CHECK(FREGetObjectProperty(r,name("bottomRight"),&corner,&exception) == FRE_OK);
    if (!guest)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(field(corner,"x",8) && field(corner,"y",10));
    CHECK(FRESetObjectProperty(r,name("size"),size,0) == FRE_OK);
    CHECK(field(r,"right",10) && field(r,"bottom",12) && field(corner,"y",10));
    CHECK(FRESetObjectProperty(r,name("bottomRight"),corner,0) == FRE_OK);
    CHECK(FRESetObjectProperty(r,name("left"),n[0],0) == FRE_OK);
    CHECK(FRESetObjectProperty(r,name("top"),n[1],0) == FRE_OK);
    CHECK(field(r,"width",5) && field(r,"height",6));
    CHECK(FRESetObjectProperty(r,name("right"),n[1],0) == FRE_OK);
    CHECK(FRESetObjectProperty(r,name("bottom"),n[0],0) == FRE_OK);
    CHECK(field(r,"width",1) && field(r,"height",-1));
    CHECK(FRESetObjectProperty(r,name("bottomRight"),r,0) == FRE_TYPE_MISMATCH);
    CHECK(FRESetObjectProperty(r,name("right"),p,0) == FRE_TYPE_MISMATCH);
    FVM_Object *object = fvm_fre::current->find(r)->object;
    object->attributes["height"] = FVM_PROPERTY_READ_ONLY;
    CHECK(FRESetObjectProperty(r,name("topLeft"),size,0) == FRE_READ_ONLY);
    CHECK(field(r,"left",3) && field(r,"width",1) && field(r,"top",4));
    CHECK(FRESetObjectProperty(r,name("left"),n[1],0) == FRE_OK);
    object->attributes.erase("height");
    object->watchers["y"] = object;
    CHECK(FRESetObjectProperty(r,name("size"),p,0) == FRE_ILLEGAL_STATE);
    object->watchers.erase("y");
    object->properties.set("topLeft",number(42));
    FREObject before = corner;
    CHECK(FREGetObjectProperty(r,name("topLeft"),&corner,&exception) == FRE_NO_SUCH_NAME);
    object->properties.erase("topLeft");
    FVM_AccessorEntry &entry = object->prototype->accessors["size"];
    const FVM_AccessorEntry saved = entry;
    entry = object->prototype->accessors["topLeft"];
    const FREResult status = FREGetObjectProperty(r,name("size"),&corner,&exception);
    entry = saved;
    CHECK(status == FRE_NO_SUCH_NAME && exception == r && corner == before);
    return true;
}


/* [GC:] EN: A Rectangle and its detached Point need exactly ten value cells.
 * RU: Прямоугольнику и отдельной точке нужно ровно десять ячеек значений. */
FREObject derived_budget(FREContext, void *, uint32_t, FREObject[])
{
    FREObject r = 0;
    probe.valid = false;
    if (FRENewObject(name("Rectangle"),0,0,&r,0) != FRE_OK)
    {
        return 0;
    }
    FREObject out = r, exception = r;
    const FREResult status = FREGetObjectProperty(r,name("size"),&out,&exception);
    probe.valid = exception == r && (probe.short_budget ? status == FRE_INSUFFICIENT_MEMORY && out == r :
        status == FRE_OK && out && out != r);
    return probe.valid && !probe.short_budget ? out : 0;
}
