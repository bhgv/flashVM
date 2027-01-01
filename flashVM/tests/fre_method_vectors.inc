/* Copyright (c) 2027 bhgv
 * [GC:] EN: Construct real AVM2 vectors from a native extension.
 * RU: Создать векторы AVM2 непосредственно в нативном расширении.
 */


/* EN: Check permitted specializations, exact writes, fixed lengths and
 * the hand-off of a vertex batch to Matrix3D. Return false on mismatch.
 * RU: Проверить типы элементов, точную запись, фиксированную длину и
 * передачу вершин в Matrix3D. При несовпадении вернуть false. */
bool vector_fields()
{
    const char *names[] = {
        "int", "uint", "Number", "*", "Object", "flash.geom::Vector3D", "String", "flash.display::BitmapData"
    }; /* Element spellings / Имена элементов. */
    FREObjectType type = FRE_TYPE_NULL;
    FREObject args[3] = {0}, out = sentinel(), exception = sentinel(), item = 0, container = 0;
    CHECK(FRENewObjectFromDouble(3,args) == FRE_OK && FRENewObjectFromBool(1,args+1) == FRE_OK);
    CHECK(FRENewObjectFromBool(0,args+2) == FRE_OK);
    uint32_t flag = 0;
    for (size_t i = 0; i < sizeof(names)/sizeof(*names); ++i)
    {
        const std::string inner = std::string("__AS3__.vec::Vector.<") + names[i] + ">";
        CHECK(FRENewObject(name(inner.c_str()),0,0,&item,&exception) == FRE_OK && exception == sentinel());
        CHECK(FREGetObjectType(item,&type) == FRE_OK && type == FRE_TYPE_VECTOR && numeric_field(item,"length",0));
        CHECK(FREGetObjectProperty(item,name("fixed"),&out,0) == FRE_OK &&
            FREGetObjectAsBool(out,&flag) == FRE_OK && !flag);
        const std::string outer = "__AS3__.vec::Vector.<" + inner + ">";
        if (i == 7)
        {
            CHECK(FRENewObject(name(outer.c_str()),0,0,&container,0) == FRE_NO_SUCH_NAME);
            continue;
        }
        CHECK(FRENewObject(name(outer.c_str()),2,args,&container,0) == FRE_OK);
        CHECK(FRESetArrayElementAt(container,0,item) == FRE_OK);
        CHECK(FRESetArrayElementAt(container,0,args[0]) == FRE_TYPE_MISMATCH);
        CHECK(FREGetArrayElementAt(container,0,&out) == FRE_OK && numeric_field(out,"length",0));
        CHECK(FRESetArrayLength(item,1) == FRE_OK && numeric_field(out,"length",1));
    }

    FREObject batch = 0, matrix = 0, point = 0, points = 0;
    CHECK(FRENewObject(name("Vector.<Number>"),2,args,&batch,0) == FRE_OK);
    CHECK(FREGetObjectProperty(batch,name("fixed"),&out,0) == FRE_OK &&
        FREGetObjectAsBool(out,&flag) == FRE_OK && flag);
    CHECK(FRESetArrayElementAt(batch,0,args[0]) == FRE_OK);
    CHECK(FRESetArrayElementAt(batch,1,args[1]) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObject(name("Matrix3D"),0,0,&matrix,0) == FRE_OK);
    FREObject delta[] = {args[0],args[0],args[0]};
    CHECK(FRECallObjectMethod(matrix,name("appendTranslation"),3,delta,0,0) == FRE_OK);
    FREObject buffers[] = {batch,batch};
    CHECK(FRECallObjectMethod(matrix,name("transformVectors"),2,buffers,0,0) == FRE_OK);
    for (uint32_t j = 0; j < 3; ++j)
    {
        double value = 0;
        CHECK(FREGetArrayElementAt(batch,j,&out) == FRE_OK && FREGetObjectAsDouble(out,&value) == FRE_OK);
        CHECK(value == (j ? 3 : 6));
    }
    FREObject two = 0, fraction = 0, large = 0;
    CHECK(FRENewObjectFromDouble(2,&two) == FRE_OK && FRENewObjectFromDouble(0.5,&fraction) == FRE_OK);
    CHECK(FRENewObjectFromDouble(4294967295.0,&large) == FRE_OK);
    CHECK(FRESetObjectProperty(batch,name("length"),two,0) == FRE_READ_ONLY && numeric_field(batch,"length",3));
    CHECK(FRESetObjectProperty(batch,name("fixed"),two,0) == FRE_TYPE_MISMATCH);
    CHECK(FRESetObjectProperty(batch,name("fixed"),args[2],0) == FRE_OK);
    CHECK(FRESetObjectProperty(batch,name("length"),fraction,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRESetObjectProperty(batch,name("length"),two,0) == FRE_OK && numeric_field(batch,"length",2));
    CHECK(FRESetObjectProperty(batch,name("fixed"),args[1],0) == FRE_OK && FRESetArrayLength(batch,3) == FRE_READ_ONLY);
    CHECK(FRENewObject(name("Vector.<Vector3D>"),1,args,&points,0) == FRE_OK);
    CHECK(FRENewObject(name("Vector3D"),3,delta,&point,0) == FRE_OK);
    CHECK(FRESetArrayElementAt(points,0,point) == FRE_OK && FRESetArrayElementAt(points,0,matrix) == FRE_TYPE_MISMATCH);
    CHECK(FREGetArrayElementAt(points,0,&out) == FRE_OK && coordinates(out,3,3,3,0));
    CHECK(FRENewObject(name("Vector.<Vector.<Number>>"),1,args,&container,0) == FRE_OK);
    CHECK(FRESetArrayElementAt(container,0,batch) == FRE_OK && FRESetArrayElementAt(container,0,points) == FRE_TYPE_MISMATCH);

    out = sentinel();
    CHECK(FRENewObject(name("Vector.<Guest>"),0,0,&out,&exception) == FRE_NO_SUCH_NAME);
    CHECK(FREGetObjectProperty(batch,name("unknown"),&out,&exception) == FRE_NO_SUCH_NAME);
    CHECK(FRENewObject(name("Vector.<int>"),3,args,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Vector.<int>"),1,args+1,&out,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObject(name("Vector.<int>"),2,delta,&out,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObject(name("Vector.<int>"),1,&fraction,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Vector.<int>"),1,&large,&out,&exception) == FRE_INSUFFICIENT_MEMORY);
    CHECK(out == sentinel() && exception == sentinel());
    return true;
}


/* [GC:] EN: Construct a three-element vector from the input length token.
 * RU: Создать вектор из трёх элементов по входному токену длины. */
FREObject vector_edge(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = sentinel(), exception = sentinel();
    const FREResult result = FRENewObject(name("Vector.<Number>"),argc,argv,&out,&exception);
    passed = exception == sentinel() && (short_budget ? result == FRE_INSUFFICIENT_MEMORY && out == sentinel() :
        result == FRE_OK && out != sentinel() && out);
    return passed && !short_budget ? out : 0;
}


/* [GC:] EN: Verify exact and short callback budgets in owner.
 * RU: Проверить точный и недостаточный бюджет вызова в owner. */
bool vector_budget(FVM_Context *owner)
{
    FVM_Value input, out;
    fvm_value_number(&input,3);
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,vector_edge,0,1,&input,&out) == FVM_OK && passed);
    return true;
}
