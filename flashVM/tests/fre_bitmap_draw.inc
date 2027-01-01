/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify affine drawing on real callback-local bitmaps.
 * RU: Проверить аффинную отрисовку на реальных растрах обработчика.
 */


/* [GC:] EN: Shift an image onto itself. Color and blend into just one
 * destination pixel, checking both the copied and untouched neighbors.
 * RU: Сдвинуть изображение поверх себя. Изменить цвет и смешать один
 * пиксель назначения. Сверить перенесённые и нетронутые соседние точки. */
bool draw_images(FREObject original)
{
    const uint8_t *method = key("draw");
    FREObject copy = 0, out = original, exception = original;
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&copy,0) == FRE_OK);
    FREBitmapData2 view = {};
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    for (unsigned i = 0; i < Width*Height; ++i)
    {
        view.bits32[i] = 0xff102030U+i;
    }
    CHECK(FREInvalidateBitmapDataRect(copy,0,0,Width,Height) == FRE_OK);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    FREObject zero = 0, one = 0;
    CHECK(FRENewObjectFromInt32(0,&zero) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1,&one) == FRE_OK);
    FREObject args[7] = {copy,one,0,0,0,0,0};
    CHECK(FRECallObjectMethod(copy,method,0,0,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy,method,7,args,&out,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy,method,2,args,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(copy,method,1,&one,&out,0) == FRE_TYPE_MISMATCH);
    FREObject affine[] = {one,zero,zero,one,one,zero};
    CHECK(FRENewObject(key("Matrix"),6,affine,args+1,0) == FRE_OK);
    args[2] = args[1];
    CHECK(FRECallObjectMethod(copy,method,3,args,&out,0) == FRE_TYPE_MISMATCH);
    args[2] = 0;
    CHECK(FRENewObjectFromUTF8(6,key("bogus"),args+3) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,4,args,&out,0) == FRE_INVALID_ARGUMENT);
    args[3] = 0;
    args[4] = args[1];
    CHECK(FRECallObjectMethod(copy,method,5,args,&out,0) == FRE_TYPE_MISMATCH);
    args[4] = 0;
    CHECK(FRECallObjectMethod(copy,method,6,args,&out,0) == FRE_TYPE_MISMATCH);
    CHECK(out == original);
    CHECK(FRECallObjectMethod(copy,method,5,args,&out,&exception) == FRE_OK && !out);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[0] == 0xff102030U && view.bits32[1] == 0xff102030U);
    CHECK(view.bits32[2] == 0xff102031U && view.bits32[5] == 0xff102034U);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    FREObject area[] = {one,zero,one,one};
    CHECK(FRENewObject(key("Rectangle"),4,area,args+4,0) == FRE_OK);
    CHECK(FRENewObject(key("ColorTransform"),0,0,args+2,0) == FRE_OK);
    FREObject color = 0;
    CHECK(FRENewObjectFromUint32(0x040608U,&color) == FRE_OK);
    CHECK(FRESetObjectProperty(args[2],key("color"),color,0) == FRE_OK);
    CHECK(FRENewObjectFromBool(1,args+5) == FRE_OK);
    CHECK(FRENewObjectFromUTF8(4,key("add"),args+3) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,6,args,0,0) == FRE_OK);
    CHECK(FRENewObjectFromUTF8(6,key("erase"),args+3) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,6,args,0,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[0] == 0xff102030U && view.bits32[1] == 0xff142638U);
    CHECK(view.bits32[2] == 0xff102031U && view.bits32[4] == 0xff102033U);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(exception == original);
    return true;
}


/* [GC:] EN: Draw the only argument onto itself under the exact frame budget.
 * RU: Нарисовать единственный аргумент поверх себя при точном бюджете кадра. */
FREObject try_draw(FREContext, void *enough, uint32_t argc, FREObject argv[])
{
    FREObject out = argc ? argv[0] : 0;
    const FREResult result = FRECallObjectMethod(out,key("draw"),argc,argv,&out,0);
    probe.valid = argc == 1 && (enough ? result == FRE_OK && !out :
        result == FRE_INSUFFICIENT_MEMORY && out == argv[0]);
    return 0;
}


/* [GC:] EN: Verify that a one-byte deficit changes neither pixels nor
 * stage visibility. A successful self-draw raises alpha from 128 to 192.
 * RU: При нехватке байта проверить пиксели и отсутствие обновления сцены.
 * Успешная отрисовка поверх себя повышает альфу со 128 до 192. */
bool draw_budget(FVM_Context *owner)
{
    FVM_Value source, out;
    CHECK(image(owner,true,source) == FVM_OK);
    FVM_ObjectRootScope root(owner,source.object);
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    const unsigned long total = sizeof(FREObject)+sizeof(FVM_Value)+Width*Height*4U;
    for (unsigned enough = 0; enough < 2; ++enough)
    {
        int requested = 0;
        CHECK(fvm_stage_take_update(owner,&requested) == FVM_OK);
        owner->runtime->config.memory_limit_bytes = total-1U+enough;
        const FVM_Result rc = fvm_fre_invoke(owner,&probe,try_draw,enough ? &probe : 0,1,&source,&out);
        owner->runtime->config.memory_limit_bytes = saved;
        CHECK(rc == FVM_OK && probe.valid);
        CHECK(pixel(*fvm_bitmap_pixels(source.object),0) == (enough ? 0xc0402010U : Original));
        CHECK(fvm_stage_get_update(owner,&requested) == FVM_OK && !!requested == !!enough);
    }
    return true;
}
