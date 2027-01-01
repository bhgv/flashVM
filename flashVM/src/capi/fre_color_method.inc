/* Copyright (c) 2027 bhgv */
/* [GC:] EN: Concat snapshots both local operands before writing, so the
 * argument can alias the receiver. Check the installed native identity.
 * RU: Concat сохраняет оба операнда до записи, поэтому возможна передача
 * самого объекта. Сверить установленную встроенную функцию. */
FREResult color_method(Frame &frame, FVM_Object &object, const char *name,
                       uint32_t argc, FREObject argv[], FREObject *out)
{
    if (std::strcmp(name,"concat") != 0)
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_Object *base = fvm_fre::color_prototype(frame, object, name);
    if (!base || base->accessors.get_entry(name) || base->methods.find(name) == base->methods.end())
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_NativeEntry &method = base->methods.find(name)->second;
    if (method.root || method.userdata || method.collector_entry ||
        method.callback != fvm_color_transform_callback_from_id(1301U))
    {
        return FRE_NO_SUCH_NAME;
    }
    if (argc != 1)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *other = frame.find(argv[0]);
    if (!other || !fvm_fre::color_argument(frame.owner, *other))
    {
        return other ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    FVM_Result status = work.step(8);
    if (status == FVM_OK)
    {
        FVM_Value result;
        status = method.callback(frame.owner, &object, 1, other, &result, 0);
    }
    if (status == FVM_OK && out)
    {
        *out = 0;
    }
    return fvm_fre_collections::result(status);
}
