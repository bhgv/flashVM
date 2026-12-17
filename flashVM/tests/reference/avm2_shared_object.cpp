/* Copyright (c) 2026 bhgv
 * EN: Run a typed SharedObject movie with a checked host store that survives VM destruction.
 * RU: Запустить фильм с SharedObject и хранилищем хоста, переживающим уничтожение ВМ.
 */
#include "../avm2_fixture.hpp"
#include "flashvm/avm1_shared_object.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Track complete snapshots and the operations issued for one storage identity.
 * RU: Хранить полные снимки и операции для одного ключа хранилища. */
struct Store
{
    std::string key;      /* Counted host namespace of the first request. */
    Bytes bytes;          /* Committed SOL bytes. */
    unsigned int reads;   /* Reads across independently created contexts. */
    unsigned int writes;  /* Write attempts, including the first rejected flush. */
    unsigned int removes; /* Successful clear operations. */

    /* EN/RU: Start empty. / Начать с пустого хранилища. */
    Store() : reads(0), writes(0), removes(0) {}
};


/* EN: Reject the first flush, then accept exact writes, reads and deletes for the same key.
 * RU: Отклонить первое сохранение, затем принимать запись, чтение и удаление по одному ключу. */
FVM_Result storage(const FVM_AVM1SharedObjectRequest *request, void *userdata)
{
    Store &store = *static_cast<Store *>(userdata);
    const std::string key(request->key, request->key_size);
    if (store.key.empty())
    {
        store.key = key;
    }
    if (store.key != key)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (request->operation == FVM_AVM1_SHARED_READ)
    {
        ++store.reads;
        return store.bytes.empty() ? FVM_NOT_FOUND :
            request->receive(&store.bytes[0], store.bytes.size(), request->receive_userdata);
    }
    if (request->operation == FVM_AVM1_SHARED_WRITE)
    {
        ++store.writes;
        if (request->reserve != (store.writes <= 2 ? 256U : 0U) || request->size < 16)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (store.writes == 1)
        {
            return FVM_ERROR;
        }
        const unsigned char *data = static_cast<const unsigned char *>(request->bytes);
        if (std::memcmp(data + 6, "TCSO", 4) != 0)
        {
            return FVM_INVALID_ARGUMENT;
        }
        store.bytes.assign(data, data + request->size);
        return FVM_OK;
    }
    if (request->operation == FVM_AVM1_SHARED_REMOVE)
    {
        ++store.removes;
        store.bytes.clear();
        return FVM_OK;
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Play one fixture in a fresh context and check its trace and selected execution mode.
 * RU: Исполнить фильм в новом сеансе и проверить трассу и выбранный режим. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf, Store &store,
    const char *const *expected, size_t count)
{
    FVM_Context *context = 0;
    FVM_Result result = fvm_context_create(runtime, &context);
    if (result != FVM_OK)
    {
        return false;
    }
    result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_shared_object_storage(context, storage, &store);
    }
    Trace output;
    if (result == FVM_OK)
    {
        result = first_frame(swf, output, context);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK &&
        output.lines == std::vector<std::string>(expected, expected + count) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  stats.interpreter_entries && !stats.native_entries);
    fvm_context_destroy(context);
    if (!passed)
    {
        std::fprintf(stderr, "SharedObject mode %d: status %d, reads %u, writes %u, removes %u\n",
            mode, result, store.reads, store.writes, store.removes);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    return passed;
}


/* EN: Verify retry, automatic writeback, reload and removal in two separate VM contexts.
 * RU: Проверить повтор, автосохранение, загрузку и удаление в двух сеансах ВМ. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf)
{
    const char *const write[] = {
        "same true true", "inserted true 7 0 false", "deleted false false true", "retry 2130 true"
    };
    const char *const read[] = {
        "same true true", "restored saved 2 9 7 true false false true", "cleared false 0"
    };
    Store store;
    return play(runtime, mode, swf, store, write, sizeof(write) / sizeof(*write)) &&
        store.reads == 1 && store.writes == 3 && !store.removes && !store.bytes.empty() &&
        play(runtime, mode, swf, store, read, sizeof(read) / sizeof(*read)) &&
        store.reads == 2 && store.writes == 3 && store.removes == 1 && store.bytes.empty();
}
}


/* EN/RU: Run each engine with an independent store. / Запустить каждый движок со своим хранилищем. */
int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    Bytes swf;
    swf.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (swf.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreter = verify(runtime, FVM_EXECUTION_INTERPRETER, swf);
    const bool native = verify(runtime, FVM_EXECUTION_JIT, swf);
    fvm_runtime_destroy(runtime);
    return interpreter && native ? EXIT_SUCCESS : EXIT_FAILURE;
}
