/* Copyright (c) 2026 bhgv
 * EN: Carry worker arguments and results in detached UniBus records with in-process capability holds.
 * RU: Передавать аргументы и результаты потоков в отдельных S-записях UniBus с удержанием ресурсов процесса.
 */

static const unsigned long worker_graph_tag = 1; /* UniBus FlashVM value tag, matching the Styx adapter. */


/* EN: Own one S-record and the native handles referenced by its graph.
 * RU: Владеть одной S-записью и нативными ресурсами её графа. */
struct FVM_WorkerRecord
{
    Packet capabilities; /* Existing retained native handles, with no queue target. */
    unsigned char *wire; /* Owned immutable record after publication. */
    size_t size;         /* Exact extent of wire, including length and checksum. */

    /* EN: Prepare empty storage. / RU: Подготовить пустое хранилище. */
    FVM_WorkerRecord() : wire(0), size(0)
    {
    }

    /* EN: Retire the bytes before releasing native handles.
     * RU: Освободить байты перед освобождением нативных ресурсов. */
    ~FVM_WorkerRecord()
    {
        std::free(wire);
    }
};


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
FVM_Result fvm_worker_record_write(FVM_Context *context, const FVM_Value *value, FVM_WorkerRecord **out)
{
    if (!context || !value || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_WorkerRecord *record = new (std::nothrow) FVM_WorkerRecord;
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
    if (result == FVM_OK)
    {
        if (fvm_sunified_write(worker_graph_tag, graph, graph_size, 0, 0, &record->size) != FVM_S_OK)
        {
            result = FVM_UNSUPPORTED;
        }
        else
        {
            record->wire = static_cast<unsigned char *>(std::malloc(record->size));
            if (!record->wire)
            {
                result = FVM_OUT_OF_MEMORY;
            }
            else if (fvm_sunified_write(worker_graph_tag, graph, graph_size, record->wire, record->size,
                &record->size) != FVM_S_OK)
            {
                result = FVM_ERROR;
            }
        }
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
    FVM_SUnified view;
    if (!context || !record || !out ||
        fvm_sunified_read(record->wire, record->size, record->size, &view) != FVM_S_OK ||
        view.size != record->size || view.tag != worker_graph_tag)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ResourceScope scope(context, const_cast<Packet *>(&record->capabilities));
    return fvm_value_deserialize(context, view.body, view.body_size, out);
}


/* EN/RU: See transfer_resource.hpp. / См. transfer_resource.hpp. */
void fvm_worker_record_free(FVM_WorkerRecord *record)
{
    delete record;
}
