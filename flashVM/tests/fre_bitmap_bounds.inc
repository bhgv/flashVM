/* Copyright (c) 2027 bhgv
 * [GC:] EN: Masked bounds in the local FRE callback and the SWF51 caller.
 * RU: Границы по маске в локальном вызове FRE и вызывающем SWF51.
 */


/* EN: Read all four coordinates using only public tokens.
 * RU: Получить четыре координаты только через публичные токены. */
bool rectangle_is(FREObject rect, unsigned x, unsigned y, unsigned width, unsigned height)
{
    const char *names[] = {"x","y","width","height"};
    const unsigned expected[] = {x,y,width,height};
    for (unsigned i = 0; i < 4; ++i)
    {
        FREObject field = 0;
        uint32_t number = 0;
        CHECK(FREGetObjectProperty(rect,key(names[i]),&field,0) == FRE_OK);
        CHECK(FREGetObjectAsUint32(field,&number) == FRE_OK && number == expected[i]);
    }
    return true;
}


/* [GC:] EN: Cover edges, RGB versus alpha, complement, empty result,
 * independent rectangles and consuming the result in another native call.
 * RU: Проверить края, RGB и альфу, инверсию, пустой результат,
 * независимые прямоугольники и передачу результата другому методу. */
bool masked_bounds(FREObject original)
{
    const uint8_t *method = key("getColorBoundsRect");
    FREObject copy = 0, args[4] = {}, pixel_args[3], result = original, exception = original;
    CHECK(FRECallObjectMethod(original,key("clone"),0,0,&copy,0) == FRE_OK);
    CHECK(FREGetObjectProperty(original,key("rect"),&result,&exception) == FRE_OK);
    CHECK(rectangle_is(result,0,0,Width,Height));
    CHECK(FRESetObjectProperty(original,key("rect"),result,0) == FRE_READ_ONLY);
    CHECK(FRECallObjectMethod(result,key("setEmpty"),0,0,0,0) == FRE_OK);
    CHECK(FREGetObjectProperty(original,key("rect"),&result,0) == FRE_OK);
    CHECK(rectangle_is(result,0,0,Width,Height) && exception == original);
    result = original;
    CHECK(FRENewObjectFromUint32(0x00ffffffU,args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0x00345678U,args+1) == FRE_OK);
    CHECK(FRENewObjectFromBool(0,args+2) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,1,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(copy,method,4,args,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(result == original);
    CHECK(FRECallObjectMethod(copy,method,2,args,&result,&exception) == FRE_OK);
    CHECK(exception == original && rectangle_is(result,0,0,0,0));
    FREObject empty = result;
    CHECK(FRENewObjectFromInt32(2,pixel_args) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1,pixel_args+1) == FRE_OK);
    CHECK(FRENewObjectFromUint32(Edited,pixel_args+2) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,key("setPixel32"),3,pixel_args,0,0) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,2,args,&result,0) == FRE_OK);
    CHECK(rectangle_is(result,2,1,1,1) && rectangle_is(empty,0,0,0,0));
    FREObject area = result;
    FREObject masked[] = {args[0],pixel_args[2]};
    CHECK(FRECallObjectMethod(copy,method,2,masked,&result,0) == FRE_OK);
    CHECK(rectangle_is(result,0,0,0,0));
    CHECK(FRECallObjectMethod(copy,method,3,args,&result,0) == FRE_OK);
    CHECK(rectangle_is(result,0,0,Width,Height));
    FREObject fill[] = {area,args[1]};
    CHECK(FRECallObjectMethod(copy,key("fillRect"),2,fill,0,0) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0xff000000U,args) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0,args+1) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,2,args,&result,0) == FRE_OK);
    CHECK(probe.alpha ? rectangle_is(result,2,1,1,1) : rectangle_is(result,0,0,0,0));
    CHECK(FRECallObjectMethod(copy,method,2,args,0,0) == FRE_OK);
    FREObject before = result;
    args[2] = args[0];
    CHECK(FRECallObjectMethod(copy,method,3,args,&result,0) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObjectFromDouble(0.5,args) == FRE_OK);
    CHECK(FRECallObjectMethod(copy,method,2,args,&result,0) == FRE_TYPE_MISMATCH);
    CHECK(result == before);
    return true;
}


/* [GC:] EN: Return a rectangle only after its complete budget fits.
 * RU: Вернуть прямоугольник только при достаточном общем бюджете. */
FREObject read_bounds(FREContext, void *enough, uint32_t argc, FREObject argv[])
{
    FREObject result = argv[0];
    const FREResult status = FRECallObjectMethod(argv[0],key("getColorBoundsRect"),argc-1,argv+1,&result,0);
    probe.valid = enough ? status == FRE_OK && result && result != argv[0] :
        status == FRE_INSUFFICIENT_MEMORY && result == argv[0];
    return result;
}


/* [GC:] EN: Exact six-cell result, one byte short, and guest parity on the
 * same live bitmap. A masked color outside the mask never matches.
 * RU: Шесть ячеек результата, нехватка байта и сверка с гостем на том же
 * живом растре. Цвет с битами за пределами маски не даёт совпадений. */
bool bounds_budget(FVM_Context *owner, FVM_Object *clip)
{
    FVM_Value args[4], out;
    CHECK(image(owner,true,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    fvm_value_number(args+1,0x00ff0000U);
    fvm_value_number(args+2,0x00400000U);
    const unsigned long total = 3U*(sizeof(FREObject)+sizeof(FVM_Value)) + 6U*sizeof(FVM_Value);
    const unsigned long saved = owner->runtime->config.memory_limit_bytes;
    for (unsigned enough = 0; enough < 2; ++enough)
    {
        owner->runtime->config.memory_limit_bytes = total-1U+enough;
        const FVM_Result rc = fvm_fre_invoke(owner,&probe,read_bounds,enough ? &probe : 0,3,args,&out);
        owner->runtime->config.memory_limit_bytes = saved;
        CHECK(rc == FVM_OK && probe.valid);
    }
    CHECK(out.type == FVM_VALUE_OBJECT && out.object->resource_kind == FVM_RESOURCE_RECTANGLE);
    FVM_ObjectRootScope retained(owner,out.object);
    const FVM_Value *width = out.object->properties.get("width");
    CHECK(width && width->type == FVM_VALUE_NUMBER && width->number == Width);
    args[3] = args[2];
    args[2] = args[1];
    fvm_value_string(args+1,"getColorBoundsRect");
    CHECK(guest(clip,LateCall,args,out) == FVM_OK && out.type == FVM_VALUE_OBJECT);
    const FVM_Value *other = out.object->properties.get("width");
    CHECK(other && other->number == Width);
    fvm_value_number(args+3,0xff400000U);
    CHECK(guest(clip,LateCall,args,out) == FVM_OK && out.type == FVM_VALUE_OBJECT);
    other = out.object->properties.get("width");
    CHECK(other && other->number == 0);
    return true;
}
