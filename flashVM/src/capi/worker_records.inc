/* Copyright (c) 2026 bhgv
 * EN: Carry each local AS worker input or result through one Styx enrollment.
 * RU: Передавать вход или результат локального потока AS через свой fid Styx.
 */

static const unsigned long worker_graph_tag = 1; /* UniBus FlashVM graph snapshot tag. */


/* EN: Own one pending record enrollment and the context-local native capabilities
 * permitted by snapshot serialization in this process.
 * RU: Владеть одним подключением записи и локальными нативными ресурсами,
 * допустимыми в снимке внутри этого процесса. */
struct FVM_WorkerRecord
{
    Packet capabilities;               /* Retained handles for pointer-free resource IDs. */
    const FVM_WorkerRecordCodec *codec; /* Static session exchange callbacks. */
    void *enrollment;                   /* Owned fid, consumed on record destruction. */
    bool graph;                         /* Use local graph restore for resource IDs. */


    /* EN: Prepare empty storage for a record using transport.
     * RU: Подготовить пустое хранилище для записи через transport. */
    explicit FVM_WorkerRecord(const FVM_WorkerRecordCodec *transport)
        : codec(transport), enrollment(0), graph(false)
    {
    }


    /* EN: Retire the pending fid before releasing the capability records.
     * RU: Закрыть fid до освобождения записей удерживаемых ресурсов. */
    ~FVM_WorkerRecord()
    {
        codec->release(enrollment);
    }
};


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_record_write(FVM_Context *context, const FVM_Value *value, FVM_WorkerRecord **out)
{
    if (!context || !value || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_WorkerRecordCodec *codec = context->async_setup.record_codec;
    if (!codec)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_WorkerRecord *record = new (std::nothrow) FVM_WorkerRecord(codec);
    if (!record)
    {
        return FVM_OUT_OF_MEMORY;
    }
    unsigned char *graph = 0;
    size_t graph_size = 0;
    FVM_Result result;
    {
        ResourceScope scope(context, &record->capabilities);
        result = fvm_value_serialize(context, value, &graph, &graph_size);
    }
    if (result == FVM_OK || result == FVM_UNSUPPORTED)
    {
        record->graph = result == FVM_OK;
        result = codec->publish(context, value, record->graph ? graph : NULL,
            record->graph ? graph_size : 0, &record->enrollment);
    }
    fvm_serialized_free(graph);
    if (result == FVM_OK)
    {
        *out = record;
    }
    else
    {
        delete record;
    }
    return result;
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_record_read(FVM_Context *context, const FVM_WorkerRecord *record, FVM_Value *out)
{
    if (!context || !record || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *wire = 0;
    size_t size = 0;
    FVM_Result status = record->codec->take(context, record->enrollment, &wire, &size);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_SUnified view;
    if (!record->graph)
    {
        status = record->codec->decode(context, wire, size, out);
    }
    else if (fvm_sunified_read(wire, size, FVM_SRECORD_BODY_MAX, &view) != FVM_S_OK ||
        view.size != size || view.tag != worker_graph_tag)
    {
        status = FVM_INVALID_ARGUMENT;
    }
    else
    {
        ResourceScope scope(context, const_cast<Packet *>(&record->capabilities));
        status = fvm_value_deserialize(context, view.body, view.body_size, out);
    }
    std::free(wire);
    return status;
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
void fvm_worker_record_free(FVM_WorkerRecord *record)
{
    delete record;
}
