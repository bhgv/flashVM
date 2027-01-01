/* Copyright (c) 2027 bhgv
 * EN: Data-only hit testing in the active FRE callback.
 * RU: Проверка пересечений по данным активного вызова FRE.
 */


/* [GC:] EN: Snapshot signed pixel coordinates without calling getters.
 * The native geometry fields have already passed the int32 range check.
 * RU: Снять целые координаты без вызова геттеров. Нативные поля геометрии
 * уже прошли проверку диапазона int32. */
FREResult hit_coordinates(Frame &frame, const FVM_Value &value, unsigned count, double *tuple)
{
    const FREResult status = coordinates(frame, value, count, tuple);
    if (status == FRE_OK)
    {
        for (unsigned i = 0; i < count; ++i)
        {
            tuple[i] = static_cast<int32_t>(tuple[i]);
        }
    }
    return status;
}


/* [GC:] EN: Accept native geometry or a complete bitmap with an explicit
 * origin. Borrow the callback roots and share the AVM2 clipped alpha scan.
 * RU: Принять нативную геометрию или целый растр с явным началом. Использовать
 * корни вызова и общий с AVM2 проход по альфа-каналам области пересечения. */
FREResult hit_image(Frame &frame, const FVM_BitmapState &first, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc < 3 || argc > 5)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *args[5];
    for (uint32_t i = 0; i < argc; ++i)
    {
        args[i] = frame.find(argv[i]);
        if (!args[i])
        {
            return FRE_INVALID_OBJECT;
        }
    }
    uint32_t alpha = 0, other = 1;
    if (!fvm_avm2::exact_byte_integer(*args[1], false, alpha) ||
        (argc == 5 && !fvm_avm2::exact_byte_integer(*args[4], false, other)))
    {
        return FRE_TYPE_MISMATCH;
    }
    const unsigned max_alpha = 255; /* EN/RU: RGBA8 alpha / Альфа RGBA8. */
    unsigned threshold = alpha > max_alpha ? max_alpha : alpha;
    double origin[2], box[4] = {0, 0, 1, 1};
    FREResult status = hit_coordinates(frame, *args[0], 2, origin);
    if (status != FRE_OK)
    {
        return status;
    }
    const FVM_BitmapState *second = 0;
    if (bitmap_argument(frame.owner, *args[2]))
    {
        second = live(*args[2]);
        if (!second)
        {
            return FRE_ILLEGAL_STATE;
        }
        if (argc < 4 || args[3]->type == FVM_VALUE_NULL)
        {
            return FRE_INVALID_ARGUMENT;
        }
        status = hit_coordinates(frame, *args[3], 2, box);
        box[2] = second->width;
        box[3] = second->height;
    }
    else
    {
        const unsigned fields = geometry_fields(frame.owner, *args[2]);
        if (fields != 2 && fields != 4)
        {
            return FRE_TYPE_MISMATCH;
        }
        if (argc > 3 && args[3]->type != FVM_VALUE_NULL)
        {
            double unused[2];
            status = hit_coordinates(frame, *args[3], 2, unused);
            if (status != FRE_OK)
            {
                return status;
            }
        }
        status = hit_coordinates(frame, *args[2], fields, box);
        if (fields == 2 && threshold == 0)
        {
            threshold = 1;
        }
    }
    if (status != FRE_OK || !out)
    {
        return status;
    }
    box[0] -= origin[0];
    box[1] -= origin[1];
    FVM_Value hit;
    fvm_value_boolean(&hit, false);
    FVM_ExecutionWorkScope work(frame.owner);
    const FVM_Result scan = fvm_avm2::bitmap_overlap(work, first, threshold, box, second,
        other > max_alpha ? max_alpha : other, hit);
    return scan == FVM_OK ? frame.store(hit, out) : fvm_fre_collections::result(scan);
}
