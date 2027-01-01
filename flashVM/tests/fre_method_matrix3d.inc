/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify typed spatial transforms from AIR calls, across scene
 * binding and at allocation boundaries. RU: Проверить матрицы при вызовах
 * из AIR, при связи со сценой и на границах бюджета.
 */


/* EN: Read Number at index in the result vector and compare to expected.
 * RU: Сверить число с индексом index в векторе результата с expected. */
bool raw_number(FREObject raw, uint32_t index, double expected)
{
    FREObject value = 0;
    double n = 0;
    return FREGetArrayElementAt(raw,index,&value) == FRE_OK &&
        FREGetObjectAsDouble(value,&n) == FRE_OK && n == expected;
}


/* EN: Exercise both composition orders, optional pivot and independent
 * rawData. Check type isolation and in-place vertex batches.
 * RU: Проверить оба порядка композиции, центр вращения, независимость
 * rawData, разделение типов и обработку вершин на месте. */
bool matrix3d_fields()
{
    FREObject matrix = 0, clone = 0, p = 0, raw = 0, out = sentinel(), exception = sentinel();
    FREObject args[3] = {0};
    FREObjectType type = FRE_TYPE_NULL;
    uint32_t count = 0, yes = 0;
    CHECK(FRENewObject(name("flash.geom::Matrix3D"),0,0,&matrix,0) == FRE_OK);
    CHECK(FREGetObjectType(matrix,&type) == FRE_OK && type == FRE_TYPE_OBJECT);
    CHECK(numeric_field(matrix,"determinant",1));
    CHECK(FRENewObjectFromDouble(2,args) == FRE_OK && FRENewObjectFromDouble(3,args+1) == FRE_OK);
    CHECK(FRENewObjectFromDouble(4,args+2) == FRE_OK);
    CHECK(FRENewObject(name("Vector3D"),3,args,&p,0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("appendTranslation"),3,args,&out,0) == FRE_OK && !out);
    CHECK(FRECallObjectMethod(matrix,name("prependScale"),3,args,0,0) == FRE_OK);
    CHECK(numeric_field(matrix,"determinant",24));
    CHECK(FRECallObjectMethod(matrix,name("transformVector"),1,&p,&out,0) == FRE_OK);
    CHECK(coordinates(out,6,12,20,1));
    CHECK(FRECallObjectMethod(matrix,name("deltaTransformVector"),1,&p,&out,0) == FRE_OK);
    CHECK(coordinates(out,4,9,16,0));
    CHECK(FREGetObjectProperty(matrix,name("rawData"),&raw,0) == FRE_OK);
    CHECK(FREGetObjectType(raw,&type) == FRE_OK && type == FRE_TYPE_VECTOR);
    CHECK(FREGetArrayLength(raw,&count) == FRE_OK && count == 16 && raw_number(raw,13,3));
    CHECK(FRESetArrayElementAt(raw,13,args[2]) == FRE_OK);
    CHECK(FRENewObject(name("flash.geom.Matrix3D"),1,&raw,&clone,0) == FRE_OK);
    CHECK(FREGetObjectProperty(clone,name("position"),&out,0) == FRE_OK && coordinates(out,2,4,4,0));
    CHECK(FREGetObjectProperty(matrix,name("position"),&out,0) == FRE_OK && coordinates(out,2,3,4,0));
    CHECK(FRESetObjectProperty(clone,name("position"),p,0) == FRE_OK);
    CHECK(FRECallObjectMethod(clone,name("identity"),0,0,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(clone,name("appendScale"),3,args,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(clone,name("prependTranslation"),3,args,0,0) == FRE_OK);
    CHECK(FREGetObjectProperty(clone,name("position"),&out,0) == FRE_OK && coordinates(out,4,9,16,0));
    CHECK(FRECallObjectMethod(clone,name("clone"),0,0,&out,0) == FRE_OK);
    CHECK(FRECallObjectMethod(out,name("invert"),0,0,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsBool(out,&yes) == FRE_OK && yes && numeric_field(clone,"determinant",24));
    CHECK(FRECallObjectMethod(clone,name("append"),1,&clone,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(clone,name("prepend"),1,&matrix,0,0) == FRE_OK && numeric_field(clone,"determinant",13824));
    CHECK(FRECallObjectMethod(clone,name("transpose"),0,0,0,0) == FRE_OK);
    CHECK(FREGetObjectProperty(clone,name("position"),&out,0) == FRE_OK && coordinates(out,0,0,0,0));
    CHECK(FRESetArrayLength(raw,4) == FRE_OK && FRESetArrayElementAt(raw,3,args[1]) == FRE_OK);
    FREObject batch[] = {raw,raw};
    CHECK(FRECallObjectMethod(matrix,name("transformVectors"),2,batch,&out,0) == FRE_OK && !out);
    CHECK(raw_number(raw,0,6) && raw_number(raw,1,3) && raw_number(raw,2,4) && raw_number(raw,3,3));
    CHECK(FREGetObjectProperty(clone,name("rawData"),batch+1,0) == FRE_OK && FRESetArrayLength(batch[1],0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("transformVectors"),2,batch,0,0) == FRE_OK);
    CHECK(FREGetArrayLength(batch[1],&count) == FRE_OK && count == 3 && raw_number(batch[1],0,14));
    CHECK(FRECallObjectMethod(matrix,name("identity"),0,0,0,0) == FRE_OK);
    CHECK(FRENewObject(name("Matrix3D"),0,0,&clone,0) == FRE_OK);
    CHECK(FRESetObjectProperty(clone,name("position"),p,0) == FRE_OK);
    args[0] = clone;
    CHECK(FRENewObjectFromDouble(.5,args+1) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("interpolateTo"),2,args,0,0) == FRE_OK);
    CHECK(FREGetObjectProperty(matrix,name("position"),&out,0) == FRE_OK && coordinates(out,1,1.5,2,0));
    CHECK(FRENewObjectFromDouble(0,args) == FRE_OK);
    args[1] = args[0];
    CHECK(FRENewObject(name("Vector3D"),3,args,args+1,0) == FRE_OK);
    CHECK(FRENewObjectFromDouble(90,args) == FRE_OK);
    args[2] = p;
    CHECK(FRECallObjectMethod(matrix,name("identity"),0,0,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("appendRotation"),3,args,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("transformVector"),1,&p,&out,0) == FRE_OK && coordinates(out,2,3,4,1));
    CHECK(FRECallObjectMethod(matrix,name("prependRotation"),2,args,0,0) == FRE_OK);
    out = sentinel();
    CHECK(FRECallObjectMethod(matrix,name("append"),1,&p,&out,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(matrix,name("appendRotation"),1,args,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(p,name("add"),1,&matrix,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(matrix,name("transformVector"),1,&out,&out,0) == FRE_INVALID_OBJECT);
    CHECK(FRESetObjectProperty(matrix,name("rawData"),p,0) == FRE_TYPE_MISMATCH);
    CHECK(FRESetObjectProperty(matrix,name("determinant"),args[0],0) == FRE_READ_ONLY);
    CHECK(out == sentinel() && exception == sentinel());
    return true;
}


/* [GC:] EN: Change the attached matrix, then reject nonfinite coefficients.
 * RU: Изменить связанную матрицу, затем проверить отказ при бесконечности. */
FREObject attached_call(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject n = 0, raw = 0;
    passed = argc == 1 && FRENewObjectFromDouble(7,&n) == FRE_OK;
    FREObject xyz[] = {n,n,n};
    passed = passed && FRECallObjectMethod(argv[0],name("appendTranslation"),3,xyz,0,0) == FRE_OK &&
        FREGetObjectProperty(argv[0],name("rawData"),&raw,0) == FRE_OK &&
        FRENewObjectFromDouble(std::numeric_limits<double>::infinity(),&n) == FRE_OK &&
        FRESetArrayElementAt(raw,12,n) == FRE_OK &&
        FRESetObjectProperty(argv[0],name("rawData"),raw,0) == FRE_INVALID_ARGUMENT;
    return passed ? argv[0] : 0;
}


/* [GC:] EN: Bind a fresh matrix to a live clip and inspect its identity,
 * 3D pose and affine after the native call. RU: Связать матрицу с живым
 * клипом и сверить объект, позу и аффинную матрицу после вызова. */
bool matrix3d_attached(FVM_Context *owner)
{
    FVM_Value input, out;
    FVM_Object *clip = 0;
    CHECK(fvm_movieclip_create(owner,"testMatrix",1,&clip) == FVM_OK);
    FVM_ObjectRootScope root(owner,clip);
    CHECK(fvm_avm2::new_matrix3d_value(owner,fvm_avm2::Matrix3DData(),input) == FVM_OK);
    FVM_ObjectRootScope matrix(owner,input.object);
    CHECK(fvm_scene3d_clip_bind_matrix3d(owner,clip,input.object) == FVM_OK);
    CHECK(fvm_fre_invoke(owner,&passed,attached_call,0,1,&input,&out) == FVM_OK && passed && out.object == input.object);
    FVM_Affine affine;
    FVM_Scene3DMatrix pose;
    CHECK(fvm_movieclip_get_matrix(owner,clip,&affine) == FVM_OK && affine.x0 == 7 && affine.y0 == 7);
    CHECK(fvm_scene3d_clip_get_pose(owner,clip,&pose) == FVM_OK && pose.values[12] == 7 && pose.values[14] == 7);
    return true;
}


/* EN: Round-trip each orientation style, edit components and reject missing
 * or invalid data without overwriting the destination. RU: Проверить все
 * стили ориентации, правку компонентов и отказ без изменения результата. */
bool matrix3d_parts()
{
    FREObject matrix = 0, args[2], position = 0, copy = 0, scalar = 0, out = 0;
    uint32_t ok = 0, size = 0;
    CHECK(FRENewObject(name("Matrix3D"),0,0,&matrix,0) == FRE_OK);
    CHECK(FRENewObject(name("Matrix3D"),0,0,&copy,0) == FRE_OK);
    CHECK(FRENewObjectFromDouble(9,&scalar) == FRE_OK);
    const char *styles[] = {"eulerAngles","axisAngle","quaternion"};
    for (unsigned i = 0; i < 3; ++i)
    {
        CHECK(FRENewObjectFromUTF8(static_cast<uint32_t>(std::strlen(styles[i])+1),name(styles[i]),args+1) == FRE_OK);
        CHECK(FRECallObjectMethod(matrix,name("decompose"),1,args+1,args,0) == FRE_OK);
        CHECK(FREGetArrayLength(args[0],&size) == FRE_OK && size == 3);
        CHECK(FREGetArrayElementAt(args[0],0,&position) == FRE_OK && coordinates(position,0,0,0,0));
        CHECK(FRESetObjectProperty(position,name("x"),scalar,0) == FRE_OK);
        CHECK(FRESetArrayElementAt(args[0],0,matrix) == FRE_TYPE_MISMATCH);
        CHECK(FRESetArrayElementAt(args[0],0,position) == FRE_OK);
        CHECK(FRECallObjectMethod(copy,name("recompose"),2,args,&out,0) == FRE_OK);
        CHECK(FREGetObjectAsBool(out,&ok) == FRE_OK && ok);
        CHECK(FREGetObjectProperty(copy,name("position"),&out,0) == FRE_OK && coordinates(out,9,0,0,0));
        CHECK(FREGetObjectProperty(matrix,name("position"),&out,0) == FRE_OK && coordinates(out,0,0,0,0));
    }
    CHECK(FREGetArrayElementAt(args[0],1,&out) == FRE_OK && FRESetObjectProperty(out,name("w"),scalar,0) == FRE_OK);
    out = sentinel();
    CHECK(FRECallObjectMethod(copy,name("recompose"),2,args,&out,0) == FRE_INVALID_ARGUMENT && out == sentinel());
    CHECK(FRESetArrayElementAt(args[0],1,0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,name("recompose"),1,args,&out,0) == FRE_OK);
    CHECK(FREGetObjectAsBool(out,&ok) == FRE_OK && !ok);
    CHECK(FREGetObjectProperty(copy,name("position"),&out,0) == FRE_OK && coordinates(out,9,0,0,0));
    CHECK(FRENewObjectFromUTF8(13,name("quaternion\0x"),args+1) == FRE_OK);
    CHECK(FRECallObjectMethod(matrix,name("decompose"),1,args+1,&out,0) == FRE_INVALID_ARGUMENT);
    return true;
}


/* [GC:] EN: Use the selected operation index to test the exact budget or
 * one missing byte. RU: Проверить выбранную операцию на точной границе
 * бюджета и при нехватке одного байта. */
FREObject matrix3d_edge(FREContext, void *operation, uint32_t argc, FREObject argv[])
{
    const unsigned which = *static_cast<unsigned *>(operation);
    FREObject out = sentinel(), exception = sentinel();
    FREResult result = FRE_INVALID_ARGUMENT;
    if (!argc)
    {
        result = FRENewObject(name("Matrix3D"),0,0,&out,&exception);
    }
    else if (which == 1)
    {
        result = FREGetObjectProperty(argv[0],name("rawData"),&out,&exception);
    }
    else
    {
        result = FRECallObjectMethod(argv[0],name(which == 2 ? "decompose" : "invert"),0,0,&out,&exception);
    }
    passed = exception == sentinel() && (short_budget ? result == FRE_INSUFFICIENT_MEMORY && out == sentinel() :
        result == FRE_OK && out != sentinel() && out);
    return passed && !short_budget ? out : 0;
}


/* [GC:] EN: In owner, verify operation which and observe rollback of invert.
 * RU: Проверить операцию which в owner и откат invert при отказе. */
bool matrix3d_budget(FVM_Context *owner, unsigned which)
{
    fvm_avm2::Matrix3DData data;
    data.values[12] = 5;
    FVM_Value input, out;
    CHECK(fvm_avm2::new_matrix3d_value(owner,data,input) == FVM_OK);
    FVM_ObjectRootScope root(owner,input.object);
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,matrix3d_edge,&which,which ? 1 : 0,&input,&out) == FVM_OK && passed);
    CHECK(fvm_avm2::matrix3d_payload(*input.object).values[12] == (which == 3 && !short_budget ? -5 : 5));
    return true;
}
