/* Copyright (c) 2027 bhgv
 * [GC:] EN: Test affine values in direct and SWF51 extension frames.
 * RU: Проверить аффинные значения в прямом вызове и из SWF51.
 */


/* [GC:] EN: Exercise each method, point versus vector, aliasing, invalid
 * private state, numeric overflow and collection with live result handles.
 * RU: Проверить все методы, точку и вектор, совпадающие операнды, подмену
 * слотов, переполнение и сборку мусора с живыми токенами. */
bool matrix_calls(bool guest)
{
    FREObject matrix = 0, point = 0, clone = 0, result = 0, flag = 0;
    FREObject args[9];
    const double numbers[] = {2,3,0,4,5,6,DBL_MAX,1638.4,1};
    for (unsigned i = 0; i < 9; ++i)
    {
        CHECK(FRENewObjectFromDouble(numbers[i],args+i) == FRE_OK);
    }
    CHECK(FRENewObjectFromBool(1,&flag) == FRE_OK);
    CHECK(FRENewObject(name("flash.geom::Matrix"),6,args,&matrix,0) == FRE_OK);
    CHECK(typed(matrix,FRE_TYPE_OBJECT) && field(matrix,"a",2) && field(matrix,"b",3));
    CHECK(field(matrix,"c",0) && field(matrix,"d",4) && field(matrix,"tx",5) && field(matrix,"ty",6));
    CHECK(FRENewObject(name("Point"),2,args,&point,0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("transformPoint"),1,&point,&result,0) == FRE_OK);
    CHECK(field(result,"x",9) && field(result,"y",24));
    CHECK(FRECallObjectMethod(matrix,name("deltaTransformPoint"),1,&point,&result,0) == FRE_OK);
    CHECK(field(result,"x",4) && field(result,"y",18) && field(point,"x",2));
    CHECK(FRECallObjectMethod(matrix,name("clone"),0,0,&clone,0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("invert"),0,0,&result,0) == FRE_OK && !result);
    CHECK(FRECallObjectMethod(matrix,name("concat"),1,&clone,0,0) == FRE_OK);
    CHECK(field(matrix,"a",1) && field(matrix,"b",0) && field(matrix,"c",0) && field(matrix,"d",1));
    CHECK(field(matrix,"tx",0) && field(matrix,"ty",0));
    CHECK(FRECallObjectMethod(matrix,name("translate"),2,args,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("scale"),2,args,0,0) == FRE_OK);
    CHECK(field(matrix,"tx",4) && field(matrix,"ty",9));
    CHECK(FRECallObjectMethod(matrix,name("concat"),1,&matrix,0,0) == FRE_OK);
    CHECK(field(matrix,"a",4) && field(matrix,"d",9) && field(matrix,"tx",12) && field(matrix,"ty",36));
    CHECK(FRECallObjectMethod(matrix,name("rotate"),1,args+2,0,0) == FRE_OK && field(matrix,"ty",36));
    CHECK(FRECallObjectMethod(matrix,name("createBox"),5,args,0,0) == FRE_OK && field(matrix,"ty",5));
    FREObject gradient[] = {args[7],args[7]};
    CHECK(FRECallObjectMethod(matrix,name("createGradientBox"),2,gradient,0,0) == FRE_OK);
    CHECK(field(matrix,"a",1) && field(matrix,"d",1) && field(matrix,"tx",819.2));
    CHECK(FRECallObjectMethod(matrix,name("identity"),0,0,0,0) == FRE_OK);
    FREObject turn = 0, rotated = 0;
    double component = 0;
    CHECK(FRENewObjectFromDouble(1.5707963267948966,&turn) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("rotate"),1,&turn,0,0) == FRE_OK);
    CHECK(FREGetObjectProperty(matrix,name("b"),&rotated,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(rotated,&component) == FRE_OK && component > 0.99999 && component <= 1);
    CHECK(FRECallObjectMethod(matrix,name("identity"),0,0,0,0) == FRE_OK);
    FREObject singular[] = {args[8],args[8],args[8],args[8],args[3],args[4]};
    CHECK(FRENewObject(name("Matrix"),6,singular,&result,0) == FRE_OK);
    CHECK(FRECallObjectMethod(result,name("invert"),0,0,0,0) == FRE_OK);
    CHECK(field(result,"a",1) && field(result,"b",0) && field(result,"ty",0));
    CHECK(FRESetObjectProperty(matrix,name("tx"),args[1],0) == FRE_OK);
    if (!guest)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(field(clone,"tx",5) && field(matrix,"tx",3));
    CHECK(FRENewObject(name("flash.geom.Matrix"),1,args,&clone,0) == FRE_OK && field(clone,"d",1));
    CHECK(FRECallObjectMethod(clone,name("invert"),0,0,0,0) == FRE_OK && field(clone,"a",0.5));
    FREObject exception = point;
    result = point;
    CHECK(FREGetObjectProperty(matrix,name("0"),&result,&exception) == FRE_NO_SUCH_NAME);
    CHECK(FRESetObjectProperty(matrix,name("d"),flag,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObject(name("Matrix"),7,args,&result,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Matrix"),1,&flag,&result,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(matrix,name("toString"),0,0,&result,0) == FRE_NO_SUCH_NAME);
    CHECK(FRECallObjectMethod(matrix,name("concat"),1,&point,&result,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(matrix,name("transformPoint"),1,&matrix,&result,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(matrix,name("createBox"),1,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(matrix,name("scale"),2,args+6,&result,&exception) == FRE_INVALID_ARGUMENT);
    FVM_Object *owner = fvm_fre::current->find(matrix)->object;
    owner->attributes["ty"] = FVM_PROPERTY_READ_ONLY;
    CHECK(FRECallObjectMethod(matrix,name("translate"),2,args,&result,&exception) == FRE_READ_ONLY);
    CHECK(FRESetObjectProperty(matrix,name("ty"),args[0],0) == FRE_READ_ONLY);
    owner->attributes.erase("ty");
    owner->watchers["tx"] = owner;
    CHECK(FREGetObjectProperty(matrix,name("tx"),&result,&exception) == FRE_ILLEGAL_STATE);
    owner->watchers.erase("tx");
    owner->properties.set("scale",number(1));
    CHECK(FRECallObjectMethod(matrix,name("scale"),2,args,&result,&exception) == FRE_NO_SUCH_NAME);
    owner->properties.erase("scale");
    CHECK(field(matrix,"a",1) && field(matrix,"d",1) && field(matrix,"tx",3) && field(matrix,"ty",0));
    CHECK(FRESetObjectProperty(matrix,name("d"),args[2],0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("invert"),0,0,&result,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(field(matrix,"d",0) && field(matrix,"tx",3));
    owner->indexed.erase(5);
    CHECK(FRECallObjectMethod(matrix,name("identity"),0,0,&result,&exception) == FRE_TYPE_MISMATCH);
    CHECK(result == point && exception == point);
    return true;
}


/* [GC:] EN: Two rooted matrices occupy exactly sixteen value cells.
 * RU: Две матрицы с корнями занимают ровно шестнадцать ячеек значений. */
FREObject matrix_budget(FREContext, void *, uint32_t, FREObject[])
{
    FREObject original = 0;
    if (FRENewObject(name("Matrix"),0,0,&original,0) != FRE_OK)
    {
        probe.valid = false;
        return 0;
    }
    FREObject result = original, exception = original;
    const FREResult status = FRECallObjectMethod(original,name("clone"),0,0,&result,&exception);
    probe.valid = exception == original && (probe.short_budget ?
        status == FRE_INSUFFICIENT_MEMORY && result == original : status == FRE_OK && result && result != original);
    return probe.valid && !probe.short_budget ? result : 0;
}
