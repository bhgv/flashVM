/* Copyright (c) 2027 bhgv
 * [GC:] EN: Typed, clipped FRE writes, overlap, masks and short budgets.
 * RU: Типизированная запись через FRE, отсечение, перекрытие, маски и лимиты.
 */


/* [GC:] EN: Paint one column with half-even clipping, then shift the rows
 * down and to the right. Verify that a null mask does not change alpha.
 * RU: Закрасить столбец с округлением к чётному и сдвинуть вниз и вправо.
 * Проверить неизменность альфы при пустой маске. */
bool transfers(FREObject original)
{
    FREObject copy = 0, rectangle = 0, point = 0, color = 0, merge = 0;
    FREObject result = original, exception = original;
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&copy,0) == FRE_OK);
    FREObject numbers[4];
    CHECK(FRENewObjectFromDouble(-0.5,numbers) == FRE_OK);
    CHECK(FRENewObjectFromInt32(0,numbers+1) == FRE_OK);
    CHECK(FRENewObjectFromDouble(1.75,numbers+2) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1,numbers+3) == FRE_OK);
    CHECK(FRENewObject(key("Rectangle"),4,numbers,&rectangle,0) == FRE_OK);
    CHECK(FRENewObject(key("Point"),0,0,&point,0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0xffe02810U,&color) == FRE_OK);
    CHECK(FRENewObjectFromBool(1,&merge) == FRE_OK);
    FREObject fill[] = {rectangle,color};
    CHECK(FRECallObjectMethod(copy,key("fillRect"),1,fill,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(result == original);
    CHECK(FRECallObjectMethod(copy,key("fillRect"),2,fill,&result,&exception) == FRE_OK && !result);
    CHECK(FRESetObjectProperty(rectangle,key("x"),numbers[1],0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(Width,numbers+2) == FRE_OK);
    CHECK(FRESetObjectProperty(rectangle,key("width"),numbers[2],0) == FRE_OK);
    CHECK(FRESetObjectProperty(point,key("y"),numbers[3],0) == FRE_OK);
    FREObject args[] = {copy,rectangle,point,0,0,merge};
    CHECK(FRECallObjectMethod(copy,key("copyPixels"),5,args,&result,0) == FRE_OK && !result);
    CHECK(FRESetObjectProperty(point,key("y"),numbers[1],0) == FRE_OK);
    CHECK(FRESetObjectProperty(point,key("x"),numbers[3],0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("copyPixels"),3,args,0,0) == FRE_OK);
    FREBitmapData2 view = {};
    const uint32_t base = probe.alpha ? Original : Original|0xff000000U;
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[0] == 0xffe02810U && view.bits32[1] == 0xffe02810U && view.bits32[2] == base);
    CHECK(view.bits32[3] == 0xffe02810U && view.bits32[4] == base && view.bits32[5] == base);
    CHECK(FRECallObjectMethod(copy,key("copyPixels"),3,args,0,0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    args[3] = original;
    CHECK(FRECallObjectMethod(copy,key("copyPixels"),4,args,&result,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[1] == (probe.alpha ? 0x80e02810U : 0xffe02810U));
    CHECK(view.bits32[2] == view.bits32[1]);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("copyPixels"),6,args,&result,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[1] == (probe.alpha ? 0xc0e02810U : 0xffe02810U));
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    result = copy;
    args[5] = numbers[1];
    CHECK(FRECallObjectMethod(copy,key("copyPixels"),6,args,&result,0) == FRE_TYPE_MISMATCH);
    args[2] = rectangle;
    CHECK(FRECallObjectMethod(copy,key("copyPixels"),3,args,&result,0) == FRE_TYPE_MISMATCH);
    fill[1] = point;
    CHECK(FRECallObjectMethod(copy,key("fillRect"),2,fill,&result,&exception) == FRE_TYPE_MISMATCH);
    CHECK(result == copy && exception == original);
    return true;
}


/* [GC:] EN: Both source and mask alias the destination. Read one old
 * alpha per pixel. An allocation failure must not publish the transfer.
 * RU: Источник и маска совпадают с приёмником. Взять прежнюю альфу
 * пикселей. При нехватке памяти не публиковать изменения. */
FREObject masked_copy(FREContext, void *enough, uint32_t argc, FREObject argv[])
{
    FREObject result = argv[0];
    const FREResult status = FRECallObjectMethod(argv[0],key("copyPixels"),argc,argv,&result,0);
    probe.valid = enough ? status == FRE_OK && !result :
        status == FRE_INSUFFICIENT_MEMORY && result == argv[0];
    return argv[0];
}


/* [GC:] EN: Pass actual VM-created geometry into FRE. The clipped 2x2
 * snapshot takes sixteen bytes, even though the source is 3x2.
 * RU: Передать объекты геометрии VM в FRE. Обрезанный снимок 2x2
 * занимает 16 байт при исходном изображении 3x2. */
bool transfer_budget(FVM_Context *owner)
{
    FVM_Value args[4], coordinates[4], out;
    CHECK(image(owner,true,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    FVM_Object *rect = 0, *point = 0;
    fvm_value_number(coordinates,0);
    fvm_value_number(coordinates+1,0);
    fvm_value_number(coordinates+2,Width);
    fvm_value_number(coordinates+3,Height);
    CHECK(fvm_construct(owner,"flash.geom.Rectangle",4,coordinates,&rect) == FVM_OK);
    FVM_ObjectRootScope box(owner,rect);
    fvm_value_number(coordinates,1);
    CHECK(fvm_construct(owner,"flash.geom.Point",2,coordinates,&point) == FVM_OK);
    FVM_ObjectRootScope origin(owner,point);
    args[1] = object(rect);
    args[2] = object(point);
    args[3] = args[0];
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(args[0].object);
    CHECK(bitmap && fvm_bitmap_lock_picture(*args[0].object,true) == FVM_OK);
    const unsigned long total = 4U*(sizeof(FREObject)+sizeof(FVM_Value)) + 16U;
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    for (unsigned enough = 0; enough < 2; ++enough)
    {
        owner->runtime->config.memory_limit_bytes = total-1U+enough;
        const FVM_Result rc = fvm_fre_invoke(owner,&probe,masked_copy,enough ? &probe : 0,4,args,&out);
        owner->runtime->config.memory_limit_bytes = saved;
        CHECK(rc == FVM_OK && probe.valid && out.object == args[0].object);
        CHECK(pixel(*bitmap,0) == Original);
        CHECK(pixel(*bitmap,1) == (enough ? 0x40402010U : Original));
        CHECK(pixel(*bitmap,2) == pixel(*bitmap,1));
        CHECK(pixel(*fvm_bitmap_paint_source(args[0].object),1) == Original);
    }
    CHECK(palette_budget(owner, args, *bitmap));
    CHECK(dissolve_budget(owner, args, *bitmap));
    CHECK(fvm_bitmap_lock_picture(*args[0].object,false) == FVM_OK);
    return true;
}


/* [GC:] EN: Exercise both shift directions, separate source, alpha rules,
 * clipping, weight saturation and validation before the first update.
 * RU: Проверить сдвиги в обе стороны, отдельный источник, альфу, отсечение,
 * насыщение весов и проверку аргументов до первой записи. */
bool channels(FREObject original)
{
    FREObject copy = 0, rectangle = 0, point = 0, result = original, exception = original;
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&copy,0) == FRE_OK);
    const uint32_t values[] = {0,1,2,3,4,8,128,256,257,0x10eeccaaU};
    FREObject numbers[10];
    for (unsigned i = 0; i < 10; ++i)
    {
        CHECK(FRENewObjectFromUint32(values[i],numbers+i) == FRE_OK);
    }
    FREObject box[] = {numbers[0],numbers[0],numbers[3],numbers[2]};
    FREObject pos[] = {numbers[1],numbers[0]};
    CHECK(FRENewObject(key("Rectangle"),4,box,&rectangle,0) == FRE_OK);
    CHECK(FRENewObject(key("Point"),2,pos,&point,0) == FRE_OK);
    FREObject write[] = {numbers[0],numbers[0],numbers[9]};
    CHECK(FRECallObjectMethod(copy,key("setPixel32"),3,write,0,0) == FRE_OK);
    FREObject args[] = {copy,rectangle,point,numbers[1],numbers[1],numbers[0],numbers[7]};
    CHECK(FRECallObjectMethod(copy,key("copyChannel"),5,args,&result,0) == FRE_OK && !result);
    FREBitmapData2 view = {};
    const uint32_t base = probe.alpha ? Original : Original|0xff000000U;
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[1] == ((base&0xff00ffffU)|0xee0000U) && view.bits32[2] == base);
    CHECK(FRECallObjectMethod(copy,key("merge"),7,args,0,0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    args[3] = numbers[2];
    args[4] = numbers[5];
    CHECK(FRECallObjectMethod(copy,key("copyChannel"),5,args,0,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[1] == (probe.alpha ? 0xccee2010U : 0xffee2010U));
    CHECK(view.bits32[2] == (probe.alpha ? 0x20402010U : 0xff402010U));
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRESetObjectProperty(rectangle,key("x"),numbers[1],0) == FRE_OK);
    CHECK(FRESetObjectProperty(point,key("x"),numbers[0],0) == FRE_OK);
    args[3] = numbers[8];
    args[4] = numbers[6];
    args[5] = numbers[0];
    args[6] = numbers[7];
    CHECK(FRECallObjectMethod(copy,key("merge"),7,args,0,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[0] == (probe.alpha ? 0xccee76aaU : 0xffee76aaU));
    CHECK(view.bits32[1] == (probe.alpha ? 0x20402010U : 0xff402010U));
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    args[0] = original;
    args[4] = numbers[7];
    args[5] = numbers[7];
    CHECK(FRECallObjectMethod(copy,key("merge"),7,args,&result,&exception) == FRE_OK && !result);
    result = copy;
    CHECK(FRECallObjectMethod(copy,key("merge"),6,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy,key("copyChannel"),6,args,&result,0) == FRE_INVALID_ARGUMENT);
    args[6] = point;
    CHECK(FRECallObjectMethod(copy,key("merge"),7,args,&result,&exception) == FRE_TYPE_MISMATCH);
    args[3] = rectangle;
    CHECK(FRECallObjectMethod(copy,key("copyChannel"),5,args,&result,0) == FRE_TYPE_MISMATCH);
    CHECK(result == copy && exception == original);
    CHECK(FREAcquireBitmapData2(copy,&view) == FRE_OK);
    CHECK(view.bits32[0] == base && view.bits32[1] == base);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    return true;
}
