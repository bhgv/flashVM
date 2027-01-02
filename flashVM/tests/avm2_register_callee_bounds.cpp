/* Copyright (c) 2026 bhgv
 * EN: Check and time AVM2 inlining with input-dependent induction ranges.
 * RU: Проверить и измерить встраивание AVM2 с диапазонами счётчиков из аргументов.
 */
#include "avm2_register_callee_fixture.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/instance.hpp"
#include "../src/avm2/pane_call.h"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/vector_value.hpp"
#include "../src/avm2/register_jit/register_checkpoint.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/gc/background/interactive.h"
#include "../src/jit/mode_internal.hpp"
#include "flashvm/source_debug.h"
#include "flashvm/crash.h"
#include "flashvm/raster.h"
#include "flashvm/native_lease.h"
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
#include "avm2_register_forward_calls.inc"
#include "avm2_register_method_returns.inc"
#include "avm2_register_counted_returns.inc"
#include "avm2_register_general_returns.inc"
#include "avm2_register_nested_fields.inc"
#include "avm2_register_sliced_callees.inc"
#include "avm2_register_selected_receivers.inc"
#include "avm2_register_selected_classes.inc"
#include "avm2_register_nested_suspend.inc"
#include "avm2_register_live_stack.inc"
#include "avm2_register_field_exits.inc"
#include "avm2_register_sliced_indices.inc"
#include "avm2_register_sliced_words.inc"


/* EN: Compare observable outcomes, guest work and the expected native caller entry.
 * RU: Сверить наблюдаемые результаты, гостевую работу и ожидаемый машинный вход в вызывающем. */
bool verify(Shape shape, double initial, double limit, const char *answer, bool require, bool guarded)
{
    const Bytes swf = program(shape, initial, limit, 3, 0);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, answer))
    {
        std::fprintf(stderr, "shape %d produced status %d and %s\n", shape, base.status,
            base.lines.empty() ? "" : base.lines.front().c_str());
        return false;
    }
    for (unsigned long cutoff = 0; cutoff <= base.work; ++cutoff)
    {
        const Outcome ref = cutoff ? play(swf, Modes[0], cutoff) : base;
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], cutoff);
            const unsigned long caller_entry_count = 5; /* Script, class init, constructor, run and its admitted region. */
            if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines || out.error != ref.error ||
                (require && !cutoff && mode == 2 && (out.native - out.regions == caller_entry_count) == guarded))
            {
                std::fprintf(stderr, "shape %d limit %lu mode %d work %lu/%lu status %d/%d native %lu regions %lu\n",
                    shape, cutoff, Modes[mode], out.work, ref.work, out.status, ref.status, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Keep the Test Movie cancellation mailbox connected during timing.
 * RU: Держать канал отмены Test Movie подключённым во время замера. */
FVM_Result idle_probe(void *, bool &)
{
    return FVM_OK;
}


/* EN: Attach an idle host mailbox to an isolated benchmark context.
 * RU: Подключить пустой почтовый ящик хоста к отдельному контексту замера. */
FVM_Result install_idle_probe(FVM_Context *context, void *)
{
    fvm_debug_set_checkpoint_probe(context, idle_probe, 0);
    return FVM_OK;
}


/* EN: Treat any stop on the unexecuted line as a failed timing run.
 * RU: Считать остановку на неисполняемой строке ошибкой замера. */
FVM_Result unexpected_stop(FVM_Context *, const FVM_DebugBreakpoint *, void *)
{
    return FVM_ERROR;
}


/* EN: Keep the real debugger attached with one unrelated point in the active file.
 * RU: Подключить настоящий отладчик с одной посторонней точкой в текущем файле. */
FVM_Result install_source_probe(FVM_Context *context, void *)
{
    const FVM_Result ready = fvm_debug_set_breakpoint_handler(context, unexpected_stop, 0);
    return ready == FVM_OK ? fvm_debug_set_abc_source_breakpoint(context, "Counter.as", 44, 1) : ready;
}


#include "avm2_register_draw.inc"
#include "avm2_register_graphics.inc"
#include "avm2_register_invoke.inc"
#include "avm2_register_invoke_verify.inc"
#include "avm2_register_resume_paths.inc"
#include "avm2_register_receivers.inc"
#include "avm2_register_move_trace.inc"
#include "avm2_register_typed_store.inc"


/* EN: Inspect the frame between two dependent assignments and before the
 * display getter. The first stop must still see the initial NaN.
 * RU: Сверить кадр между зависимыми присваиваниями и перед получением пера.
 * На первой остановке должно оставаться начальное значение NaN. */
FVM_Result graphics_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    unsigned int &stops = *static_cast<unsigned int *>(data);
    FVM_Value half, ordinate;
    if (point->line != 41 + stops ||
        fvm_crash_register(context, 0, 7, &half) != FVM_OK || half.type != FVM_VALUE_NUMBER || half.number != 12 ||
        fvm_crash_register(context, 0, 5, &ordinate) != FVM_OK || ordinate.type != FVM_VALUE_NUMBER ||
        (stops ? ordinate.number != 8 : ordinate.number == ordinate.number))
    {
        return FVM_ERROR;
    }
    ++stops;
    return FVM_OK;
}


/* EN: Arm both lines before entering the script.
 * RU: Установить обе точки останова до входа в сценарий. */
FVM_Result install_graphics_stops(FVM_Context *context, void *data)
{
    FVM_Result status = fvm_debug_set_breakpoint_handler(context, graphics_stop, data);
    if (status == FVM_OK)
    {
        status = fvm_debug_set_abc_source_breakpoint(context, "Contour.as", 41, 1);
    }
    return status == FVM_OK ? fvm_debug_set_abc_source_breakpoint(context, "Contour.as", 42, 1) : status;
}


/* EN: Observing a forwarded value must preserve work and the final drawing.
 * RU: Наблюдение промежуточного значения сохраняет объём работы и результат. */
bool verify_graphics_stops()
{
    const Bytes swf = pen_movie(PenDisplay, 1, 0, true);
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        unsigned int stops = 0;
        const Outcome out = play(swf, Modes[i], 0, install_graphics_stops, &stops);
        if (stops != 2 || out.status != FVM_OK || !general_same_outcome(base, out))
        {
            std::fprintf(stderr, "Graphics stops mode %d count %u status %d work %lu/%lu\n",
                Modes[i], stops, out.status, out.work, base.work);
            return false;
        }
    }
    return true;
}


/* EN: Time one million visits per sample and compare the total charged work in all three modes.
 * RU: Измерить миллион проходов на замер и сверить полную учтённую работу трёх режимов. */
bool benchmark(PlaybackSetup setup)
{
    const size_t samples = 5;
    const char *names[] = {"interpreter", "legacy", "register"};
    const Bytes swf = program(Nested, 0, 512, 4, 1, setup == install_source_probe);
    unsigned long work = 0;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        double times[samples];
        for (size_t i = 0; i < samples; ++i)
        {
            const Outcome out = play(swf, Modes[mode], 0, setup);
            if (out.status != FVM_OK || out.lines.size() != 2 || out.lines[0] != "start" || out.lines[1] != "1048576" ||
                out.end <= out.start || (work && work != out.work))
            {
                return false;
            }
            work = out.work;
            times[i] = out.end - out.start;
        }
        std::sort(times, times + samples);
        std::printf("%s %.4f ms, 1048576 visits per timed run, %lu work including warmup\n",
                    names[mode], times[samples / 2], work);
    }
    return true;
}
}


/* EN: Run cutoff checks or report a large nested-loop speed comparison.
 * RU: Проверить границы бюджета либо вывести замер большого вложенного цикла. */
int main(int argc, char **argv)
{
    if (argc == 3 && std::strcmp(argv[1], "--benchmark-counted-return") == 0)
    {
        const bool fixed = std::strcmp(argv[2], "fixed") == 0;
        return (fixed || std::strcmp(argv[2], "input") == 0) &&
            measure(counted_return_movie(fixed ? ReturnFixed : ReturnTop, 0, 12, 6000),
                fixed ? "counted-fixed" : "counted-input", "12", "6000 calls") ? 0 : 1;
    }
    if (argc == 3 && (std::strcmp(argv[1], "--benchmark-forward-swf") == 0 ||
                      std::strcmp(argv[1], "--benchmark-counted-swf") == 0))
    {
        std::ifstream input(argv[2], std::ios::binary);
        const Bytes swf((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        const bool counted = std::strcmp(argv[1], "--benchmark-counted-swf") == 0;
        return !swf.empty() && measure(swf, counted ? "compiled-counted-returns" : "compiled-forward-calls",
            counted ? "96000" : "255000", counted ? "6000 calls" : "12000 calls") ? 0 : 1;
    }
    if (argc == 3 && std::strcmp(argv[1], "--benchmark-counted-exits-swf") == 0)
    {
        std::ifstream input(argv[2], std::ios::binary);
        const Bytes swf((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        return !swf.empty() && measure(swf, "compiled-counted-loop-exits", "21000", "3000 calls") ? 0 : 1;
    }
    if (argc == 3 && (std::strcmp(argv[1], "--benchmark-general-loops-swf") == 0 ||
                      std::strcmp(argv[1], "--benchmark-long-general-loops-swf") == 0))
    {
        std::ifstream input(argv[2], std::ios::binary);
        const Bytes swf((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        const bool long_calls = std::strcmp(argv[1], "--benchmark-long-general-loops-swf") == 0;
        return !swf.empty() && measure(swf, long_calls ? "compiled-long-general-loop-returns" : "compiled-general-loop-returns",
            long_calls ? "154525" : "164301", long_calls ? "32 calls" : "3000 calls") ? 0 : 1;
    }
    if (argc == 3 && (std::strcmp(argv[1], "--benchmark-field-loops-swf") == 0 ||
                      std::strcmp(argv[1], "--benchmark-field-call-loops-swf") == 0))
    {
        std::ifstream input(argv[2], std::ios::binary);
        const Bytes swf((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        const bool calls = std::strcmp(argv[1], "--benchmark-field-call-loops-swf") == 0;
        return !swf.empty() && measure(swf, calls ? "compiled-field-call-loop-returns" : "compiled-field-loop-returns",
            calls ? "10550" : "56690", calls ? "8 calls" : "16 calls") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-graphics-loop") == 0)
    {
        return measure(pen_movie(PenLoopWord, 128), "loop-word", "24", "128 contours") &&
            measure(pen_movie(PenLoopNumber, 128), "loop-number", "24", "128 contours") &&
            measure(pen_movie(PenLoopDisplay, 128), "loop-display", "24", "128 contours") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-graphics-forward") == 0)
    {
        return measure(pen_movie(PenForward, 128), "graphics-forward", "24", "128 contours") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-graphics-display") == 0)
    {
        return measure(pen_movie(PenDisplay, 128), "graphics-display", "24", "128 contours") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-graphics-chains") == 0)
    {
        return measure(pen_movie(PenChains, 128), "graphics-chains", "24", "128 contours") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-graphics-expressions") == 0)
    {
        return measure(pen_movie(PenExpressions, 128), "graphics-expressions", "24", "128 contours") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-graphics-lines") == 0)
    {
        return measure(pen_movie(PenLines, 128), "graphics-lines", "24", "128 contours") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-graphics-shapes") == 0)
    {
        return measure(pen_movie(PenShapes, 16), "graphics-shapes", "24", "16 sets of 5 shapes") ? 0 : 1;
    }
    if (argc == 2 && (std::strcmp(argv[1], "--benchmark-pane-local") == 0 ||
                      std::strcmp(argv[1], "--benchmark-pane-branch") == 0))
    {
        return measure_draw(std::strcmp(argv[1], "--benchmark-pane-branch") == 0) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-indexed-vector") == 0)
    {
        return measure(indexed_vector_movie(1536, 12), "indexed-vector-returns", "39936", "12 calls") ? 0 : 1;
    }
    if (argc == 3 && std::strcmp(argv[1], "--benchmark-indexed-loops-swf") == 0)
    {
        std::ifstream input(argv[2], std::ios::binary);
        const Bytes swf((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        return !swf.empty() && measure(swf, "compiled-indexed-loop-returns", "5800425", "12 calls") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-register-invoke") == 0)
    {
        return benchmark_invoke() ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-property-argument") == 0)
    {
        return benchmark_receiver_argument() ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-numeric-arguments") == 0)
    {
        return benchmark_receiver_argument(ReceiverExpression) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-call-temporaries") == 0)
    {
        return benchmark_receiver_argument(ReceiverTemporaries) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-property-chain") == 0)
    {
        return benchmark_receiver_argument(ReceiverChain) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-mixed-property-chain") == 0)
    {
        return benchmark_receiver_argument(ReceiverMixedChain) ? 0 : 1;
    }
    if (argc == 3 && std::strcmp(argv[1], "--benchmark-forward-calls") == 0)
    {
        const bool skipped = std::strcmp(argv[2], "skipped") == 0;
        return (skipped || std::strcmp(argv[2], "taken") == 0) &&
            measure(forward_movie(NestedCalls, skipped ? 10 : 11.75, false, 12000),
                skipped ? "forward-skipped" : "forward-taken", skipped ? "9" : "36", "12000 calls") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark") == 0)
    {
        return benchmark(0) ? 0 : 1;
    }
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-callee-bounds") == 0;
    if (argc == 2 && std::strcmp(argv[1], "--require-register-sliced-callees") == 0)
    {
        return verify_sliced_callees(true) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-sliced-callees") == 0)
    {
        return benchmark_sliced_callees() ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--require-register-selected-receivers") == 0)
    {
        return verify_selected_receivers(true) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-selected-receivers") == 0)
    {
        return benchmark_selected_receivers() ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--require-register-selected-classes") == 0)
    {
        return verify_selected_classes(true) && verify_call_passage_split(true) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--require-register-nested-suspend") == 0)
    {
        return verify_nested_suspend(true) && verify_nested_value(true) && verify_nested_wrapper(true) &&
            verify_nested_live_stack(true) && verify_nested_live_stack(true, true) &&
            verify_nested_live_stack(true, true, true) && verify_nested_live_stack(true, true, true, true) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--require-register-move-trace") == 0)
    {
        return verify_move_trace(true) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--require-register-typed-store") == 0)
    {
        return verify_typed_store(true) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-nested-suspend") == 0)
    {
        return measure_sliced_calls(nested_suspend_movie(true), "2830") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-nested-wrapper") == 0)
    {
        return measure_sliced_calls(nested_wrapper_movie(), "28") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-nested-live-stack") == 0)
    {
        return measure_sliced_calls(nested_live_stack_movie(), "981476") ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-selected-classes") == 0)
    {
        return benchmark_selected_classes() ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-observed") == 0)
    {
        return benchmark(install_idle_probe) ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--benchmark-source") == 0)
    {
        return benchmark(install_source_probe) ? 0 : 1;
    }
    if (!verify_receivers(require) || !verify_mixed_receiver_loop(require) ||
        !verify_resumed_paths(require) || !verify_forward_paths(require) ||
        !verify_dependent_invokes(require) || !verify_bounded_invokes(require) || !verify_invoke(require, true) || !verify_invoke(require, false) ||
        !verify_graphics_stops() || !verify_graphics_calls(require) || !verify_draw(require) || !verify_method_returns(require) || !verify_method_return_limit(require) ||
        !verify_counted_returns(require) || !verify_general_returns(require) || !verify_nested_fields(require) ||
        !verify_sliced_callees(require) || !verify_selected_receivers(require) || !verify_selected_classes(require) ||
        !verify_call_passage_split(require) || !verify_nested_suspend(require) || !verify_nested_value(require) ||
        !verify_nested_wrapper(require) || !verify_nested_live_stack(require) || !verify_nested_live_stack(require, true) ||
        !verify_nested_live_stack(require, true, true) || !verify_nested_live_stack(require, true, true, true) ||
        !verify_move_trace(require) || !verify_typed_store(require) ||
        !verify_indexed_vector(require) || !verify_indexed_calls(require) ||
        !verify_sliced_words(require) || !verify_field_exits(require) || !verify_field_rebind(require) ||
        !verify_forward_calls(DependentPens, 7, false, "2", require) ||
        !verify_forward_calls(DependentPens, 7, true, 0, false) ||
        !verify_forward_calls(NestedCalls, 11.75, false, "36", require) ||
        !verify_forward_calls(NestedCalls, 12, false, "4294967296", require) ||
        !verify_forward_calls(NestedCalls, 14.75, false, "10", require) ||
        !verify_forward_calls(NestedCalls, 10, false, "9", require) ||
        !verify_forward_calls(SerialCalls, 11.75, false, "36", require) ||
        !verify_forward_calls(NestedCalls, 10, true, "9", require) ||
        !verify_forward_calls(NestedCalls, 11.75, true, 0, false) ||
        !verify_forward_calls(ReplaceReceiver, 11.75, false, 0, false) || !verify_forward_source_stop() ||
        !verify_forward_work_cap(require) ||
        !verify(Down, 0, 8, "24", require, false) || !verify(Up, -3, 4, "21", require, false) ||
        !verify(Up, 3, 2, "3", require, false) || !verify(Top, -3, 4, "21", require, false) ||
        !verify(Top, 7, 4, "0", require, false) || !verify(Top, 0, 4.5, "15", require, true) ||
        !verify(Nested, 0, 3, "27", require, false) || !verify(Reassigned, 0, 2, "9", require, true) ||
        !verify(FarExit, std::numeric_limits<int32_t>::min(), std::numeric_limits<int32_t>::max(), "3", require, false))
    {
        return 1;
    }
    std::puts("PASS AVM2 callee bounds, nested counts, full signed ranges and exact work at every cutoff");
    return 0;
}
