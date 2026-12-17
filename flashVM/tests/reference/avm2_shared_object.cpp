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
    unsigned int encoding; /* Expected format of saved SOL bodies. */

    /* EN: Start an empty store and check its writes against mode.
     * RU: Создать пустое хранилище, проверяющее формат mode при записи. */
    explicit Store(unsigned int mode) : reads(0), writes(0), removes(0), encoding(mode) {}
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
        if (request->reserve != (store.writes <= 2 ? 256U : 0U) || request->size < 22)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (store.writes == 1)
        {
            return FVM_ERROR;
        }
        const unsigned char *data = static_cast<const unsigned char *>(request->bytes);
        const size_t format = 18U + data[16] * 256U + data[17];
        if (std::memcmp(data + 6, "TCSO", 4) != 0 || format > request->size - 4U ||
            data[format] || data[format + 1U] || data[format + 2U] || data[format + 3U] != store.encoding)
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
        "same true true", "client true true true true true", "inserted true 7 0 false", "deleted false false true", "retry 2130 true"
    };
    const char *const read[] = {
        "same true true", "client true true true true true", "restored 3 saved 2 9 7 true false false true", "xml <legacy />",
        "usage Error 2014", "delete Error 2014", "usage Error 2014", "delete Error 2014",
        "usage TypeError 2007", "delete TypeError 2007", "retained true 2", "cleared false 0"
    };
    Store store(0);
    return play(runtime, mode, swf, store, write, sizeof(write) / sizeof(*write)) &&
        store.reads == 1 && store.writes == 3 && !store.removes && !store.bytes.empty() &&
        play(runtime, mode, swf, store, read, sizeof(read) / sizeof(*read)) &&
        store.reads == 2 && store.writes == 3 && store.removes == 1 && store.bytes.empty();
}


/* EN: Start from an independently specified SOL with nested cycles and cross-field references.
 * RU: Начать с независимо заданного SOL с циклами и ссылками между полями. */
bool verify_amf3(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf)
{
    const unsigned char seed[] = {
        0x00, 0xbf, 0, 0, 0, 0x48, 'T', 'C', 'S', 'O', 0, 4, 0, 0, 0, 0,
        0, 12, 'p', 'l', 'a', 'y', 'e', 'r', '9', '-', 'a', 'm', 'f', '3', 0, 0, 0, 3,
        0x03, 'a', 0x0a, 0x0b, 0x01,                /* First dynamic Object with empty alias. */
        0x03, 'b', 0x0c, 0x05, 0xff, 0x00,          /* ByteArray at object reference index 1. */
        0x09, 'p', 'e', 'e', 'r', 0x0a, 0x00,        /* Object at reference index 0. */
        0x0b, 'l', 'a', 'b', 'e', 'l', 0x06, 0x04,   /* String key "peer" reused as a value. */
        0x01, 0x00,                                  /* End the Object, then the SOL field. */
        0x0b, 'a', 'l', 'i', 'a', 's', 0x0a, 0, 0,  /* Refer to the same Object in another field. */
        0x07, 'b', 'i', 'n', 0x0c, 0x02, 0           /* Refer to the same ByteArray. */
    };
    const char *const write[] = {
        "default 3 3", "graph true true true peer 255 0 true", "AMF0 0 0",
        "independent 0 true 3", "errors 2008 2008 2134 3", "retry 2130 true"
    };
    const char *const read[] = {
        "default 3 3", "graph true true true peer 255 0 true", "writeback 2", "cleared false 0"
    };
    Store store(3);
    store.bytes.assign(seed, seed + sizeof(seed));
    return play(runtime, mode, swf, store, write, sizeof(write) / sizeof(*write)) &&
        store.reads == 1 && store.writes == 3 && !store.removes && store.bytes.size() > sizeof(seed) &&
        play(runtime, mode, swf, store, read, sizeof(read) / sizeof(*read)) &&
        store.reads == 2 && store.writes == 3 && store.removes == 1 && store.bytes.empty();
}
}


/* EN/RU: Run each engine with an independent store. / Запустить каждый движок со своим хранилищем. */
int main(int argc, char **argv)
{
    const bool amf3 = argc == 3 && std::strcmp(argv[1], "--amf3") == 0;
    if (argc != 2 && !amf3)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[argc - 1], std::ios::binary);
    Bytes swf;
    swf.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (swf.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreter = amf3 ? verify_amf3(runtime, FVM_EXECUTION_INTERPRETER, swf) :
        verify(runtime, FVM_EXECUTION_INTERPRETER, swf);
    const bool native = amf3 ? verify_amf3(runtime, FVM_EXECUTION_JIT, swf) : verify(runtime, FVM_EXECUTION_JIT, swf);
    fvm_runtime_destroy(runtime);
    return interpreter && native ? EXIT_SUCCESS : EXIT_FAILURE;
}
