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
    size_t *size, const FVM_GraphSlotReader *reader, void **holds)
{
    Packet *packet = new (std::nothrow) Packet;
    if (!packet)
    {
        return FVM_OUT_OF_MEMORY;
    }
    packet->worker_input = true;
    FVM_Result result;
    {
        ResourceScope scope(context, packet);
        result = reader ? fvm_serialize_graph_slots(context, value, bytes, size, reader) :
            fvm_local_snapshot(context, value, bytes, size, false);
    }
    if (result != FVM_OK || packet->resources.empty())
    {
        delete packet;
        packet = NULL;
    }
    *holds = packet;
    return result;
}


/* [GC:] EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_input_read(FVM_Context *context, const unsigned char *bytes,
    size_t size, void *holds, FVM_Value *out)
{
    ResourceScope scope(context, static_cast<Packet *>(holds));
    return fvm_value_deserialize(context, bytes, size, out);
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
void fvm_worker_input_free(void *holds)
{
    delete static_cast<Packet *>(holds);
}
