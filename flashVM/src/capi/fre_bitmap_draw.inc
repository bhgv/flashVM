/* Copyright (c) 2027 bhgv
 * [GC:] EN: Snapshot typed FRE arguments for AVM2 bitmap compositing.
 * RU: Снять типизированные аргументы FRE для смешивания растров AVM2.
 */


/* EN: Match the numeric limits of the public drawing path without coercion.
 * RU: Проверить числовые пределы общего пути рисования без преобразований. */
bool draw_range(const double *tuple, unsigned count, double limit)
{
    for (unsigned i = 0; i < count; ++i)
    {
        if (!(tuple[i] >= -limit && tuple[i] <= limit))
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Validate native field layouts and copy values on the owner
 * thread. Missing options preserve the caller's initialized defaults.
 * RU: В потоке владельца проверить поля и скопировать значения. При
 * отсутствии параметров сохранить исходные значения вызывающей стороны. */
FREResult draw_fields(Frame &frame, const FVM_Value **args, double *matrix, double *color, double *clip)
{
    if (args[1])
    {
        if (!matrix_argument(frame.owner,*args[1]))
        {
            return FRE_TYPE_MISMATCH;
        }
        const FREResult checked = matrix_fields(*args[1]->object,0);
        if (checked != FRE_OK)
        {
            return checked;
        }
        for (unsigned i = 0; i < MatrixSlots; ++i)
        {
            matrix[i] = args[1]->object->indexed.get(i)->number;
        }
    }
    if (args[2])
    {
        if (!color_argument(frame.owner,*args[2]) ||
            !fvm_color_transform_values(frame.owner,args[2]->object,color))
        {
            return FRE_TYPE_MISMATCH;
        }
        const char *const fields[] = {"redMultiplier","greenMultiplier","blueMultiplier","alphaMultiplier",
            "redOffset","greenOffset","blueOffset","alphaOffset"};
        for (unsigned i = 0; i < 8; ++i)
        {
            if (!color_prototype(frame,*args[2]->object,fields[i]))
            {
                return FRE_ILLEGAL_STATE;
            }
        }
    }
    if (args[4])
    {
        const FREResult checked = coordinates(frame,*args[4],4,clip);
        if (checked != FRE_OK)
        {
            return checked;
        }
    }
    return draw_range(matrix,6,1000000) && draw_range(color,8,65536) &&
        draw_range(clip,4,2000000) ? FRE_OK : FRE_INVALID_ARGUMENT;
}


/* [GC:] EN: Accept only a live bitmap source and typed options. Reserve
 * the destination snapshot and charge its pixels before any publication.
 * RU: Принимать только живой растр и типизированные параметры. Учесть
 * память снимка назначения и работу до публикации пикселей. */
FREResult draw_image(Frame &frame, FVM_Object &target, const FVM_BitmapState &bitmap,
    uint32_t argc, FREObject argv[], FREObject *out)
{
    if (argc < 1 || argc > 6)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *args[6] = {};
    for (unsigned i = 0; i < argc; ++i)
    {
        const FVM_Value *entry = frame.find(argv[i]);
        if (!entry)
        {
            return FRE_INVALID_OBJECT;
        }
        if (entry->metatable)
        {
            return FRE_TYPE_MISMATCH;
        }
        args[i] = entry->type == FVM_VALUE_NULL ? 0 : entry;
    }
    if (!args[0] || !bitmap_argument(frame.owner,*args[0]) ||
        (args[3] && args[3]->type != FVM_VALUE_STRING) ||
        (argc == 6 && (!args[5] || args[5]->type != FVM_VALUE_BOOLEAN)))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (!live(*args[0]))
    {
        return FRE_ILLEGAL_STATE;
    }
    double matrix[] = {1,0,0,1,0,0};
    double color[] = {1,1,1,1,0,0,0,0};
    double clip[] = {0,0,static_cast<double>(bitmap.width),static_cast<double>(bitmap.height)};
    const FREResult checked = draw_fields(frame,args,matrix,color,clip);
    if (checked != FRE_OK)
    {
        return checked;
    }
    if (bitmap.pixels.size() > frame.available)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step(bitmap.width*bitmap.height) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Result result = fvm_bitmap_draw_values(target,*args[0]->object,matrix,color,
        args[3],clip,args[5] && args[5]->boolean);
    if (result == FVM_OK && out)
    {
        *out = 0;
    }
    return result == FVM_INVALID_ARGUMENT ? FRE_INVALID_ARGUMENT : fvm_fre_collections::result(result);
}
