/* Copyright (c) 2026 bhgv
 * EN: Load rooted Player 9 fixtures with independently assigned source provenance.
 * RU: Загружать удерживаемые SWF Player 9 с независимо заданным происхождением.
 */
#ifndef FVM_TEST_PLAYER9_MOVIE_HPP
#define FVM_TEST_PLAYER9_MOVIE_HPP
#include "../avm2_fixture.hpp"
#include "flashvm/avm1_connections.h"
#include "flashvm/execution_mode.h"
#include <cstdio>

namespace avm2_test
{


/* EN: Own one movie context and its trace, closing it after the case.
 * RU: Владеть одним контекстом фильма и его трассой, закрыть после проверки. */
struct Movie
{
    FVM_Context *context; /* Owned context. */
    Trace output;        /* Trace sink borrowed by the context. */


    /* EN: Prepare empty ownership. / RU: Подготовить пустого владельца. */
    Movie() : context(0) {}


    /* EN: Destroy the context before its trace goes away.
     * RU: Закрыть контекст до освобождения трассы. */
    ~Movie()
    {
        if (context)
        {
            fvm_context_destroy(context);
        }
    }


    /* EN: Load rooted bytes, initialize standard services and set source provenance.
     * RU: Загрузить удерживаемые байты, начать службы и задать происхождение фильма. */
    FVM_Result load(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, const char *source)
    {
        FVM_Result result = fvm_context_create(runtime, &context);
        if (result == FVM_OK)
        {
            result = fvm_execution_set_mode(context, mode, 0);
        }
        if (result == FVM_OK)
        {
            result = fvm_load_memory(context, &image[0], image.size());
        }
        if (result == FVM_OK)
        {
            result = fvm_standard_install(context);
        }
        if (result == FVM_OK)
        {
            result = fvm_swf_root(context, &output.root);
        }
        if (result == FVM_OK)
        {
            result = fvm_movieclip_set_source(context, output.root, source, std::strlen(source));
        }
        output.image = &image;
        return result == FVM_OK ? fvm_avm1_set_trace_rooted(context, trace, &output, 0) : result;
    }


    /* EN: Advance the guest one turn. / RU: Выполнить один такт сценария. */
    FVM_Result advance()
    {
        return fvm_movieclip_advance(context, output.root, 1);
    }


    /* EN: Drain service messages on this owner. / RU: Обслужить сообщения служб у владельца. */
    FVM_Result poll()
    {
        int pending = 0;
        return fvm_avm1_poll_connections(context, &pending);
    }


    /* EN: Check true interpreter or native JIT execution and print mismatched traces.
     * RU: Проверить настоящий режим исполнения и вывести несовпавшую трассу. */
    bool match(FVM_ExecutionMode mode, const char *const *expected, size_t count, FVM_Result result) const
    {
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        const bool passed = result == FVM_OK &&
            output.lines == std::vector<std::string>(expected, expected + count) &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
             stats.interpreter_entries && !stats.native_entries);
        if (!passed)
        {
            std::fprintf(stderr, "Player 9 source mode %d status %d, expected %lu lines\n",
                mode, result, static_cast<unsigned long>(count));
            for (size_t i = 0; i < output.lines.size(); ++i)
            {
                std::fprintf(stderr, "%s\n", output.lines[i].c_str());
            }
        }
        return passed;
    }
};
}
#endif
