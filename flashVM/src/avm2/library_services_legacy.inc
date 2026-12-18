/* Copyright (c) 2026 bhgv */

/* [GC:] EN: Share the standard constructor on the owner thread.
 * RU: Вызвать общий конструктор в потоке владельца. */
FVM_Result ServiceOperation::legacy_construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t minimum = id == NativeXmlNode ? 2 : id == NativeNetStream ? 1 : 0;
    const size_t maximum = id == NativeXmlDocument ? 1 : id == NativeXmlSocket ? 2 : minimum;
    if (count < minimum || count > maximum)
    {
        return raise_error(context, NativeArgumentError, "Invalid constructor arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *klass = legacy_class(context, id);
    if (!klass || !klass->constructable.callback)
    {
        return raise_error(context, NativeArgumentError, "Service cannot be constructed", 1112);
    }
    FVM_Object *instance = 0;
    const FVM_Result result = fvm_function_construct(context, klass, id == NativeXmlSocket ? 0 : count, args, &instance);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, instance);
    mark_legacy(*instance, id);
    if (id == NativeNetConnection)
    {
        initialize_net_encoding(*instance);
    }
    out = object(instance);
    if (id == NativeXmlSocket && count == 2 && args[0].type != FVM_VALUE_NULL)
    {
        FVM_Value ignored;
        return fvm_object_call(context, instance, "connect", 2, args, &ignored);
    }
    return FVM_OK;
}
