/* Copyright (c) 2027 bhgv
 * EN: Exercise the public threshold interface from a real SWF51 callback.
 * RU: Проверить публичный threshold из настоящего обработчика SWF51.
 */


/* [GC:] EN: Check both alpha policies, default arguments, all comparison
 * operators, in-place overlap, error atomicity and an empty clipped region.
 * RU: Проверить оба режима альфы, значения по умолчанию, все сравнения,
 * наложение областей, атомарность ошибок и пустую область после отсечения. */
bool thresholds(FREObject original)
{
    const uint8_t *method = key("threshold");
    const char *operators[] = {"<","<=",">",">=","==","!="};
    const uint32_t counts[] = {0,6,0,6,6,0};
    const uint32_t base = probe.alpha ? Original : Original | 0xff000000U;
    FREObject box[4] = {}, args[8] = {}, copy = 0, result = original, exception = original;
    CHECK(FRENewObjectFromInt32(0,box) == FRE_OK);
    box[1] = box[0];
    CHECK(FRENewObjectFromInt32(Width,box+2) == FRE_OK);
    CHECK(FRENewObjectFromInt32(Height,box+3) == FRE_OK);
    args[0] = original;
    CHECK(FRENewObject(key("Rectangle"),4,box,args+1,0) == FRE_OK);
    CHECK(FRENewObject(key("Point"),0,0,args+2,0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(base,args+4) == FRE_OK);
    CHECK(FRENewObjectFromUint32(Edited,args+5) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0x00ffffffU,args+6) == FRE_OK);
    CHECK(FRENewObjectFromBool(1,args+7) == FRE_OK);
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&copy,0) == FRE_OK);
    CHECK(FRENewObjectFromUTF8(2,key("="),args+3) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,4,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy,method,8,args,&result,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(result == original && exception == original);
    FREBitmapData2 view = {};
    uint32_t count = 0;
    for (unsigned i = 0; i < 6; ++i)
    {
        CHECK(FRENewObjectFromUTF8(operators[i][1] ? 3 : 2,key(operators[i]),args+3) == FRE_OK);
        CHECK(FRECallObjectMethod(copy,method,8,args,&result,&exception) == FRE_OK);
        CHECK(FREGetObjectAsUint32(result,&count) == FRE_OK && count == counts[i]);
        const uint32_t expected = counts[i] ? (probe.alpha ? Edited : Edited | 0xff000000U) : base;
        CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
        CHECK(view.bits32[0] == expected && view.bits32[5] == expected);
        CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    }
    FREObject one = 0;
    CHECK(FRENewObjectFromInt32(1,&one) == FRE_OK);
    CHECK(FRESetObjectProperty(args[2],key("x"),one,0) == FRE_OK);
    CHECK(FRENewObjectFromUTF8(3,key("=="),args+3) == FRE_OK);
    CHECK(FRENewObjectFromUint32(Original & 0x00ffffffU,args+4) == FRE_OK);
    args[0] = copy;
    CHECK(FRECallObjectMethod(copy,method,8,args,&result,0) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&count) == FRE_OK && count == 4);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[0] == base && view.bits32[1] == (probe.alpha ? Edited : Edited | 0xff000000U));
    CHECK(view.bits32[1] == view.bits32[2] && view.bits32[2] == view.bits32[5]);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRESetObjectProperty(args[2],key("x"),box[2],0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,5,args,&result,0) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&count) == FRE_OK && count == 0);
    CHECK(FRESetObjectProperty(args[2],key("x"),box[0],0) == FRE_OK);
    args[0] = original;
    CHECK(FRENewObjectFromUint32(base,args+4) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,5,args,0,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[2] == (probe.alpha ? 0U : 0xff000000U));
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    args[7] = one;
    CHECK(FRECallObjectMethod(copy,method,8,args,&result,0) == FRE_TYPE_MISMATCH);
    return true;
}
