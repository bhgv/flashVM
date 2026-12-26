/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise approved binary file loading through the owner-thread C ABI.
 * RU: Проверить чтение разрешённого бинарного файла через C ABI потока-владельца.
 */


/* EN: Retain the one fixture receiver and serials across asynchronous delivery.
 * RU: Удержать единственного получателя и serial асинхронной доставки. */
struct FileLoadHost
{
    FVM_Object *receiver;    /* Pinned by the browse callback. / Закреплён обработчиком browse. */
    unsigned long serial[3]; /* Browse, load and retry. / Выбор, загрузка и повтор. */
    unsigned int count;      /* Accepted requests. / Принятые запросы. */
    bool cancelled;          /* Retry was cancelled. / Повтор отменён. */


    /* EN: Initialize an empty host session. / RU: Инициализировать пустой сеанс. */
    FileLoadHost() : receiver(0), count(0), cancelled(false) {}
};


/* [GC:] EN: Accept only a browse and two opaque-token LOAD requests; reject synchronous delivery.
 * RU: Принять выбор и два LOAD по непрозрачной метке; проверить запрет синхронной доставки. */
FVM_Result file_load_request(FVM_Context *context, FVM_Object *receiver, const FVM_AVM1FileRequest *request, void *data)
{
    FileLoadHost &host = *static_cast<FileLoadHost *>(data);
    if (request->operation == FVM_AVM1_FILE_CANCEL)
    {
        host.cancelled = host.count == 3 && host.receiver == receiver && host.serial[2] == request->serial;
        return host.cancelled ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (!request->serial || host.count >= 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!host.count)
    {
        if (request->operation != FVM_AVM1_FILE_BROWSE || request->selection ||
            fvm_gc_pin(context, receiver) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        host.receiver = receiver;
    }
    else if (request->operation != FVM_AVM1_FILE_LOAD || receiver != host.receiver ||
        request->selection != 87 || *request->url || *request->name ||
        fvm_avm2_file_load_complete(context, receiver, request->serial, 0, 0) != FVM_INVALID_ARGUMENT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    host.serial[host.count++] = request->serial;
    return FVM_OK;
}


/* [GC:] EN: Deliver valid and invalid completion sequences outside the request callback.
 * RU: Передать допустимую и неверную последовательности завершения вне callback. */
FVM_Result deliver_file_load(FVM_Context *context, const FileLoadHost &host)
{
    if (host.count != 2)
    {
        return FVM_ERROR;
    }
    const unsigned long serial = host.serial[1];
    const unsigned char bytes[] = {65, 0, 66, 255};
    const FVM_AVM1FileUpdate opened = {FVM_AVM1_FILE_OPENED, 0, 0, 0, 0, 0, 0};
    const FVM_AVM1FileUpdate bad = {FVM_AVM1_FILE_PROGRESS, 0, 0, 0, 2, 5, 0};
    const FVM_AVM1FileUpdate progress = {FVM_AVM1_FILE_PROGRESS, 0, 0, 0, 2, 4, 0};
    const FVM_AVM1FileUpdate legacy = {FVM_AVM1_FILE_COMPLETED, 0, 0, 0, 4, 4, 0};
    if (fvm_avm1_file_update(context, host.receiver, serial, &opened) != FVM_OK ||
        fvm_avm1_file_update(context, host.receiver, serial, &bad) != FVM_INVALID_ARGUMENT ||
        fvm_avm1_file_update(context, host.receiver, serial, &progress) != FVM_OK ||
        fvm_avm1_file_update(context, host.receiver, serial, &legacy) != FVM_INVALID_ARGUMENT ||
        fvm_avm2_file_load_complete(context, host.receiver, serial, bytes, 3) != FVM_INVALID_ARGUMENT ||
        fvm_avm2_file_load_complete(context, host.receiver, serial, 0, sizeof(bytes)) != FVM_INVALID_ARGUMENT ||
        fvm_avm2_file_load_complete(context, host.receiver, serial, bytes, sizeof(bytes)) != FVM_OK ||
        fvm_avm2_file_load_complete(context, host.receiver, serial, bytes, sizeof(bytes)) != FVM_NOT_FOUND)
    {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* [GC:] EN: Run a real SWF with and without the optional host capacity, compare trace and native stats.
 * RU: Выполнить SWF с возможностью хоста и без неё, сравнить trace и статистику JIT. */
bool verify_file_load(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
                      const std::vector<std::string> &expected, bool enabled)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FileLoadHost host;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = enabled ? fvm_avm1_set_file_host_ex(context, file_load_request, &host, FVM_AVM1_FILE_CAP_LOAD) :
            fvm_avm1_set_file_host(context, file_load_request, &host);
    }
    Trace output;
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    const FVM_AVM1FileSelection selection = {87, "sample.bin", ".bin", 0, 4, 0, 0, 0};
    if (result == FVM_OK)
    {
        result = host.count == 1 ?
            fvm_avm1_file_select(context, host.receiver, host.serial[0], &selection) : FVM_ERROR;
    }
    if (result == FVM_OK && enabled)
    {
        result = deliver_file_load(context, host);
        if (result == FVM_OK)
        {
            result = fvm_gc_collect(context, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_movieclip_advance(context, output.root, 1);
        }
        if (result == FVM_OK && (host.count != 3 || !host.cancelled ||
            fvm_avm2_file_load_complete(context, host.receiver, host.serial[2], 0, 0) != FVM_NOT_FOUND))
        {
            result = FVM_ERROR;
        }
    }
    const char *const legacy[] = {"members true true true true", "before data 2037", "before load 2037", "browse true",
        "selected sample.bin 4", "unavailable 2038"};
    const std::vector<std::string> old_trace(legacy, legacy + sizeof(legacy) / sizeof(*legacy));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && output.lines == (enabled ? expected : old_trace) &&
        (enabled || host.count == 1) && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  stats.interpreter_entries && !stats.native_entries);
    if (passed)
    {
        std::printf("AVM2 file load mode %d on %s, %lu native entries (host enabled=%d)\n", mode,
            fvm_jit_backend_name(), stats.native_entries, enabled);
    }
    else
    {
        std::fprintf(stderr, "File load mode %d status %d, requests %u, enabled %d\n",
            mode, result, host.count, enabled);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    if (host.receiver)
    {
        fvm_gc_unpin(context, host.receiver);
    }
    fvm_context_destroy(context);
    return passed;
}
