/* Copyright (c) 2027 bhgv
 * [GC:] EN: Apply a callback-local ColorTransform to a bitmap region.
 * RU: Применить локальный ColorTransform к области растра из FRE.
 */


/* [GC:] EN: Resolve both tokens before painting. Use the same private color
 * state, pixel math and publication as AVM2. Never evaluate guest getters.
 * RU: Проверить оба токена до изменения. Использовать закрытое состояние,
 * расчёт пикселей и публикацию AVM2 без вызовов геттеров гостя. */
FREResult transform_image(Frame &frame, FVM_Object &target, uint32_t argc,
                          FREObject argv[], FREObject *out)
{
    if (argc != 2)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *rect = frame.find(argv[0]);
    const FVM_Value *color = frame.find(argv[1]);
    if (!rect || !color)
    {
        return FRE_INVALID_OBJECT;
    }
    if (!color_argument(frame.owner, *color))
    {
        return FRE_TYPE_MISMATCH;
    }
    double bounds[4];
    const FREResult checked = coordinates(frame, *rect, 4, bounds);
    if (checked != FRE_OK)
    {
        return checked;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    FVM_Result status = work.step();
    if (status == FVM_OK)
    {
        status = fvm_avm2::transform_color_region(work, target, bounds, *color->object);
    }
    if (status == FVM_OK && out)
    {
        *out = 0;
    }
    return fvm_fre_collections::result(status);
}
