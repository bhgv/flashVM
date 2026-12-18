/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shape authored receiver storage before running its initializer.
 * RU: Подготовить хранилище авторского экземпляра до запуска конструктора.
 */


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result init_instance(FVM_AVM2Movie &movie, FVM_Object *receiver, size_t index, const FVM_Value &token,
                         FVM_ExecutionWorkScope &work)
{
    FVM_Object *data = 0, *storage = receiver;
    const Class &klass = movie.classes[index];
    const bool ordinary = ordinary_base(klass.base);
    const bool native_event = event_constructor(klass.base);
    if (klass.scope.empty())
    {
        return FVM_ERROR;
    }
    if (klass.base == NativeArray || native_event)
    {
        const int expected = native_event ? FVM_RESOURCE_PLAIN_OBJECT : FVM_RESOURCE_ARRAY;
        if (receiver->resource_kind != expected || receiver->resource || receiver->release_resource)
        {
            return FVM_ERROR;
        }
        const FVM_Result result = fvm_object_create(movie.owner, &storage);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (ordinary)
    {
        if (receiver->resource_kind != FVM_RESOURCE_PLAIN_OBJECT)
        {
            return FVM_ERROR;
        }
        receiver->resource_kind = FVM_RESOURCE_AVM2_INSTANCE;
    }
    else if (klass.base == NativeFont)
    {
        if (receiver->resource_kind != FVM_RESOURCE_AVM2_FONT)
        {
            return FVM_ERROR;
        }
    }
    else
    {
        if (state(receiver, data) != FVM_OK || data->properties.find(InstanceKey) != data->properties.end())
        {
            return FVM_ERROR;
        }
        const FVM_Result result = fvm_object_create(movie.owner, &storage);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_ObjectRootScope retained(movie.owner, storage);
    storage->resource_result = token;
    storage->resource_result_valid = true;
    const FVM_Result result = initialize_instance_lineage(movie, index, *storage, work);
    if (result != FVM_OK)
    {
        return result;
    }
    if (klass.base == NativeArray)
    {
        receiver->resource = storage;
    }
    else if (native_event)
    {
        receiver->resource_kind = klass.base == NativeEventDispatcher ?
            FVM_RESOURCE_AVM2_EVENT_DISPATCHER : FVM_RESOURCE_AVM2_LOAD_EVENT;
        receiver->resource_result = object(storage);
        receiver->resource_result_valid = true;
    }
    else if (data)
    {
        data->properties[InstanceKey] = object(storage);
    }
    return FVM_OK;
}
