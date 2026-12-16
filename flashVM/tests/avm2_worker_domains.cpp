/* Copyright (c) 2026 bhgv
 * EN: Run a copied worker graph across exact plans loaded from separate SWFs.
 * RU: Запустить скопированный граф задачи между точными планами из отдельных SWF.
 */
#include "avm2_fixture.hpp"
#include "../ports/thread_port.h"
#include "../src/core/runtime.hpp"
#include "../src/standard/async_worker.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/timers.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Borrow the two SWF inputs while the current context advances.
 * RU: Заимствовать два входных SWF во время продвижения текущего контекста. */
struct Fixture
{
    const Bytes &base;    /* Independently compiled base plan. */
    const Bytes &derived; /* Independently compiled derived plan. */
};


/* EN: Return a counted borrowed SWF for the fixture's two explicit URLs.
 * RU: Вернуть заимствованный SWF заданной длины для двух адресов проверки. */
FVM_Result source(const char *, const char *path, FVM_SWFLibrarySource *out, void *userdata)
{
    const Fixture &films = *static_cast<const Fixture *>(userdata);
    const Bytes *bytes = 0;
    if (!std::strcmp(path, "worker-base.swf"))
    {
        bytes = &films.base;
        out->location = "/worker-base.swf";
    }
    else if (!std::strcmp(path, "worker-derived.swf"))
    {
        bytes = &films.derived;
        out->location = "/worker-derived.swf";
    }
    if (!bytes || bytes->empty())
    {
        return FVM_NOT_FOUND;
    }
    out->bytes = &(*bytes)[0];
    out->size = bytes->size();
    return FVM_OK;
}


/* EN: Check that the copied function entered the requested engine on its worker.
 * RU: Проверить вход скопированной функции в нужный движок рабочего потока. */
FVM_Result worker_trace(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *values,
                        FVM_Value *, void *userdata)
{
    const bool native = *static_cast<const bool *>(userdata);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const char expected[] = "worker copy";
    if (count != 1 || values[0].type != FVM_VALUE_STRING || fvm_value_string_size(values) != sizeof(expected) - 1 ||
        std::memcmp(values[0].string, expected, sizeof(expected) - 1) ||
        fvm_execution_get_stats(context, &stats) != FVM_OK)
    {
        return FVM_ERROR;
    }
    return (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries) ? FVM_OK : FVM_ERROR;
}


/* EN: Install the test trace on the receiving heap before execution.
 * RU: Установить трассу проверки в принимающей куче до исполнения. */
FVM_Result setup_worker(FVM_Context *context, void *userdata)
{
    return fvm_avm1_set_trace_rooted(context, worker_trace, userdata, 0);
}


/* EN: Verify the owner trace and collect between creating and receiving a task.
 * RU: Проверить трассу владельца и запустить сборку между созданием и получением задачи. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &main, Fixture *films,
              const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (main.empty() || (films && (films->base.empty() || films->derived.empty())) || expected.empty() ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    FVM_AsyncWorkerSetup setup = {};
    setup.install = setup_worker;
    setup.state = &native;
    fvm_async_worker_setup(context, &setup);
    Trace output;
    const bool ready = (!films || fvm_swf_set_library_reader(context, "/worker-main.swf", source, films) == FVM_OK) &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    FVM_Result result = ready ? first_frame(main, output, context) : FVM_ERROR;
    size_t matches = 0;
    bool collected = false;
    for (unsigned int attempt = 0; result == FVM_OK && matches < expected.size() && attempt < 5000; ++attempt)
    {
        while (matches < output.lines.size() && matches < expected.size() && output.lines[matches] == expected[matches])
        {
            ++matches;
        }
        if (matches != output.lines.size() || matches == expected.size())
        {
            break;
        }
        if (matches && !collected)
        {
            result = fvm_gc_collect(context, 0);
            collected = result == FVM_OK;
        }
        if (result == FVM_OK)
        {
            result = fvm_movieclip_advance(context, output.root, 1);
        }
        if (result == FVM_OK)
        {
            unsigned delivered = 0;
            result = fvm_timers_poll(context, &delivered);
        }
        fvm_port_thread_sleep_us(1000);
    }
    const bool passed = result == FVM_OK && collected && output.lines == expected;
    if (!passed)
    {
        std::fprintf(stderr, "AVM2 worker domains mode %d status %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Read one externally built movie, returning an empty image on failure.
 * RU: Прочитать один внешний фильм, вернув пустой образ при ошибке. */
Bytes read_movie(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return Bytes(start, std::istreambuf_iterator<char>());
}
}


/* EN: Exercise both backends with the same movies and oracle.
 * RU: Проверить оба движка с одинаковыми фильмами и эталонной трассой. */
int main(int argc, char **argv)
{
    if (argc != 5 && argc != 3)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const Bytes main = read_movie(argv[1]);
    const Bytes base = argc == 5 ? read_movie(argv[2]) : Bytes();
    const Bytes derived = argc == 5 ? read_movie(argv[3]) : Bytes();
    Fixture films = {base, derived};
    Fixture *mounted = argc == 5 ? &films : 0;
    std::ifstream trace(argv[argc - 1]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r')
        {
            line.resize(line.size() - 1);
        }
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = playback(runtime, FVM_EXECUTION_INTERPRETER, main, mounted, expected);
    const bool compiled = playback(runtime, FVM_EXECUTION_JIT, main, mounted, expected);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
