/* Copyright (c) 2026 bhgv
 * EN: Check that the Test and Debug timelines advance without display polling.
 * RU: Проверить продвижение таймлайнов Test и Debug без опроса отображения.
 */
#include "flashvm/execution_mode.h"
#include "flashvm/movie_preview.h"
#include "flashvm/flashvm.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/core/movie_debug/preview_motion_clock.hpp"
#include "thread_port.h"
#include "channel_sync.h"
#include "monotonic_port.h"
#include "../src/standard/async_worker.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
namespace
{


/* EN: Check the paint clock's bounds and its treatment of late wakeups.
 * RU: Проверить границы часов отрисовки и обработку поздних пробуждений. */
bool motion_deadlines()
{
    FVM_PreviewMotionClock clock;
    if (clock.begin(100, 116) || !clock.begin(100, 150))
    {
        return false;
    }
    const double first = clock.wake(150);
    if (first < 116 || first > 117 || clock.fraction(130) != 0.6)
    {
        return false;
    }
    const double second = clock.wake(150);
    return second > 146 && second < 147 && clock.fraction(151) == 1 && !clock.active();
}


/* EN: Encode a 32-frame timeline at 20 fps as the paired input's hex string.
 * RU: Закодировать 32 кадра с частотой 20 Гц шестнадцатеричной строкой для парного ввода. */
std::string timeline(bool action = false)
{
    const unsigned char header[] = {
        'F', 'W', 'S', 8, 84, 0, 0, 0,
        0x50, 0x00, 0xa0, 0x00, 0x0a, 0x00, /* RECT 0, 320, 0, 320 twips. */
        0, 20, 32, 0                          /* Fixed-point FPS and frame count. */
    };
    std::string swf(reinterpret_cast<const char *>(header), sizeof(header));
    if (action)
    {
        /* EN/RU: DoAction: Push integer, Pop, End / положить число, снять, конец. */
        swf.append("\x0a\x03\x96\x05\0\x07\x2a\0\0\0\x17\0", 12);
    }
    for (unsigned frame = 0; frame < 32; ++frame)
    {
        swf.append("\x40\0", 2); /* ShowFrame. */
    }
    swf.append("\0\0", 2); /* End. */
    for (unsigned i = 0; i < 4; ++i)
    {
        swf[4 + i] = static_cast<char>(swf.size() >> (i * 8));
    }
    const char digits[] = "0123456789abcdef";
    std::string hex;
    for (size_t i = 0; i < swf.size(); ++i)
    {
        const unsigned char byte = static_cast<unsigned char>(swf[i]);
        hex += digits[byte >> 4];
        hex += digits[byte & 15];
    }
    return hex;
}


/* EN: Run the live timeline with the display blocked before its first poll.
 * Inspect the most recent frame, then cancel independently of native teardown.
 * RU: Запустить таймлайн с заблокированным отображением до первого опроса.
 * Прочитать последний кадр и запросить отмену независимо от завершения потока. */
bool replay(FVM_Context *context, FVM_Object *input, const std::string &swf, bool debug)
{
    FVM_Value args[2], handle, running, frame, rate;
    fvm_value_string_bytes(args, swf.data(), swf.size());
    fvm_value_number(args + 1, 0);
    if (fvm_object_call(context, input, debug ? "openMovieDebug" : "openMoviePreview",
            debug ? 2 : 1, args, &handle) != FVM_OK || handle.type != FVM_VALUE_OBJECT ||
        fvm_gc_pin(context, handle.object) != FVM_OK)
    {
        return false;
    }
    fvm_port_thread_sleep_us(525000);
    const bool advanced = fvm_object_call(context, handle.object, "tick", 0, 0, &running) == FVM_OK &&
        fvm_object_get(context, handle.object, "frame", &frame) == FVM_OK &&
        frame.type == FVM_VALUE_NUMBER && frame.number >= 3 &&
        fvm_object_get(context, handle.object, "rate", &rate) == FVM_OK &&
        rate.type == FVM_VALUE_NUMBER && rate.number == 20;
    if (!advanced)
    {
        std::fprintf(stderr, "%s timeline did not advance independently at 20 fps\n", debug ? "Debug" : "Test");
    }
    const bool closed = fvm_object_call(context, handle.object, "close", 0, 0, &running) == FVM_OK;
    const bool released = fvm_gc_unpin(context, handle.object) == FVM_OK;
    return advanced && closed && released;
}

/* EN: Model the host's condition-driven terminal wake, without a polling timer.
 * RU: Имитировать пробуждение терминала по condition без таймера опроса. */
struct Notice
{
    FVM_PortSync *sync;
    unsigned long revision;
    Notice() : sync(fvm_port_sync_create()), revision(0) {}
    ~Notice() { if (sync) fvm_port_sync_destroy(sync); }

    static void publish(void *borrowed)
    {
        Notice &gate = *static_cast<Notice *>(borrowed);
        fvm_port_sync_lock(gate.sync);
        ++gate.revision;
        fvm_port_sync_signal_all(gate.sync);
        fvm_port_sync_unlock(gate.sync);
    }

    unsigned long current()
    {
        fvm_port_sync_lock(sync);
        const unsigned long result = revision;
        fvm_port_sync_unlock(sync);
        return result;
    }

    bool wait(unsigned long &seen, unsigned long milliseconds)
    {
        double now;
        if (!fvm_port_monotonic_ms(&now)) return false;
        const double deadline = now + milliseconds;
        fvm_port_sync_lock(sync);
        while (revision == seen && now < deadline)
        {
            if (!fvm_port_sync_wait_ms(sync, static_cast<unsigned long>(deadline - now) + 1) ||
                !fvm_port_monotonic_ms(&now)) break;
        }
        const bool changed = revision != seen;
        seen = revision;
        fvm_port_sync_unlock(sync);
        return changed;
    }
};

/* EN: Read once per publication until the debugger exposes a new stop token.
 * RU: Читать один раз на публикацию до нового номера остановки. */
bool next_stop(FVM_Context *context, FVM_Object *movie, Notice &notice,
    unsigned long &seen, double previous, double &stop)
{
    double now;
    if (!fvm_port_monotonic_ms(&now)) return false;
    const double deadline = now + 3000;
    while (now < deadline && notice.wait(seen, static_cast<unsigned long>(deadline - now) + 1))
    {
        FVM_Value running, value;
        if (fvm_object_call(context, movie, "tick", 0, 0, &running) != FVM_OK ||
            fvm_object_get(context, movie, "debugStop", &value) != FVM_OK) return false;
        if (value.type == FVM_VALUE_NUMBER && value.number > 0 && value.number != previous)
        {
            stop = value.number;
            return true;
        }
        if (!fvm_port_monotonic_ms(&now)) return false;
    }
    return false;
}

/* EN: Check stop, an explicit Watch response, step and idle silence using only notifications.
 * RU: Проверить остановку, ответ Watch, шаг и тишину в паузе только по уведомлениям. */
bool event_debug(FVM_Context *context, FVM_Object *input, Notice &notice)
{
    FVM_AsyncWorkerSetup setup = {};
    setup.state = &notice;
    setup.notify = Notice::publish;
    fvm_async_worker_setup(context, &setup);
    const std::string swf = timeline(true);
    FVM_Value args[2], handle, result;
    fvm_value_string_bytes(args, swf.data(), swf.size());
    fvm_value_number(args + 1, 0);
    unsigned long seen = notice.current();
    if (fvm_object_call(context, input, "openMovieDebug", 2, args, &handle) != FVM_OK ||
        handle.type != FVM_VALUE_OBJECT || fvm_gc_pin(context, handle.object) != FVM_OK) return false;
    double stop = 0, second = 0;
    bool passed = next_stop(context, handle.object, notice, seen, 0, stop);
    if (passed)
    {
        seen = notice.current();
        passed = !notice.wait(seen, 150);
    }
    if (passed)
    {
        char query[80];
        std::snprintf(query, sizeof(query), "0 %lu 1 0", static_cast<unsigned long>(stop));
        fvm_value_string_bytes(args, query, std::strlen(query));
        passed = fvm_object_call(context, handle.object, "pollWatchPage", 1, args, &result) == FVM_OK &&
            result.type == FVM_VALUE_BOOLEAN && result.boolean && notice.wait(seen, 3000) &&
            fvm_object_call(context, handle.object, "pollWatchPage", 1, args, &result) == FVM_OK &&
            (result.type == FVM_VALUE_STRING || (result.type == FVM_VALUE_BOOLEAN && !result.boolean));
    }
    if (passed)
    {
        fvm_value_number(args, 3); /* Single action step. / Один шаг. */
        fvm_value_number(args + 1, stop);
        passed = fvm_object_call(context, handle.object, "control", 2, args, &result) == FVM_OK &&
            result.type == FVM_VALUE_BOOLEAN && result.boolean &&
            next_stop(context, handle.object, notice, seen, stop, second);
    }
    const bool closed = fvm_object_call(context, handle.object, "close", 0, 0, &result) == FVM_OK;
    seen = notice.current();
    const bool silent = !notice.wait(seen, 150);
    const bool unpinned = fvm_gc_unpin(context, handle.object) == FVM_OK;
    std::fprintf(stderr, "debug event stop=%g step=%g close=%d silent=%d passed=%d\n", stop, second, closed, silent, passed);
    return passed && closed && silent && unpinned;
}

}
#endif


/* EN: Test both live guest factories through the paired input API.
 * RU: Проверить обе фабрики гостей через API парного ввода. */
int main()
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *input = 0;
    const bool ready = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_object_create(context, &input) == FVM_OK &&
        fvm_gc_pin(context, input) == FVM_OK && fvm_paired_preview_install(context, input) == FVM_OK;
    const std::string swf = timeline();
    Notice notice;
    bool passed = ready && notice.sync && motion_deadlines() &&
        replay(context, input, swf, false) && replay(context, input, swf, true) &&
        fvm_execution_set_mode(context, FVM_EXECUTION_INTERPRETER, 0) == FVM_OK &&
        event_debug(context, input, notice);
    if (fvm_jit_available())
    {
        passed = passed && fvm_execution_set_mode(context, FVM_EXECUTION_JIT, 0) == FVM_OK &&
            event_debug(context, input, notice);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
#else
    return EXIT_SUCCESS;
#endif
}
