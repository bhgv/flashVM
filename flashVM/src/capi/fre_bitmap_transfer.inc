/* Copyright (c) 2027 bhgv
 * [GC:] EN: Data-only FRE arguments for BitmapData region methods.
 * RU: Аргументы FRE без скриптов для методов областей BitmapData.
 */


/* [GC:] EN: Snapshot a native Point or Rectangle directly. Never evaluate
 * a missing or intercepted coordinate, even if it exists on a prototype.
 * RU: Скопировать собственные координаты Point либо Rectangle. Не искать
 * отсутствующие или перехваченные поля в прототипах. */
FREResult coordinates(Frame &frame, const FVM_Value &value, unsigned count, double *out)
{
    if (geometry_fields(frame.owner,value) != count)
    {
        return FRE_TYPE_MISMATCH;
    }
    const FVM_Object &object = *value.object;
    for (unsigned i = 0; i < count; ++i)
    {
        const char *name = coordinate_name(i);
        const FVM_Value *field = object.properties.get(name);
        if (!field || object.accessors.get_entry(name) || object.watchers.get_entry(name) ||
            object.methods.find(name) != object.methods.end())
        {
            return FRE_ILLEGAL_STATE;
        }
        if (!coordinate_value(*field) || field->number < FVM_INT32_MIN_NUMBER ||
            field->number > FVM_INT32_MAX_NUMBER)
        {
            return FRE_TYPE_MISMATCH;
        }
        out[i] = field->number;
    }
    return FRE_OK;
}


/* [GC:] EN: Resolve all tokens before edits. Pass plain numbers to the
 * same clipping, alpha and overlap routines used by the VM.
 * RU: Проверить все токены до изменения. Передать числа общим процедурам
 * отсечения, маскирования и копирования с перекрытием. */
FREResult edit_region(Frame &frame, FVM_Object &target, bool fill, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (fill ? argc != 2 : (argc < 3 || argc > 6))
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
    double box[4], point[2], origin[2] = {0,0};
    FREResult status = coordinates(frame,*args[fill ? 0 : 1],4,box);
    if (status != FRE_OK)
    {
        return status;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Result result;
    if (fill)
    {
        uint32_t color = 0;
        if (!fvm_avm2::exact_byte_integer(*args[1],false,color))
        {
            return FRE_TYPE_MISMATCH;
        }
        result = fvm_bitmap_fill_box(target,box,color,&work);
    }
    else
    {
        const bool mask = argc > 3 && args[3]->type != FVM_VALUE_NULL;
        if (!bitmap_argument(frame.owner,*args[0]) || (mask && !bitmap_argument(frame.owner,*args[3])) ||
            (argc == 6 && args[5]->type != FVM_VALUE_BOOLEAN))
        {
            return FRE_TYPE_MISMATCH;
        }
        status = coordinates(frame,*args[2],2,point);
        if (status == FRE_OK && argc > 4 && args[4]->type != FVM_VALUE_NULL)
        {
            status = coordinates(frame,*args[4],2,origin);
        }
        if (status != FRE_OK)
        {
            return status;
        }
        const FVM_BitmapState *source = live(*args[0]);
        const FVM_BitmapState *alpha = mask ? live(*args[3]) : 0;
        if (!source || (mask && !alpha))
        {
            return FRE_ILLEGAL_STATE;
        }
        result = fvm_bitmap_transfer(target,*source,alpha,box,point,origin,
            argc == 6 && args[5]->boolean,frame.available,&work);
    }
    if (result == FVM_OK && out)
    {
        *out = 0;
    }
    return fvm_fre_collections::result(result);
}


/* [GC:] EN: Read only rooted plain geometry and exact uint values. Clamp
 * merge weights before entering the shared nonallocating bitmap loop.
 * RU: Взять только закреплённые поля геометрии и точные uint. Ограничить
 * веса перед общим циклом обработки пикселей без выделения памяти. */
FREResult edit_channels(Frame &frame, FVM_Object &target, bool merge, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    if (argc != (merge ? 7U : 5U))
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
    if (!bitmap_argument(frame.owner,*args[0]))
    {
        return FRE_TYPE_MISMATCH;
    }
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
    unsigned values[4] = {0,0,0,0};
    for (uint32_t i = 3; i < argc; ++i)
    {
        uint32_t word = 0;
        if (!fvm_avm2::exact_byte_integer(*args[i],false,word))
        {
            return FRE_TYPE_MISMATCH;
        }
        values[i-3] = merge && word > 256U ? 256U : word;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Result result = fvm_bitmap_region_channels(target,region,values[0],values[1],
        merge ? values : 0,&work);
    if (result == FVM_OK && out)
    {
        *out = 0;
    }
    return fvm_fre_collections::result(result);
}
