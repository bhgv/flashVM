/* Copyright (c) 2027 bhgv
 * [GC:] EN: ARGB exchange at the native callback and SWF51 boundaries.
 * RU: Обмен ARGB на границах нативного вызова и SWF51.
 */


/* EN: Read cursor using a public property, without repositioning the input.
 * RU: Проверить курсор через публичное свойство без перемотки входа. */
bool cursor(FREObject buffer, uint32_t expected)
{
    FREObject value = 0;
    uint32_t position = 0;
    return FREGetObjectProperty(buffer,key("position"),&value,0) == FRE_OK &&
        FREGetObjectAsUint32(value,&position) == FRE_OK && position == expected;
}


/* [GC:] EN: Check clipped reads, half-even edges, a one-byte shortage,
 * an unaligned little-endian transfer and a zero-area operation.
 * RU: Проверить отсечение, округление краёв к чётному, нехватку байта,
 * невыровненный перенос little-endian и пустую область. */
bool pixel_buffers(FREObject original)
{
    FREObject copy = 0, rectangle = 0, buffer = 0, one = 0, empty = 0, endian = 0;
    FREObject args[4], result = original, exception = original;
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&copy,0) == FRE_OK);
    CHECK(FRENewObjectFromDouble(-1.5,args) == FRE_OK);
    CHECK(FRENewObjectFromInt32(0,args+1) == FRE_OK);
    CHECK(FRENewObjectFromInt32(4,args+2) == FRE_OK);
    CHECK(FRENewObjectFromInt32(2,args+3) == FRE_OK);
    CHECK(FRENewObject(key("Rectangle"),4,args,&rectangle,0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("getPixels"),1,&rectangle,&buffer,0) == FRE_OK && cursor(buffer,16));
    FREByteArray view = {};
    CHECK(FREAcquireByteArray(buffer,&view) == FRE_OK && view.length == 16);
    for (unsigned i = 0; i < 16; i += 4)
    {
        CHECK(view.bytes[i] == (probe.alpha ? 0x80 : 0xff) && view.bytes[i+1] == 0x40 &&
            view.bytes[i+2] == 0x20 && view.bytes[i+3] == 0x10);
    }
    CHECK(FREReleaseByteArray(buffer) == FRE_OK);
    CHECK(FRENewObjectFromUint32(1,&one) == FRE_OK);
    CHECK(FRESetObjectProperty(buffer,key("position"),one,0) == FRE_OK);
    FREObject write[] = {rectangle,buffer};
    CHECK(FRECallObjectMethod(copy,key("setPixels"),2,write,&result,&exception) == FRE_ILLEGAL_STATE);
    CHECK(result == original && exception == original && cursor(buffer,1));
    FREBitmapData2 image = {};
    CHECK(FREAcquireBitmapData2(copy,&image) == FRE_OK);
    const uint32_t base = probe.alpha ? Original : Original|0xff000000U;
    for (unsigned i = 0; i < Width*Height; ++i)
    {
        CHECK(image.bits32[i] == base);
    }
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    const uint8_t little[] = "littleEndian";
    CHECK(FRENewObjectFromUTF8(sizeof(little),little,&endian) == FRE_OK);
    CHECK(FRESetObjectProperty(buffer,key("endian"),endian,0) == FRE_OK);
    CHECK(FRESetObjectProperty(rectangle,key("height"),one,0) == FRE_OK);
    CHECK(FREAcquireByteArray(buffer,&view) == FRE_OK);
    for (unsigned i = 1; i < 9; i += 4)
    {
        view.bytes[i] = 0x30;
        view.bytes[i+1] = 0x20;
        view.bytes[i+2] = 0x10;
        view.bytes[i+3] = i == 1 ? 255 : 0;
    }
    CHECK(FREReleaseByteArray(buffer) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("setPixels"),2,write,&result,0) == FRE_OK && !result && cursor(buffer,9));
    CHECK(FREAcquireBitmapData2(copy,&image) == FRE_OK);
    CHECK(image.bits32[0] == 0xff102030U && image.bits32[1] == (probe.alpha ? 0 : 0xff102030U));
    CHECK(image.bits32[2] == base && image.bits32[3] == base);
    CHECK(FREReleaseBitmapData(copy) == FRE_OK);
    CHECK(FRESetObjectProperty(rectangle,key("width"),one,0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("getPixels"),1,&rectangle,&empty,0) == FRE_OK && cursor(empty,0));
    CHECK(FREAcquireByteArray(empty,&view) == FRE_OK && !view.length && !view.bytes);
    CHECK(FREReleaseByteArray(empty) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("setPixels"),2,write,0,0) == FRE_OK && cursor(buffer,9));
    write[1] = original;
    CHECK(FRECallObjectMethod(copy,key("setPixels"),2,write,0,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(copy,key("getPixels"),1,&copy,0,0) == FRE_TYPE_MISMATCH);
    CHECK(FRECallObjectMethod(copy,key("setPixels"),1,write,0,0) == FRE_INVALID_ARGUMENT);
    return true;
}


/* [GC:] EN: Return a detached buffer or verify rejection preserves output.
 * RU: Вернуть независимый буфер или проверить неизменность выхода при отказе. */
FREObject read_region(FREContext, void *enough, uint32_t argc, FREObject argv[])
{
    FREObject result = argv[0];
    const FREResult status = FRECallObjectMethod(argv[0],key("getPixels"),argc-1,argv+1,&result,0);
    probe.valid = enough ? status == FRE_OK && result && result != argv[0] :
        status == FRE_INSUFFICIENT_MEMORY && result == argv[0];
    return result;
}


/* [GC:] EN: Use public AVM2 late calls and FRE to exchange a 3x2 rectangle.
 * The native frame must fit both roots and the entire 24-byte buffer.
 * RU: Вызвать AVM2 по имени и FRE для прямоугольника 3x2. В нативном
 * кадре проверить границу двух корней и всех 24 байт результата. */
bool pixel_budget(FVM_Context *owner, FVM_Object *clip)
{
    FVM_Value args[4], coordinates[4], out;
    CHECK(image(owner,true,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    FVM_Object *rect = 0;
    fvm_value_number(coordinates,0);
    fvm_value_number(coordinates+1,0);
    fvm_value_number(coordinates+2,Width);
    fvm_value_number(coordinates+3,Height);
    CHECK(fvm_construct(owner,"flash.geom.Rectangle",4,coordinates,&rect) == FVM_OK);
    FVM_ObjectRootScope retained(owner,rect);
    args[1] = object(rect);
    const unsigned long total = 2U*(sizeof(FREObject)+sizeof(FVM_Value)) + 2U*sizeof(FVM_Value) + 24U;
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    for (unsigned enough = 0; enough < 2; ++enough)
    {
        owner->runtime->config.memory_limit_bytes = total-1U+enough;
        const FVM_Result rc = fvm_fre_invoke(owner,&probe,read_region,enough ? &probe : 0,2,args,&out);
        owner->runtime->config.memory_limit_bytes = saved;
        CHECK(rc == FVM_OK && probe.valid);
    }
    FVM_ObjectRootScope buffer(owner,out.object);
    ByteArray *bytes = byte_array(owner,out);
    CHECK(bytes && bytes->data.size() == 24 && bytes->position == 24 && !bytes->little);
    bytes->data[0] = 255;
    bytes->data[1] = 0xb7;
    bytes->position = 0;
    args[3] = out;
    args[2] = args[1];
    fvm_value_string(args+1,"setPixels");
    CHECK(guest(clip,LateCall,args,out) == FVM_OK && bytes->position == 24);
    CHECK(pixel(*fvm_bitmap_pixels(args[0].object),0) == 0xffb72010U);
    fvm_value_string(args+1,"getPixels");
    CHECK(guest(clip,LateOne,args,out) == FVM_OK);
    ByteArray *copy = byte_array(owner,out);
    CHECK(copy && copy != bytes && copy->position == 24 && copy->data[1] == 0xb7);
    return true;
}
