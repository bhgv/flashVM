/* Copyright (c) 2026 bhgv
 * EN: Execute source-built cursor requests and verify the same public host state.
 * RU: Выполнить собранные запросы курсора и проверить общее состояние C API.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/mouse.h"
#include "flashvm/cursor_image.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Verify invalid inputs, independently owned state and the initial request.
 * RU: Проверить ошибочные параметры, независимое состояние и исходный запрос. */
bool initial(FVM_Context *context, int persistent)
{
    FVM_CursorState state;
    state.struct_size = 0;
    state.kind = FVM_CURSOR_HAND;
    state.visible = 7;
    state.persistent = 9;
    if (fvm_input_get_cursor_state(context, &state) != FVM_INVALID_ARGUMENT ||
        state.kind != FVM_CURSOR_HAND || state.visible != 7 || state.persistent != 9)
    {
        return false;
    }
    state.struct_size = sizeof(state);
    const unsigned char pixels[4] = {23, 45, 67, 89};
    FVM_CursorImage image;
    image.struct_size = sizeof(image);
    image.width = image.height = image.frame_count = 1;
    image.hotspot_x = image.hotspot_y = 0;
    image.frame_rate = 0;
    image.rgba = pixels;
    image.rgba_size = sizeof(pixels);
    return fvm_input_register_cursor(context, "demo", 4, &image) == FVM_OK &&
        fvm_input_set_cursor_native(context, !persistent) == FVM_OK &&
        fvm_input_set_cursor_kind(context, FVM_CURSOR_CUSTOM) == FVM_INVALID_ARGUMENT &&
        fvm_input_set_cursor_kind(context, static_cast<FVM_CursorKind>(6)) == FVM_INVALID_ARGUMENT &&
        fvm_input_set_cursor_persistent(context, 2) == FVM_INVALID_ARGUMENT &&
        fvm_input_get_cursor_state(context, &state) == FVM_OK &&
        state.kind == FVM_CURSOR_AUTO && state.visible == 1 && state.persistent == 0 &&
        fvm_input_set_cursor_persistent(context, persistent) == FVM_OK;
}


/* EN: Each case uses a new context and an independent declaring profile.
 * RU: Каждый случай использует новый контекст и независимый профиль объявления. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film,
         FVM_AVM2ApiProfile profile, int persistent)
{
    const bool present = film[3] >= 10 && profile != FVM_AVM2_API_FP9;
    const bool cursor_cap = film[3] >= 10 &&
        (profile >= FVM_AVM2_API_FP10_1 || (film[3] >= 11 && profile == FVM_AVM2_API_AUTO));
    const bool native_cap = film[3] >= 11 &&
        (profile >= FVM_AVM2_API_FP10_2 || profile == FVM_AVM2_API_AUTO);
    FVM_Context *context = 0;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        initial(context, persistent) &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    Trace output;
    const FVM_Result result = ok ? first_frame(film, output, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    FVM_CursorState state;
    state.struct_size = sizeof(state);
    ok = ok && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        fvm_input_get_cursor_state(context, &state) == FVM_OK && state.persistent == persistent;
    if (!present)
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            !stats.native_entries && !stats.interpreter_entries &&
            state.kind == FVM_CURSOR_AUTO && state.visible == 1;
    }
    else
    {
        std::vector<std::string> expected;
        expected.push_back("constants auto arrow button hand ibeam");
        expected.push_back("reflected true");
        expected.push_back("initial auto");
        expected.push_back("hand hand");
        expected.push_back("invalid 2008");
        expected.push_back("final ibeam");
        expected.push_back(!cursor_cap ? "persistent absent 1069" :
            persistent ? "persistent true" : "persistent false");
        expected.push_back(!native_cap ? "native absent 1069" : persistent ? "native false" : "native true");
        expected.push_back(cursor_cap ? "write persistent 1074" : "write persistent 1056");
        expected.push_back(native_cap ? "write native 1074" : "write native 1056");
        expected.push_back(native_cap ? "register lookup function" : "register lookup absent 1069");
        expected.push_back(native_cap ? "unregister call 2008" : "unregister call 1069");
        expected.push_back("frame null true");
        expected.push_back("frames __AS3__.vec::Vector.<flash.display::BitmapData> 1 1");
        expected.push_back("bad frame 1034");
        expected.push_back("frame preserved 1");
        if (native_cap)
        {
            expected.push_back("custom copied demo");
            expected.push_back("custom demo");
        }
        else
        {
            expected.push_back("custom unavailable 2008");
        }
        const FVM_CursorKind kind = native_cap ? FVM_CURSOR_CUSTOM : FVM_CURSOR_IBEAM;
        ok = ok && result == FVM_OK && output.lines == expected &&
            state.kind == kind && state.visible == 0 &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_input_get_cursor_state(context, &state) == FVM_OK &&
            state.kind == kind && state.visible == 0 &&
            (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
        FVM_CursorImageInfo info;
        info.struct_size = sizeof(info);
        if (native_cap)
        {
            unsigned char pixel[4] = {0, 0, 0, 0};
            ok = ok && fvm_input_get_cursor_image(context, &info) == FVM_OK &&
                info.width == 1 && info.height == 1 && info.frame_bytes == 4 &&
                fvm_input_copy_cursor_frame(context, info.revision, 0, pixel, sizeof(pixel)) == FVM_OK &&
                pixel[0] == 23 && pixel[1] == 45 && pixel[2] == 67 && pixel[3] == 89;
        }
        else
        {
            ok = ok && fvm_input_get_cursor_image(context, &info) == FVM_NOT_FOUND;
        }
    }
    std::printf("Cursor SWF %u profile %d mode %d host %d: %s native=%lu\n",
        unsigned(film[3]), int(profile), int(mode), persistent, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        std::fprintf(stderr, "result %d\n", result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[3] < 9 || film[3] > 12 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2, FVM_AVM2_API_FP10_3};
    bool ok = true;
    for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
    {
        for (int persistent = 0; persistent <= 1; ++persistent)
        {
            ok = run(runtime, FVM_EXECUTION_INTERPRETER, film, profiles[i], persistent) && ok;
            ok = run(runtime, FVM_EXECUTION_JIT, film, profiles[i], persistent) && ok;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
