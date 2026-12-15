/* Copyright (c) 2026 bhgv
 * EN: Retain native local queues and mutexes in worker snapshots.
 * RU: Удерживать локальные очереди и мьютексы в снимках потоков.
 */


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
bool fvm_transfer_uses_local_resource(FVM_Context *context, FVM_Object *object)
{
    const Packet *packet = static_cast<const Packet *>(context->transfer_resources);
    if (!packet || !packet->worker_input)
    {
        return packet != NULL;
    }
    if (object->resource_kind == FVM_RESOURCE_MUTEX && object->resource)
    {
        return !fvm_mutex_remote_address(static_cast<FVM_Mutex *>(object->resource));
    }
    if (object->resource_kind != FVM_RESOURCE_CHANNEL || !object->resource)
    {
        return false;
    }
    FVM_Channel *channel = static_cast<FVM_Channel *>(object->resource);
    int stream = 0;
    return !fvm_channel_remote_address(channel) &&
        fvm_channel_is_stream(channel, &stream) == FVM_OK && !stream;
}


/* [GC:] EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_input_write(FVM_Context *context, const FVM_Value *value, unsigned char **bytes,
    size_t *size, const FVM_GraphSlotReader *reader, void **holds, bool use_session, const fvm_avm2::WorkerGraphCapture *arrays)
{
    Packet *packet = new (std::nothrow) Packet;
    if (!packet)
    {
        return FVM_OUT_OF_MEMORY;
    }
    packet->worker_input = true;
    packet->use_session = use_session;
    FVM_Result result;
    {
        ResourceScope scope(context, packet);
        result = reader ? fvm_serialize_graph_slots(context, value, bytes, size, reader) :
            fvm_local_snapshot(context, value, bytes, size, false, arrays);
    }
    if (result != FVM_OK || (packet->resources.empty() && packet->refs.empty()))
    {
        delete packet;
        packet = NULL;
    }
    *holds = packet;
    return result;
}


/* [GC:] EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_input_read(FVM_Context *context, const unsigned char *bytes,
    size_t size, void *holds, FVM_Value *out, const fvm_avm2::WorkerGraphRestore *arrays)
{
    ResourceScope scope(context, static_cast<Packet *>(holds));
    return arrays ? fvm_deserialize_graph_slots(context, bytes, size, out, arrays) :
        fvm_value_deserialize(context, bytes, size, out);
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
void fvm_worker_input_free(void *holds)
{
    delete static_cast<Packet *>(holds);
}


/* [GC:] EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_transfer_capture_worker_ref(FVM_Context *context, FVM_Object *ref, unsigned long *token)
{
    Packet *packet = static_cast<Packet *>(context->transfer_resources);
    if (!packet || !packet->worker_input)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = ref;
    if (!fvm_is_variable_ref(&value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_WorkerValue *record = 0;
    const FVM_Result result = fvm_worker_value_write(context, &value, &record, packet->use_session);
    if (result != FVM_OK)
    {
        return result;
    }
    try
    {
        packet->refs.push_back(record);
    }
    catch (const std::bad_alloc &)
    {
        fvm_worker_value_free(record);
        return FVM_OUT_OF_MEMORY;
    }
    *token = static_cast<unsigned long>(packet->refs.size() - 1);
    return FVM_OK;
}


/* [GC:] EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_transfer_restore_worker_ref(FVM_Context *context, unsigned long token, FVM_Object **out)
{
    const Packet *packet = static_cast<const Packet *>(context->transfer_resources);
    if (!packet || !packet->worker_input || token >= packet->refs.size())
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value value;
    const FVM_Result result = fvm_worker_value_read(context, packet->refs[token], &value);
    if (result == FVM_OK && fvm_is_variable_ref(&value))
    {
        *out = value.object;
        return FVM_OK;
    }
    return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
}
