/* Copyright (c) 2027 bhgv
 * [GC:] EN: Native BitmapData.noise with rooted scalar inputs.
 * RU: Нативный BitmapData.noise с удерживаемыми скалярными аргументами.
 */


/* [GC:] EN: Reject coercion and reserve a full working image from the
 * callback budget. Do not publish a partial image or change a failed result.
 * RU: Не приводить типы. Проверить место для всей рабочей копии в бюджете
 * вызова. При ошибке сохранить прежние пиксели и выходной токен. */
FREResult noise_image(Frame &frame, FVM_Object &object, FVM_BitmapState &bitmap,
    uint32_t argc, FREObject argv[], FREObject *out)
{
    if (!argc || argc > 5)
    {
        return FRE_INVALID_ARGUMENT;
    }
    uint32_t words[4] = {0, 0, 255, 7};
    bool gray = false;
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *arg = frame.find(argv[i]);
        if (!arg)
        {
            return FRE_INVALID_OBJECT;
        }
        if (i < 4)
        {
            if (!fvm_avm2::exact_byte_integer(*arg, i == 0, words[i]))
            {
                return FRE_TYPE_MISMATCH;
            }
        }
        else if (arg->type == FVM_VALUE_BOOLEAN)
        {
            gray = arg->boolean != 0;
        }
        else
        {
            return FRE_TYPE_MISMATCH;
        }
    }
    const size_t limit = frame.owner->runtime->config.memory_limit_bytes;
    const size_t budget = limit && limit < frame.available ? limit : frame.available;
    FVM_ExecutionWorkScope work(frame.owner);
    FVM_Result result = fvm_bitmap_noise_pixels(bitmap, work, budget, words[0], words[1], words[2], words[3], gray);
    if (result == FVM_OK)
    {
        result = fvm_bitmap_publish_write(object);
    }
    if (result == FVM_OK && out)
    {
        *out = 0;
    }
    return fvm_fre_collections::result(result);
}
