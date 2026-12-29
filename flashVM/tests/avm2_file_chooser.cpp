/* Copyright (c) 2026 bhgv
 * [GC:] EN: FileReference chooses an opaque token across late Player versions.
 * RU: Выбор непрозрачного идентификатора FileReference в поздних версиях Player.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: Assemble a single guest browse request without a host path.
 * RU: Собрать гостевой запрос выбора без пути на хосте. */
Bytes chooser(unsigned char version)
{
    const unsigned char prefix[] = {16,0,46,0,0,0,0,4};
    Bytes abc(prefix, prefix + sizeof(prefix));
    string(abc, "flash.net");
    string(abc, "FileReference");
    string(abc, "browse");
    const unsigned char pool[] = {3,0x16,0,0x16,1,0,3,7,2,2,7,1,3,1,0,0,0,0,0,0,1,0,0,1};
    abc.insert(abc.end(), pool, pool + sizeof(pool));
    const unsigned char code[] = {0xd0,0x30,0x60,1,0x42,0,0x4f,2,0,0x47};
    body(abc, 0, 1, 1, 0, 1, code, sizeof(code));
    return movie(abc, 0, false, version);
}


/* [GC:] EN: Host retains one pending request. RU: Хост хранит один запрос. */
struct Request
{
    FVM_Object *receiver; /* Pinned chooser / Закреплённый объект. */
    unsigned long serial; /* Request identity / Номер запроса. */
};


/* [GC:] EN: Reject inline completion and pin for later delivery.
 * RU: Проверить запрет немедленного ответа и удержать для отложенной доставки. */
FVM_Result browse(FVM_Context *context, FVM_Object *receiver, const FVM_AVM1FileRequest *request, void *userdata)
{
    Request &host = *static_cast<Request *>(userdata);
    const FVM_AVM1FileUpdate cancel = {FVM_AVM1_FILE_CANCELLED, 0, 0, 0, 0, 0, 0};
    if (host.receiver || request->operation != FVM_AVM1_FILE_BROWSE || !request->serial ||
        request->selection || fvm_avm1_file_update(context, receiver, request->serial, &cancel) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    host.serial = request->serial;
    host.receiver = receiver;
    return fvm_gc_pin(context, receiver);
}


/* [GC:] EN: A cancelled, replaced or completed chooser cannot be revived.
 * RU: Отменённый, заменённый или завершённый выбор нельзя возобновить. */
bool verify(FVM_Runtime *runtime, unsigned char version, FVM_ExecutionMode mode, unsigned int outcome)
{
    Request host = {0, 0};
    FVM_Context *context = 0;
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const Bytes film = chooser(version);
    const FVM_AVM1FileUpdate cancel = {FVM_AVM1_FILE_CANCELLED, 0, 0, 0, 0, 0, 0};
    const FVM_AVM1FileUpdate invalid = {FVM_AVM1_FILE_SELECTED, 71, "folder/test.txt", ".txt", 0, 1, 0};
    const FVM_AVM1FileUpdate select = {FVM_AVM1_FILE_SELECTED, 71, "test.txt", ".txt", 0, 1, 0};
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_avm1_set_file_host(context, browse, &host) == FVM_OK && first_frame(film, output, context) == FVM_OK &&
        host.receiver && host.serial && fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_avm1_file_update(context, host.receiver, host.serial, &invalid) == FVM_INVALID_ARGUMENT &&
        fvm_avm1_file_update(context, host.receiver, host.serial + 1, &cancel) == FVM_NOT_FOUND;
    if (ok)
    {
        ok = outcome == 2 ? fvm_avm1_set_file_host(context, 0, 0) == FVM_OK :
            fvm_avm1_file_update(context, host.receiver, host.serial, outcome ? &cancel : &select) == FVM_OK;
    }
    if (ok)
    {
        ok = fvm_avm1_file_update(context, host.receiver, host.serial, &select) == FVM_NOT_FOUND &&
            fvm_gc_unpin(context, host.receiver) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    }
    if (!ok)
    {
        std::fprintf(stderr, "SWF%u mode=%d outcome=%u serial=%lu\n", unsigned(version), mode, outcome, host.serial);
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Test the last five releases and their predecessor in both engines.
 * RU: Проверить пять последних версий и предыдущую в обоих движках. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = true;
    for (unsigned char version = 38; version <= 43 && ok; ++version)
    {
        for (unsigned int i = 0; i < 3 && ok; ++i)
        {
            ok = verify(runtime, version, FVM_EXECUTION_INTERPRETER, i) &&
                verify(runtime, version, FVM_EXECUTION_JIT, i);
        }
    }
    fvm_runtime_destroy(runtime);
    std::printf("FileReference SWF38-43 %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
