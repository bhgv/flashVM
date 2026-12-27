/* Copyright (c) 2026 bhgv
 * EN: Check live AUTO cursor selection separately from pointer event delivery.
 * RU: Проверить живой выбор AUTO отдельно от доставки событий мыши.
 */
#include "avm2_fixture.hpp"
#include "flashvm/cursor_image.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/exception.h"
#include "flashvm/input.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"
#include "flashvm/property.h"
#include "flashvm/standard_text.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using namespace avm2_test;


/* EN: Probe one stage location without moving the real pointer or request.
 * RU: Проверить одну точку сцены, не перемещая реальный указатель и запрос. */
bool shape(FVM_Context *context, double x, double y, FVM_CursorKind expected)
{
    FVM_CursorKind actual = FVM_CURSOR_CUSTOM;
    const FVM_Result result = fvm_input_resolve_cursor(context, x, y, &actual);
    if (result != FVM_OK || actual != expected)
    {
        std::fprintf(stderr, "cursor at %.2f %.2f: status=%d shape=%d expected=%d\n",
            x, y, int(result), int(actual), int(expected));
        return false;
    }
    return true;
}


/* EN: Deliver exactly one real click at the clickable ancestor.
 * RU: Доставить ровно один реальный щелчок предку-кнопке. */
bool click(FVM_Context *context)
{
    return fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 25, 25) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 25, 25) == FVM_OK;
}


/* EN: Execute the same independent movie in one engine, then verify all
 * scene, override, GC, invalid argument and no-event or pointer-change paths.
 * RU: Исполнить независимый фильм и проверить сцену, явную форму, GC,
 * ошибочные параметры и отсутствие событий/изменения координат. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    FVM_CursorKind sentinel = FVM_CURSOR_BUTTON;
    double x = 0, y = 0;
    FVM_CursorState request;
    request.struct_size = sizeof(request);
    bool ok = shape(context, 25, 25, FVM_CURSOR_AUTO) &&
        fvm_input_resolve_cursor(context, std::numeric_limits<double>::quiet_NaN(), 0, &sentinel) ==
            FVM_INVALID_ARGUMENT && sentinel == FVM_CURSOR_BUTTON &&
        fvm_input_resolve_cursor(context, 0, 0, 0) == FVM_INVALID_ARGUMENT &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    const FVM_Result ready = ok ? first_frame(film, trace, context) : FVM_ERROR;
    if (ready != FVM_OK)
    {
        std::fprintf(stderr, "first frame status=%d\n", int(ready));
        FVM_Value error;
        if (fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT)
        {
            FVM_Value message;
            if (fvm_object_get(context, error.object, "message", &message) == FVM_OK &&
                message.type == FVM_VALUE_STRING)
            {
                std::fprintf(stderr, "exception: %s\n", message.string);
            }
        }
    }
    ok = ok && ready == FVM_OK &&
        fvm_input_set_pointer(context, 301.25, 170.5) == FVM_OK &&
        shape(context, 25, 25, FVM_CURSOR_HAND) &&
        shape(context, 25, 25, FVM_CURSOR_HAND) &&
        shape(context, 70, 25, FVM_CURSOR_ARROW) &&
        shape(context, 25, 95, FVM_CURSOR_HAND) &&
        shape(context, 301, 170, FVM_CURSOR_ARROW) &&
        fvm_input_get_pointer(context, &x, &y) == FVM_OK && x == 301.25 && y == 170.5 &&
        trace.lines.size() == 1 && trace.lines[0] == "ready auto true" &&
        fvm_input_set_cursor_kind(context, FVM_CURSOR_IBEAM) == FVM_OK &&
        shape(context, 25, 25, FVM_CURSOR_IBEAM) &&
        fvm_input_set_cursor_kind(context, FVM_CURSOR_AUTO) == FVM_OK &&
        click(context) && shape(context, 25, 25, FVM_CURSOR_ARROW) &&
        click(context) && fvm_gc_collect(context, 0) == FVM_OK &&
        shape(context, 25, 25, FVM_CURSOR_ARROW) &&
        fvm_input_get_cursor_state(context, &request) == FVM_OK &&
        request.kind == FVM_CURSOR_AUTO && request.visible == 1 &&
        trace.lines.size() == 3 && trace.lines[1] == "click auto" && trace.lines[2] == "click auto";
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    ok = ok && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    std::printf("AUTO mode %d: %s (%lu native entries)\n", int(mode), ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace: %s\n", trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


#ifdef FVM_HAS_FONTS
/* EN: The original generated fixture face is copied into each context.
 * RU: Исходный сгенерированный тестовый шрифт копируется в каждый контекст. */
const unsigned char face[] = {
#include "fixtures/avm2/font4/face.inc"
};


/* EN: Execute the text-only fixture with a registered generated font, then
 * select the respective viewport. No glyph or system font is required.
 * RU: Исполнить текстовый фильм с тестовым шрифтом и выбрать области полей.
 * Системный шрифт и попадание в контур глифа не требуются. */
bool run_text(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace;
    const bool ready = fvm_standard_text_register_font(context, "Cursor Test", face, sizeof(face), 0) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(film, trace, context) == FVM_OK;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = ready && shape(context, 25, 25, FVM_CURSOR_IBEAM) &&
        shape(context, 95, 25, FVM_CURSOR_ARROW) &&
        shape(context, 165, 25, FVM_CURSOR_IBEAM) &&
        shape(context, 240, 25, FVM_CURSOR_ARROW) &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        shape(context, 165, 25, FVM_CURSOR_IBEAM) &&
        trace.lines.size() == 1 && trace.lines[0] == "text auto true" &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    std::printf("AUTO text mode %d: %s (%lu native entries)\n", int(mode), ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    fvm_context_destroy(context);
    return ok;
}
#endif
}


/* EN: Use the existing source-fixture runner; absence of ASC is an explicit skip.
 * RU: Использовать существующий раннер исходников; отсутствие ASC — явный пропуск. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const Bytes film((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    std::ifstream oracle(argv[3]);
    std::string first;
    std::getline(oracle, first);
    bool interpreted, compiled;
    if (first == "text auto true")
    {
#ifdef FVM_HAS_FONTS
        interpreted = run_text(runtime, FVM_EXECUTION_INTERPRETER, film);
        compiled = run_text(runtime, FVM_EXECUTION_JIT, film);
#else
        fvm_runtime_destroy(runtime);
        return 77;
#endif
    }
    else
    {
        interpreted = run(runtime, FVM_EXECUTION_INTERPRETER, film);
        compiled = run(runtime, FVM_EXECUTION_JIT, film);
    }
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
