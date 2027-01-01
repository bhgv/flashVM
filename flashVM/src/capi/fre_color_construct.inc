/* Copyright (c) 2027 bhgv
 * [GC:] EN: Create trusted native ColorTransform objects in FRE callbacks.
 * RU: Создать встроенный объект ColorTransform в вызове расширения FRE.
 */


/* [GC:] EN: Validate all supplied numbers and the installed constructor.
 * Allocate and root the identity and private channels before publication.
 * RU: Проверить числа и установленный конструктор. До публикации создать
 * и удержать объект с его закрытым состоянием каналов. */
FREResult construct_color(Frame &frame, FVM_ExecutionWorkScope &work, uint32_t argc,
                          FREObject argv[], FREObject *out)
{
    double values[8] = {1,1,1,1,0,0,0,0};
    if (argc > 8)
    {
        return FRE_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *argument = frame.find(argv[i]);
        if (!argument || !fvm_fre::coordinate_value(*argument) || argument->metatable)
        {
            return argument ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
        values[i] = argument->number;
    }
    FVM_Object *klass = fvm_fre::geometry_class(frame, "flash.geom.ColorTransform",
        FVM_RESOURCE_COLOR_TRANSFORM_CLASS, 1300U);
    if (!klass)
    {
        return FRE_ILLEGAL_STATE;
    }
    const size_t data = 9U * sizeof(FVM_Value);
    if (frame.available < data + 2U * sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Value value;
    FVM_Result status = work.step(9);
    if (status == FVM_OK)
    {
        status = fvm_color_transform_create(frame.owner, klass, values, &value);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, value.object);
    const FREResult result = frame.store(value, out, true);
    if (result == FRE_OK)
    {
        frame.available -= data;
    }
    return result;
}
