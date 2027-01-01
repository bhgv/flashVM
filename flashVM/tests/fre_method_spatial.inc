/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise AVM2 Vector3D identities through the native FRE frame.
 * RU: Проверить идентичность Vector3D AVM2 при вызовах через кадр FRE.
 */


/* EN: Read xyzw through the public properties of vector and check expected coordinates.
 * RU: Сверить ожидаемые координаты xyzw через открытые свойства vector. */
bool coordinates(FREObject vector, double x, double y, double z, double w)
{
    return numeric_field(vector,"x",x) && numeric_field(vector,"y",y) &&
        numeric_field(vector,"z",z) && numeric_field(vector,"w",w);
}


/* EN: Exercise the complete numeric method set with mixed argument shapes,
 * aliasing, independent results and invalid handles. Return false on mismatch.
 * RU: Проверить все числовые методы со смешанными аргументами, общими
 * ссылками, независимыми результатами и неверными токенами. */
bool spatial_fields()
{
    FREObject a = 0, b = 0, out = sentinel(), exception = sentinel();
    FREObject args[4] = {0};
    FREObjectType type = FRE_TYPE_NULL;
    double scalar = 0;
    uint32_t equal = 0;
    CHECK(FRENewObject(name("Vector3D"),0,0,&a,0) == FRE_OK && coordinates(a,0,0,0,0));
    CHECK(FREGetObjectType(a,&type) == FRE_OK && type == FRE_TYPE_OBJECT);
    CHECK(FRENewObjectFromDouble(3,&args[0]) == FRE_OK && FRENewObjectFromDouble(4,&args[1]) == FRE_OK);
    CHECK(FRENewObjectFromDouble(0,&args[2]) == FRE_OK && FRENewObjectFromDouble(2,&args[3]) == FRE_OK);
    CHECK(FRENewObject(name("flash.geom::Vector3D"),4,args,&a,0) == FRE_OK);
    CHECK(FRENewObject(name("flash.geom.Vector3D"),1,args,&b,0) == FRE_OK);
    CHECK(numeric_field(a,"length",5) && numeric_field(a,"lengthSquared",25));
    CHECK(FRESetObjectProperty(b,name("w"),args[1],0) == FRE_OK && coordinates(b,3,0,0,4));
    CHECK(FRECallObjectMethod(a,name("dotProduct"),1,&b,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(out,&scalar) == FRE_OK && scalar == 9);
    CHECK(FRECallObjectMethod(a,name("crossProduct"),1,&b,&out,0) == FRE_OK && coordinates(out,0,0,-12,1));
    CHECK(FRECallObjectMethod(a,name("add"),1,&b,&out,0) == FRE_OK && coordinates(out,6,4,0,0));
    CHECK(FRECallObjectMethod(a,name("subtract"),1,&b,&out,0) == FRE_OK && coordinates(out,0,4,0,0));
    CHECK(FRECallObjectMethod(a,name("clone"),0,0,&out,0) == FRE_OK && coordinates(out,3,4,0,2));
    CHECK(FRECallObjectMethod(out,name("project"),0,0,0,0) == FRE_OK && coordinates(out,1.5,2,0,2));
    CHECK(FRECallObjectMethod(out,name("scaleBy"),1,args+3,0,0) == FRE_OK && coordinates(out,3,4,0,2));
    CHECK(FRECallObjectMethod(out,name("negate"),0,0,0,0) == FRE_OK && coordinates(out,-3,-4,0,2));
    CHECK(FRECallObjectMethod(a,name("incrementBy"),1,&a,&out,0) == FRE_OK && !out && coordinates(a,6,8,0,2));
    CHECK(FRECallObjectMethod(a,name("decrementBy"),1,&b,0,0) == FRE_OK && coordinates(a,3,8,0,2));
    CHECK(FRESetObjectProperty(a,name("y"),args[2],0) == FRE_OK);
    args[0] = b;
    CHECK(FRECallObjectMethod(a,name("equals"),1,args,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsBool(out,&equal) == FRE_OK && equal);
    CHECK(FRENewObjectFromBool(1,&args[1]) == FRE_OK);
    CHECK(FRECallObjectMethod(a,name("equals"),2,args,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsBool(out,&equal) == FRE_OK && !equal);
    args[2] = args[1];
    args[1] = args[3];
    CHECK(FRECallObjectMethod(a,name("nearEquals"),3,args,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsBool(out,&equal) == FRE_OK && !equal);
    CHECK(get(a,"normalize",3) && coordinates(a,1,0,0,2));
    out = sentinel();
    CHECK(FRENewObject(name("Vector3D"),5,args,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRESetObjectProperty(a,name("length"),args[1],0) == FRE_READ_ONLY);
    CHECK(FRESetObjectProperty(a,name("x"),b,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(a,name("scaleBy"),1,&out,&out,&exception) == FRE_INVALID_OBJECT);
    CHECK(FRECallObjectMethod(a,name("equals"),2,args,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(a,name("add"),0,0,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(a,name("add"),1,args+1,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(a,name("distance"),1,args,&out,0) == FRE_NO_SUCH_NAME);
    CHECK(out == sentinel() && exception == sentinel() && coordinates(a,1,0,0,2));
    return true;
}


/* [GC:] EN: Under a constrained callback budget, construct a vector if argc
 * is zero or normalize argv[0]. A refused token must leave out untouched.
 * RU: При ограничении бюджета создать вектор для argc=0 или нормировать
 * argv[0]. При отказе выделить токен результат должен остаться прежним. */
FREObject spatial_edge(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject result = sentinel();
    const FREResult status = argc ? FRECallObjectMethod(argv[0],name("normalize"),0,0,&result,0) :
        FRENewObject(name("Vector3D"),0,0,&result,0);
    passed = short_budget ? status == FRE_INSUFFICIENT_MEMORY && result == sentinel() :
        status == FRE_OK && result && result != sentinel();
    return passed && !short_budget ? result : 0;
}


/* [GC:] EN: In owner, check a fresh vector or the original input after
 * exact or short allocation. RU: В owner сверить новый вектор либо исходный
 * аргумент после выделения при точном или недостаточном бюджете. */
bool spatial_budget(FVM_Context *owner, bool creating)
{
    const fvm_avm2::Vector3DData data = {7,0,0,2};
    FVM_Value input, out;
    CHECK(fvm_avm2::new_vector3d_value(owner,data,input) == FVM_OK);
    FVM_ObjectRootScope root(owner,input.object);
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,spatial_edge,0,creating ? 0 : 1,&input,&out) == FVM_OK && passed);
    const fvm_avm2::Vector3DData after = fvm_avm2::vector3d_snapshot(*input.object);
    CHECK(after.w == 2 && after.x == (creating || short_budget ? 7 : 1));
    return short_budget || (creating ? fvm_avm2::vector3d_value(owner,out) != 0 :
        out.type == FVM_VALUE_NUMBER && out.number == 7);
}
