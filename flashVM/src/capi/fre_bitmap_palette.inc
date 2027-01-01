/* Copyright (c) 2027 bhgv
 * EN: Native Array palettes without guest code or per-cell FRE tokens.
 * RU: Палитры из нативных Array без кода гостя и токенов на каждую ячейку.
 */


/* [GC:] EN: Read only owned Array data. Holes, undefined and null contribute
 * zero. The caller has cleared the table and keeps the Array rooted.
 * RU: Читать только собственные данные Array. Пропуски, undefined и null
 * дают ноль. Вызывающий обнулил таблицу и удерживает Array. */
FREResult palette_channel(FVM_ExecutionWorkScope &work, FREObject token,
    fvm_avm2::BitmapColorTable &table)
{
    FVM_Object *array = 0;
    fvm_avm2::VectorValue *vector = 0;
    uint32_t length = 0;
    FREResult status = fvm_fre_collections::resolve(token, array, vector, length);
    if (status != FRE_OK || !array || vector)
    {
        return status == FRE_OK ? FRE_TYPE_MISMATCH : status;
    }
    for (uint32_t i = 0; i < length && i <= FVM_AVM2_BITMAP_CHANNEL_MAX; ++i)
    {
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        char name[sizeof("255")]; /* EN/RU: Last byte index / Последний индекс байта. */
        std::sprintf(name, "%u", static_cast<unsigned>(i));
        status = fvm_fre_collections::index_policy(*array, name, false);
        if (status != FRE_OK)
        {
            return status;
        }
        const FVM_Value *cell = array->indexed.get(i);
        if (cell && cell->type != FVM_VALUE_NULL && cell->type != FVM_VALUE_UNDEFINED &&
            !fvm_avm2::exact_byte_integer(*cell, false, table[i]))
        {
            return FRE_TYPE_MISMATCH;
        }
    }
    return FRE_OK;
}


/* [GC:] EN: Validate live callback operands and budget the temporary tables
 * and clipped RGBA copy together. No new handle escapes a void method.
 * RU: Проверить аргументы текущего вызова и общий бюджет временных таблиц
 * и копии области RGBA. Метод void не создаёт выходного токена. */
FREResult palette_image(Frame &frame, FVM_Object &object, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc < 3 || argc > 7)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *args[7];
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
    FVM_BitmapRegion region;
    region.source = args[0]->object;
    FREResult status = coordinates(frame, *args[1], 4, region.box);
    if (status == FRE_OK)
    {
        status = coordinates(frame, *args[2], 2, region.destination);
    }
    if (status != FRE_OK)
    {
        return status;
    }
    FVM_BitmapState *target = 0, *source = 0;
    if (!live(*args[0]) || fvm_bitmap_region_clip(&object, region, target, source) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    const size_t limit = frame.owner->runtime->config.memory_limit_bytes;
    const size_t budget = limit && limit < frame.available ? limit : frame.available;
    fvm_avm2::BitmapPalette tables = {{0}};
    if (budget < sizeof(tables))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    for (unsigned i = 0; i < FVM_AVM2_BITMAP_CHANNELS; ++i)
    {
        const unsigned index = 3 + i;
        if (index >= argc || args[index]->type == FVM_VALUE_NULL)
        {
            fvm_avm2::bitmap_identity_table(i, tables[i]);
        }
        else
        {
            status = palette_channel(work, argv[index], tables[i]);
            if (status != FRE_OK)
            {
                return status;
            }
        }
    }
    const FVM_Result result = fvm_avm2::bitmap_remap(work, object, *target, *source, region, tables, budget);
    if (result == FVM_OK && out)
    {
        *out = 0;
    }
    return fvm_fre_collections::result(result);
}
