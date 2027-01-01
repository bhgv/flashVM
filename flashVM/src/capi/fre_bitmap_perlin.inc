/* Copyright (c) 2027 bhgv
 * [GC:] EN: Perlin noise with callback-local Array and Point inputs.
 * RU: Шум Перлина с Array и Point из текущего нативного вызова.
 */


/* [GC:] EN: Read only owned Array entries. Holes, nulls and missing
 * octaves retain the zero offsets in the options.
 * RU: Читать собственные элементы Array. Для пропусков, null и отсутствующих
 * октав оставить нулевые сдвиги параметров. */
FREResult perlin_offsets(Frame &frame, FREObject token, FVM_PerlinOptions &options,
    FVM_ExecutionWorkScope &work)
{
    FVM_Object *array = 0;
    fvm_avm2::VectorValue *vector = 0;
    uint32_t length = 0;
    FREResult status = fvm_fre_collections::resolve(token, array, vector, length);
    if (status != FRE_OK || !array || vector)
    {
        return status == FRE_OK ? FRE_TYPE_MISMATCH : status;
    }
    for (unsigned i = 0; i < options.octaves && i < length; ++i)
    {
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        char name[sizeof("4294967295")];
        std::sprintf(name, "%u", i);
        status = fvm_fre_collections::index_policy(*array, name, false);
        if (status != FRE_OK)
        {
            return status;
        }
        const FVM_Value *entry = array->indexed.get(i);
        if (!entry || entry->type == FVM_VALUE_NULL || entry->type == FVM_VALUE_UNDEFINED)
        {
            continue;
        }
        double xy[2];
        status = coordinates(frame, *entry, 2, xy);
        if (status != FRE_OK)
        {
            return status;
        }
        if (std::fabs(xy[0]) > 1000000 || std::fabs(xy[1]) > 1000000)
        {
            return FRE_INVALID_ARGUMENT;
        }
        options.offsets[i].x = xy[0];
        options.offsets[i].y = xy[1];
    }
    return FRE_OK;
}


/* [GC:] EN: Check exact argument types and snapshot offsets before
 * generating the replacement. No property coercion or nested guest calls.
 * RU: Проверить точные типы и скопировать сдвиги до генерации растра.
 * Не приводить свойства и не вызывать гостевой код. */
FREResult perlin_image(Frame &frame, FVM_Object &object, FVM_BitmapState &bitmap,
    uint32_t argc, FREObject argv[], FREObject *out)
{
    if (argc < 6 || argc > 9)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *args[9];
    for (uint32_t i = 0; i < argc; ++i)
    {
        args[i] = frame.find(argv[i]);
        if (!args[i])
        {
            return FRE_INVALID_OBJECT;
        }
    }
    uint32_t count = 0, seed = 0, channels = 7;
    if (args[0]->type != FVM_VALUE_NUMBER || args[1]->type != FVM_VALUE_NUMBER ||
        !fvm_avm2::exact_byte_integer(*args[2], false, count) ||
        !fvm_avm2::exact_byte_integer(*args[3], true, seed) ||
        args[4]->type != FVM_VALUE_BOOLEAN || args[5]->type != FVM_VALUE_BOOLEAN ||
        (argc > 6 && !fvm_avm2::exact_byte_integer(*args[6], false, channels)) ||
        (argc > 7 && args[7]->type != FVM_VALUE_BOOLEAN))
    {
        return FRE_TYPE_MISMATCH;
    }
    FVM_PerlinOptions options = {};
    options.base_x = args[0]->number;
    options.base_y = args[1]->number;
    if (!options.valid(count))
    {
        return FRE_INVALID_ARGUMENT;
    }
    options.octaves = count;
    options.seed = seed;
    options.channels = channels & 15U;
    options.stitch = args[4]->boolean != 0;
    options.fractal = args[5]->boolean != 0;
    options.gray = argc > 7 && args[7]->boolean != 0;
    FVM_ExecutionWorkScope work(frame.owner);
    if (argc == 9 && args[8]->type != FVM_VALUE_NULL)
    {
        const FREResult status = perlin_offsets(frame, argv[8], options, work);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    const size_t limit = frame.owner->runtime->config.memory_limit_bytes;
    const size_t budget = limit && limit < frame.available ? limit : frame.available;
    FVM_Result result = options.generate(&bitmap, work, budget);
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
