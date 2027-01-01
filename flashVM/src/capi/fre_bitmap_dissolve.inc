/* Copyright (c) 2027 bhgv
 * [GC:] EN: Resume the same clipped pixel permutation as AS3.
 * RU: Продолжить перестановку пикселей в отсечённой области как в AS3.
 */


/* [GC:] EN: Never coerce arguments through guest code. The receiver and
 * source stay rooted while reserving the optional continuation token.
 * RU: Не приводить аргументы через гостевой код. Удерживать приёмник и
 * источник при выделении необязательного токена продолжения. */
FREResult dissolve_image(Frame &frame, FVM_Object &object, FVM_BitmapState &bitmap,
    uint32_t argc, FREObject argv[], FREObject *out)
{
    if (argc < 3 || argc > 6)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *args[6];
    for (uint32_t i = 0; i < argc; ++i)
    {
        args[i] = frame.find(argv[i]);
        if (!args[i])
        {
            return FRE_INVALID_OBJECT;
        }
    }
    if (!bitmap_argument(frame.owner, *args[0]))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (!live(*args[0]))
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_BitmapDissolve edit;
    edit.region.source = args[0]->object;
    FREResult status = coordinates(frame, *args[1], 4, edit.region.box);
    if (status == FRE_OK)
    {
        status = coordinates(frame, *args[2], 2, edit.region.destination);
    }
    if (status != FRE_OK)
    {
        return status;
    }
    double options[3] = {0, 0, 0};
    for (uint32_t i = 3; i < argc; ++i)
    {
        uint32_t bits = 0;
        if (!fvm_avm2::exact_byte_integer(*args[i], i != 5, bits))
        {
            return FRE_TYPE_MISMATCH;
        }
        options[i - 3] = args[i]->number;
    }
    if (options[1] < 0)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const size_t reserve = out ? sizeof(FVM_Value) : 0;
    if (reserve > frame.available)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t limit = frame.owner->runtime->config.memory_limit_bytes;
    const size_t room = frame.available - reserve;
    FVM_ExecutionWorkScope work(frame.owner);
    const FVM_Result result = edit.stage(frame.owner, &object, options[0], options[1], options[2],
        options[1] == 0, limit && limit < room ? limit : room, work);
    if (result != FVM_OK || edit.next < 0)
    {
        return result == FVM_OK ? FRE_ILLEGAL_STATE : fvm_fre_collections::result(result);
    }
    FREObject token = 0;
    if (out)
    {
        FVM_Value seed;
        fvm_value_number(&seed, edit.next);
        status = frame.store(seed, &token);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    if (!edit.pixels.empty())
    {
        if (fvm_bitmap_publish_write(object) != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        edit.apply(bitmap);
    }
    if (out)
    {
        *out = token;
    }
    return FRE_OK;
}
