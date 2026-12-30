/* Copyright (c) 2026 bhgv
 * EN: Check that the Test and Debug timelines advance without display polling.
 * RU: Проверить продвижение таймлайнов Test и Debug без опроса отображения.
 */
#include "flashvm/execution_mode.h"
#include "flashvm/movie_preview.h"
#include "flashvm/flashvm.h"
#include "flashvm/gc.h"
#include "../src/core/movie_debug/preview_motion_clock.hpp"
#include "thread_port.h"
#include <cstdio>
#include <cstdlib>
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
std::string timeline()
{
    const unsigned char header[] = {
        'F', 'W', 'S', 8, 84, 0, 0, 0,
        0x50, 0x00, 0xa0, 0x00, 0x0a, 0x00, /* RECT 0, 320, 0, 320 twips. */
        0, 20, 32, 0                          /* Fixed-point FPS and frame count. */
    };
    std::string swf(reinterpret_cast<const char *>(header), sizeof(header));
    for (unsigned frame = 0; frame < 32; ++frame)
    {
        swf.append("\x40\0", 2); /* ShowFrame. */
    }
    swf.append("\0\0", 2); /* End. */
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
    const bool passed = ready && motion_deadlines() &&
        replay(context, input, swf, false) && replay(context, input, swf, true);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
#else
    return EXIT_SUCCESS;
#endif
}
