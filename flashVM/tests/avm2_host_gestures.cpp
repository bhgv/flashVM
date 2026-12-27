/* Copyright (c) 2026 bhgv
 * EN: Real ASC movie and host gesture capability and delivery.
 * RU: Реальный ролик ASC, возможности хоста и доставка жестов.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/gesture_event.h"
#include "flashvm/input_queue.h"
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>


namespace
{
using namespace avm2_test;


/* EN: Static class names must fail before any code enters older profiles.
 * RU: Статические имена должны отклоняться до исполнения в старых профилях. */
bool deny(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          FVM_AVM2ApiProfile profile)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_load_memory(context, &film[0], film.size()) == FVM_UNSUPPORTED &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        !stats.interpreter_entries && !stats.native_entries;
    fvm_context_destroy(context);
    return ok;
}


/* EN: A known normalized sample with neutral unused fields.
 * RU: Известный нормализованный отсчёт с нейтральными неиспользуемыми полями. */
FVM_GestureEventSample sample(FVM_GestureEventKind kind, FVM_GestureEventPhase phase)
{
    FVM_GestureEventSample value = FVM_GestureEventSample();
    value.struct_size = sizeof(value);
    value.kind = kind;
    value.phase = phase;
    value.stage_x = 30;
    value.stage_y = 40;
    value.scale_x = 2;
    value.scale_y = 3;
    value.rotation = 45;
    value.offset_x = 3;
    value.offset_y = -2;
    value.tap_stage_x = 36;
    value.tap_stage_y = 44;
    return value;
}


/* EN: Show the copied FIFO and rejection before a movie becomes active.
 * RU: Проверить копируемую FIFO и отказ до активации фильма. */
bool queue_empty_scene(FVM_Context *context, FVM_GestureEventSample value)
{
    unsigned int pending = 0, done = 77;
    FVM_GestureEventSample bad = value;
    bad.struct_size = 0;
    bool ok = fvm_input_enqueue_gesture_event(context, &bad) == FVM_INVALID_ARGUMENT &&
        fvm_input_enqueue_gesture_event(context, &value) == FVM_OK &&
        fvm_input_enqueue_gesture_event(context, &value) == FVM_OK &&
        fvm_input_pump(context, 0, &done) == FVM_NOT_FOUND && done == 0 &&
        fvm_input_pending(context, &pending) == FVM_OK && pending == 1;
    for (unsigned int i = 1; ok && i < FVM_INPUT_MAX_PENDING_EVENTS; ++i)
    {
        ok = fvm_input_enqueue_gesture_event(context, &value) == FVM_OK;
    }
    return ok && fvm_input_enqueue_gesture_event(context, &value) == FVM_ERROR &&
        fvm_input_clear_queue(context) == FVM_OK &&
        fvm_input_pending(context, &pending) == FVM_OK && pending == 0;
}


/* EN: Invalid and non-finite fields must have no delivery or queue side effects.
 * RU: Ошибочные и неконечные поля не должны вызывать доставку или менять FIFO. */
bool reject_bad(FVM_Context *context, FVM_GestureEventSample value)
{
    FVM_GestureEventSample wrong = value;
    wrong.stage_x = std::numeric_limits<double>::infinity();
    bool ok = fvm_input_dispatch_gesture_event(context, &wrong) == FVM_INVALID_ARGUMENT &&
        fvm_input_enqueue_gesture_event(context, &wrong) == FVM_INVALID_ARGUMENT;
    wrong = value;
    wrong.kind = FVM_GESTURE_EVENT_SWIPE;
    wrong.phase = FVM_GESTURE_EVENT_PHASE_ALL;
    ok = ok && fvm_input_dispatch_gesture_event(context, &wrong) == FVM_INVALID_ARGUMENT;
    wrong = value;
    wrong.kind = FVM_GESTURE_EVENT_ZOOM;
    wrong.scale_x = -1;
    ok = ok && fvm_input_dispatch_gesture_event(context, &wrong) == FVM_INVALID_ARGUMENT;
    wrong = sample(FVM_GESTURE_EVENT_TWO_FINGER_TAP, FVM_GESTURE_EVENT_PHASE_BEGIN);
    return ok && fvm_input_enqueue_gesture_event(context, &wrong) == FVM_INVALID_ARGUMENT;
}


/* EN: An ordinary mapped gesture between native samples proves shared FIFO order.
 * RU: Обычный отображаемый жест между нативными отсчётами доказывает общий порядок FIFO. */
struct QueueMarker
{
    Trace *trace;
    bool called, valid;
};


void marker_callback(FVM_Context *context, const FVM_InputEvent *, FVM_InputPhase phase,
                     FVM_MouseButton, void *data)
{
    QueueMarker &marker = *static_cast<QueueMarker *>(data);
    unsigned int processed = 77;
    marker.valid = !marker.called && phase == FVM_INPUT_END &&
        marker.trace->lines.size() == 4 &&
        fvm_input_pump(context, 0, &processed) == FVM_INVALID_ARGUMENT && processed == 0;
    marker.called = true;
}


/* EN: Run six host samples in synchronous or copied FIFO mode.
 * RU: Выполнить шесть отсчётов хоста синхронно или из копируемой FIFO. */
bool play(FVM_Runtime *runtime, FVM_ExecutionMode engine, const Bytes &film,
          const std::vector<std::string> &expected, bool queued)
{
    FVM_Context *context = 0, *other = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    Trace trace;
    QueueMarker marker = {&trace, false, false};
    const unsigned long declared = FVM_GESTURE_EVENT_PAN | FVM_GESTURE_EVENT_ZOOM |
        FVM_GESTURE_EVENT_PRESS_AND_TAP;
    unsigned long mask = 77;
    FVM_GestureEventSample inputs[] = {
        sample(FVM_GESTURE_EVENT_PAN, FVM_GESTURE_EVENT_PHASE_BEGIN),
        sample(FVM_GESTURE_EVENT_ROTATE, FVM_GESTURE_EVENT_PHASE_UPDATE),
        sample(FVM_GESTURE_EVENT_ZOOM, FVM_GESTURE_EVENT_PHASE_UPDATE),
        sample(FVM_GESTURE_EVENT_SWIPE, FVM_GESTURE_EVENT_PHASE_ALL),
        sample(FVM_GESTURE_EVENT_TWO_FINGER_TAP, FVM_GESTURE_EVENT_PHASE_ALL),
        sample(FVM_GESTURE_EVENT_PRESS_AND_TAP, FVM_GESTURE_EVENT_PHASE_ALL)
    };
    inputs[3].offset_x = 1;
    inputs[3].offset_y = -1;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_create(runtime, &other) == FVM_OK &&
        fvm_input_get_gesture_event_mask(context, &mask) == FVM_OK && mask == 0 &&
        fvm_input_set_gesture_event_mask(context, declared) == FVM_OK &&
        fvm_input_set_gesture_event_mask(context, FVM_GESTURE_EVENT_MASK_ALL + 1) == FVM_INVALID_ARGUMENT &&
        fvm_input_get_gesture_event_mask(context, &mask) == FVM_OK && mask == declared &&
        fvm_input_get_gesture_event_mask(other, &mask) == FVM_OK && mask == 0 &&
        fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1) == FVM_OK &&
        fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_input_dispatch_gesture_event(context, &inputs[0]) == FVM_NOT_FOUND &&
        queue_empty_scene(context, inputs[0]) && first_frame(film, trace, context) == FVM_OK &&
        fvm_input_set_pointer(context, 1, 2) == FVM_OK && reject_bad(context, inputs[0]) &&
        trace.lines.size() == 2 && fvm_gc_collect(context, 0) == FVM_OK;
    const size_t count = sizeof(inputs) / sizeof(*inputs);
    if (ok && queued)
    {
        ok = fvm_input_set_callback(context, marker_callback, &marker) == FVM_OK;
    }
    for (size_t i = 0; ok && i < count; ++i)
    {
        ok = (queued ? fvm_input_enqueue_gesture_event(context, &inputs[i]) :
                       fvm_input_dispatch_gesture_event(context, &inputs[i])) == FVM_OK;
        if (ok && queued && i == 0)
        {
            const FVM_InputEvent ordinary = {FVM_GESTURE_TAP, 2, 0, 1, 2};
            ok = fvm_input_enqueue(context, &ordinary, FVM_INPUT_END) == FVM_OK;
        }
    }
    if (ok && queued)
    {
        unsigned int pending = 0, done = 0;
        for (size_t i = 0; i < count; ++i)
        {
            inputs[i].stage_x = 900; /* EN: The queued record must not see the change. RU: Очередь не видит изменения. */
        }
        ok = trace.lines.size() == 2 && fvm_input_pending(context, &pending) == FVM_OK && pending == count + 1 &&
            fvm_input_pump(context, 1, &done) == FVM_OK && done == 1 && !marker.called &&
            fvm_input_pending(context, &pending) == FVM_OK && pending == count &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_input_pump(context, 0, &done) == FVM_OK && done == count && marker.called && marker.valid;
    }
    double x = 0, y = 0;
    ok = ok && fvm_input_get_pointer(context, &x, &y) == FVM_OK && x == 1 && y == 2 &&
        trace.lines == expected && fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    if (ok)
    {
        std::printf("PASS host gestures mode %d queued=%d native=%lu fallback=%lu\n",
            engine, queued, static_cast<unsigned long>(stats.native_entries),
            static_cast<unsigned long>(stats.fallbacks));
    }
    else
    {
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    fvm_context_destroy(other);
    return ok;
}
}


/* EN: The source runner provides one validated movie and its expected trace.
 * RU: Раннер исходников передаёт фильм и ожидаемую трассу. */
int main(int argc, char **argv)
{
    if (argc != 5 || std::strcmp(argv[4], "1"))
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const bool old = !std::strcmp(argv[1], "--unsupported-reference");
    if (!old && std::strcmp(argv[1], "--reference"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream trace(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[3] != (old ? 9 : 10) || expected.size() != 11 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile excluded[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9, FVM_AVM2_API_FP10_0};
    bool ok = true;
    for (size_t i = 0; i < sizeof(excluded) / sizeof(excluded[0]); ++i)
    {
        ok = deny(runtime, FVM_EXECUTION_INTERPRETER, film, excluded[i]) &&
            deny(runtime, FVM_EXECUTION_JIT, film, excluded[i]) && ok;
    }
    if (old)
    {
        ok = deny(runtime, FVM_EXECUTION_INTERPRETER, film, FVM_AVM2_API_FP10_1) &&
            deny(runtime, FVM_EXECUTION_JIT, film, FVM_AVM2_API_FP10_1) && ok;
    }
    else
    {
        ok = play(runtime, FVM_EXECUTION_INTERPRETER, film, expected, false) &&
            play(runtime, FVM_EXECUTION_JIT, film, expected, false) &&
            play(runtime, FVM_EXECUTION_INTERPRETER, film, expected, true) &&
            play(runtime, FVM_EXECUTION_JIT, film, expected, true) && ok;
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
