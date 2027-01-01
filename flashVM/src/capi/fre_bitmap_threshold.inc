/* Copyright (c) 2027 bhgv
 * EN: Apply the same clipped unsigned ARGB threshold as ActionScript.
 * RU: Сравнение беззнакового ARGB с порогом в общей области с ActionScript.
 */


/* [GC:] EN: Resolve rooted tokens, charge the full area and reserve the result
 * before writing. No extension callback or property getter during traversal.
 * RU: Разрешить удерживаемые токены, учесть площадь и выделить результат до
 * записи. При обходе не вызывать расширение или геттеры свойств. */
FREResult threshold_image(Frame &frame, FVM_Object &object, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc < 5 || argc > 8)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *args[8];
    for (uint32_t i = 0; i < argc; ++i)
    {
        args[i] = frame.find(argv[i]);
        if (!args[i])
        {
            return FRE_INVALID_OBJECT;
        }
    }
    if (!bitmap_argument(frame.owner,*args[0]) || args[3]->type != FVM_VALUE_STRING ||
        (argc == 8 && args[7]->type != FVM_VALUE_BOOLEAN))
    {
        return FRE_TYPE_MISMATCH;
    }
    const bool copy = argc == 8 && args[7]->boolean;
    if (!live(*args[0]))
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_BitmapRegion region;
    region.source = args[0]->object;
    FREResult status = coordinates(frame,*args[1],4,region.box);
    if (status == FRE_OK)
    {
        status = coordinates(frame,*args[2],2,region.destination);
    }
    if (status != FRE_OK)
    {
        return status;
    }
    const unsigned comparison = fvm_bitmap_threshold_operator(*args[3]);
    if (comparison == 6)
    {
        return FRE_INVALID_ARGUMENT;
    }
    uint32_t words[3] = {0,0,0xffffffffU};
    for (uint32_t i = 4; i < argc && i < 7; ++i)
    {
        if (!fvm_avm2::exact_byte_integer(*args[i],false,words[i-4]))
        {
            return FRE_TYPE_MISMATCH;
        }
    }
    FVM_BitmapState *target = 0, *input = 0;
    if (fvm_bitmap_region_clip(&object,region,target,input) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    const size_t count = (size_t)region.width*region.height;
    const unsigned long limit = frame.owner->runtime->config.memory_limit_bytes;
    if (limit && count > limit/4U)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK || work.step(count) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FREObject token = 0;
    FVM_Value *result = 0;
    if (out)
    {
        FVM_Value initial;
        fvm_value_number(&initial,0);
        status = frame.store(initial,&token);
        if (status != FRE_OK)
        {
            return status;
        }
        result = &frame.values.find(reinterpret_cast<uintptr_t>(token))->second;
    }
    if (count && fvm_bitmap_publish_write(object) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    const unsigned passed = fvm_bitmap_threshold_pixels(*target,*input,region,comparison,
        words[0],words[1],words[2],copy);
    if (result)
    {
        fvm_value_number(result,passed);
        *out = token;
    }
    return FRE_OK;
}
