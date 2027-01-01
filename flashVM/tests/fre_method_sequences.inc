/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise native sequence calls from both AIR callback modes.
 * RU: Проверить встроенные методы последовательностей в обоих режимах AIR.
 */


/* EN: Check one numeric slot through a new token.
 * RU: Проверить число по индексу через новый токен. */
bool vector_number(FREObject vector, uint32_t index, double expected)
{
    FREObject value = 0;
    double actual = 0;
    return FREGetArrayElementAt(vector,index,&value) == FRE_OK &&
        FREGetObjectAsDouble(value,&actual) == FRE_OK && actual == expected;
}


/* [GC:] EN: Exercise aliases, negative bounds, type checks, fixed vectors
 * and shallow reference copies. RU: Проверить общие ссылки, отрицательные
 * границы, типы, фиксированные векторы и поверхностные копии. */
bool vector_sequences()
{
    FREObject v = 0, out = sentinel(), exception = sentinel(), other = 0;
    FREObject args[4] = {0};
    for (size_t i = 0; i < 4; ++i)
    {
        CHECK(FRENewObjectFromDouble(static_cast<double>(i+1),&args[i]) == FRE_OK);
    }
    CHECK(FRENewObject(name("Vector.<int>"),0,0,&v,0) == FRE_OK);
    double n = -1;
    CHECK(FRECallObjectMethod(v,name("pop"),0,0,&out,0) == FRE_OK && FREGetObjectAsDouble(out,&n) == FRE_OK && n == 0);
    CHECK(FRECallObjectMethod(v,name("push"),2,args+2,&out,0) == FRE_OK && FREGetObjectAsDouble(out,&n) == FRE_OK && n == 2);
    CHECK(FRECallObjectMethod(v,name("unshift"),2,args,&out,0) == FRE_OK && FREGetObjectAsDouble(out,&n) == FRE_OK && n == 4);
    CHECK(vector_number(v,0,1) && vector_number(v,1,2) && vector_number(v,2,3) && vector_number(v,3,4));
    FREObject bad[] = {args[1],0};
    out = sentinel();
    CHECK(FRECallObjectMethod(v,name("push"),2,bad,&out,&exception) == FRE_TYPE_MISMATCH);
    bad[1] = sentinel();
    CHECK(FRECallObjectMethod(v,name("unshift"),2,bad,&out,&exception) == FRE_INVALID_OBJECT);
    CHECK(FRECallObjectMethod(v,name("reverse"),1,args,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(v,name("sort"),0,0,&out,&exception) == FRE_NO_SUCH_NAME);
    CHECK(out == sentinel() && exception == sentinel() && numeric_field(v,"length",4) && vector_number(v,0,1));

    FREObject bounds[2] = {0};
    CHECK(FRENewObjectFromDouble(-3,bounds) == FRE_OK && FRENewObjectFromDouble(-1,bounds+1) == FRE_OK);
    CHECK(FRECallObjectMethod(v,name("slice"),2,bounds,&other,0) == FRE_OK && numeric_field(other,"length",2));
    CHECK(vector_number(other,0,2) && vector_number(other,1,3));
    CHECK(FRECallObjectMethod(v,name("slice"),2,args+2,&out,0) == FRE_OK && vector_number(out,0,4));
    CHECK(FRECallObjectMethod(v,name("slice"),2,bad,&out,0) == FRE_INVALID_OBJECT);
    FREObject pieces[] = {other,v};
    CHECK(FRECallObjectMethod(v,name("concat"),2,pieces,pieces,0) == FRE_OK);
    CHECK(numeric_field(pieces[0],"length",10) && vector_number(pieces[0],4,2) &&
        vector_number(pieces[0],5,3) && vector_number(pieces[0],6,1) && vector_number(pieces[0],9,4));
    CHECK(FRECallObjectMethod(v,name("shift"),0,0,&out,0) == FRE_OK && FREGetObjectAsDouble(out,&n) == FRE_OK && n == 1);
    CHECK(FRECallObjectMethod(v,name("pop"),0,0,&out,0) == FRE_OK && FREGetObjectAsDouble(out,&n) == FRE_OK && n == 4);
    FREObject yes = 0;
    CHECK(FRENewObjectFromBool(1,&yes) == FRE_OK && FRESetObjectProperty(v,name("fixed"),yes,0) == FRE_OK);
    CHECK(FRECallObjectMethod(v,name("push"),1,args,0,0) == FRE_READ_ONLY);
    CHECK(FRECallObjectMethod(v,name("pop"),0,0,0,0) == FRE_READ_ONLY);
    CHECK(FRECallObjectMethod(v,name("reverse"),0,0,&out,0) == FRE_OK && vector_number(out,0,3) && vector_number(v,1,2));
    CHECK(FRECallObjectMethod(out,name("reverse"),0,0,0,0) == FRE_OK && vector_number(v,0,2));
    CHECK(FRECallObjectMethod(v,name("slice"),0,0,&out,0) == FRE_OK && FRESetArrayLength(out,1) == FRE_OK);
    CHECK(numeric_field(v,"length",2));

    FREObject points = 0, point = 0;
    CHECK(FRENewObject(name("Vector.<Vector3D>"),1,args,&points,0) == FRE_OK);
    CHECK(FRENewObject(name("Vector3D"),3,args,&point,0) == FRE_OK && FRESetArrayElementAt(points,0,point) == FRE_OK);
    CHECK(FRECallObjectMethod(points,name("push"),1,&point,0,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(points,name("concat"),1,&v,0,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(points,name("concat"),1,&points,&other,0) == FRE_OK);
    CHECK(FRESetObjectProperty(point,name("x"),args[3],0) == FRE_OK && FRESetArrayLength(points,0) == FRE_OK);
    CHECK(FREGetArrayElementAt(other,1,&out) == FRE_OK && coordinates(out,4,2,3,0));
    CHECK(FRENewObject(name("Vector.<uint>"),0,0,&v,0) == FRE_OK);
    CHECK(FRECallObjectMethod(v,name("push"),1,bounds,0,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(v,name("push"),4,args,args,0) == FRE_OK && vector_number(v,0,1) &&
        FREGetObjectAsDouble(args[0],&n) == FRE_OK && n == 4);
    return true;
}


/* [GC:] EN: Check result publication at the exact limit and one byte short.
 * RU: Проверить публикацию результата с точным бюджетом и без одного байта. */
FREObject sequence_edge(FREContext, void *operation, uint32_t argc, FREObject argv[])
{
    const unsigned which = *static_cast<unsigned *>(operation);
    const char *methods[] = {"slice","reverse","shift","push"};
    FREObject out = sentinel(), exception = sentinel();
    const FREResult result = FRECallObjectMethod(argv[0],name(methods[which]),argc-1,argv+1,&out,&exception);
    passed = exception == sentinel() && (short_budget ? result == FRE_INSUFFICIENT_MEMORY && out == sentinel() :
        result == FRE_OK && out != sentinel() && out);
    return passed && !short_budget ? out : 0;
}


/* [GC:] EN: Verify that owner retains the original contents on every rejection.
 * RU: Сверить исходное содержимое в owner после каждого отказа. */
bool sequence_budget(FVM_Context *owner, unsigned which)
{
    FVM_Value input[2], out;
    CHECK(fvm_avm2::new_vector(owner,fvm_avm2::VectorNumberType,which == 3 ? 0 : 2,false,input[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,input[0].object);
    fvm_avm2::VectorValue &v = *fvm_avm2::vector_value(owner,input[0]);
    fvm_value_number(input+1,7);
    if (which != 3)
    {
        v.elements.set_number(0,5);
        v.elements.set_number(1,6);
    }
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,sequence_edge,&which,which == 3 ? 2 : 1,input,&out) == FVM_OK && passed);
    if (which == 3)
    {
        CHECK(short_budget ? v.elements.empty() : v.elements.size() == 1 && v.elements[0].number == 7);
    }
    else
    {
        CHECK(v.elements.size() == (which == 2 && !short_budget ? 1U : 2U));
        CHECK(v.elements[0].number == (!short_budget && which ? 6 : 5));
        CHECK(v.elements.size() == 1 || v.elements[1].number == (!short_budget && which == 1 ? 5 : 6));
    }
    return true;
}
