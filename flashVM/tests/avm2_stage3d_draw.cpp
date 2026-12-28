/* Copyright (c) 2026 bhgv
 * EN: Real ASC SWF draw through both engines, GC and exact native pixels.
 * RU: Настоящее ASC SWF-рисование обоими движками, GC и точные пиксели.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "avm2_stage_frame_fixture.hpp"
#include "flashvm/stage_video.h"
#include "flashvm/path.h"
#include "flashvm/graphics_target.h"
#include "../src/avm2/stage3d_objects.hpp"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Confirm the front image and presentation serial, not only AS3 trace.
 * RU: Проверить front и номер вывода, не только AS3 trace. */
bool pixel(FVM_Context *context, unsigned char red, unsigned char green, unsigned char blue, unsigned long serial)
{
    const unsigned char expected[] = {red,green,blue,255, 0,0,255,255, 0,0,255,255, 0,0,255,255};
    unsigned char pixels[sizeof(expected)];
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    return fvm_stage3d_info(context, 0, &info) == FVM_OK &&
        info.width == 2 && info.height == 2 && info.present_id == serial &&
        fvm_stage3d_readback(context, 0, pixels, sizeof(pixels)) == FVM_OK &&
        std::memcmp(pixels, expected, sizeof(expected)) == 0;
}


/* EN: Verify actual placed front pixels, padding, hidden/no-op and rollback.
 * RU: Проверить размещённые front-пиксели, padding, скрытие и откат. */
bool composite(FVM_Context *context, int offset_x, int offset_y, bool visible)
{
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    FVM_Affine invalid = identity;
    invalid.xx = 0;
    unsigned char actual[80];
    unsigned char expected[80];
    unsigned char front[16];
    std::memset(actual, 127, sizeof(actual));
    std::memcpy(expected, actual, sizeof(actual));
    FVM_RasterSurface target;
    target.pixels = actual;
    target.width = 4;
    target.height = 4;
    target.stride = 20;
    if (fvm_stage3d_readback(context, 0, front, sizeof(front)) != FVM_OK ||
        fvm_stage3d_composite(context, &target, &invalid) != FVM_INVALID_ARGUMENT ||
        std::memcmp(actual, expected, sizeof(actual)))
    {
        return false;
    }
    if (visible)
    {
        for (int y = 0; y < 2; ++y)
        {
            for (int x = 0; x < 2; ++x)
            {
                const int dx = x + offset_x, dy = y + offset_y;
                if (dx >= 0 && dx < 4 && dy >= 0 && dy < 4)
                {
                    std::memcpy(expected + dy * 20 + dx * 4, front + y * 8 + x * 4, 4);
                }
            }
        }
    }
    if (fvm_stage3d_composite(context, &target, &identity) != FVM_OK ||
        std::memcmp(actual, expected, sizeof(actual)))
    {
        return false;
    }
    /* EN: Scale the same stage by two; nearest pixel centers repeat samples.
     * RU: Удвоить масштаб Stage; nearest в центрах повторяет выборки. */
    const FVM_Affine scaled = {2, 0, 0, 2, 0, 0};
    std::memset(actual, 127, sizeof(actual));
    std::memcpy(expected, actual, sizeof(actual));
    if (visible)
    {
        for (int y = 0; y < 4; ++y)
        {
            for (int x = 0; x < 4; ++x)
            {
                const int sx = x / 2 - offset_x, sy = y / 2 - offset_y;
                if (sx >= 0 && sx < 2 && sy >= 0 && sy < 2)
                {
                    std::memcpy(expected + y * 20 + x * 4, front + sy * 8 + sx * 4, 4);
                }
            }
        }
    }
    return fvm_stage3d_composite(context, &target, &scaled) == FVM_OK &&
        !std::memcmp(actual, expected, sizeof(actual));
}


/* EN: D24S8 is an owner-local back attachment, not part of RGBA readback.
 * RU: D24S8 — локальная back-поверхность, не часть RGBA readback. */
bool depth(FVM_Context *context)
{
    const unsigned char expected[] = {0,0,0x40,164, 255,255,255,91, 255,255,255,91, 255,255,255,91};
    unsigned char actual[sizeof(expected)];
    return fvm_graphics_device_read_reference_depth(fvm_avm2::stage3d_device(context, 0),
        actual, sizeof(actual)) == FVM_OK && !std::memcmp(expected, actual, sizeof(expected));
}


/* EN: Scope is still live without a guest local reference after collection.
 * The 4x4 D24S8 is separate from unchanged 2x2 presented front.
 * RU: Область жива после GC без локальной ссылки гостя. D24S8 4x4
 * отдельна от прежнего front 2x2. */
bool target_scope(FVM_Context *context)
{
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, 0);
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned char attachment[64];
    return fvm_graphics_device_render_size(device, &width, &height) == FVM_OK &&
        width == 4 && height == 4 &&
        fvm_graphics_device_read_reference_depth(device, attachment, sizeof(attachment)) == FVM_OK &&
        attachment[0] == 255 && attachment[1] == 255 && attachment[2] == 191 && attachment[3] == 3;
}


/* EN: Eight asynchronous context events execute between explicit collections.
 * RU: Восемь отложенных событий контекста выполняются между явными GC. */
bool run(FVM_Runtime *runtime, const Bytes &film, FVM_AVM2ApiProfile profile,
    FVM_ExecutionMode mode, bool allowed, const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result result = ok ? first_frame(film, output, context) : FVM_ERROR;
    if (allowed)
    {
        ok = ok && result == FVM_OK && output.lines.size() == 1 &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 2 && pixel(context, 255, 0, 0, 1) && composite(context, 1, 1, true) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 3 && pixel(context, 0, 255, 255, 2) && composite(context, 1, 1, false) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 4 && pixel(context, 0, 255, 0, 3) && depth(context) && composite(context, -1, 0, true) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 5 && pixel(context, 23, 69, 103, 4) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 6 && pixel(context, 23, 69, 103, 5) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 7 && pixel(context, 0, 255, 0, 6) &&
            fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == 8 && pixel(context, 0, 255, 0, 6) && target_scope(context) && composite(context, -1, 0, true) &&
            fvm_gc_collect(context, 0) == FVM_OK && target_scope(context) &&
            fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines == expected && pixel(context, 0, 255, 0, 7) &&
            !fvm_graphics_device_has_reference_depth(fvm_avm2::stage3d_device(context, 0)) &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                stats.interpreter_entries && !stats.native_entries);
    }
    else
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            !stats.native_entries && !stats.interpreter_entries && !stats.fallbacks;
    }
    if (allowed && ok)
    {
        std::puts("Stage3D composition front, placement, visibility, padding and rollback: PASS");
    }
    std::printf("Stage3DDraw SWF %u profile %d engine %d: %s native=%lu fallback=%lu\n",
        static_cast<unsigned int>(film[3]), profile, mode, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0),
        static_cast<unsigned long>(ok ? stats.fallbacks : 0));
    if (!ok)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}

/* EN: Compare each active front with a uniform straight-alpha color.
 * RU: Сверить каждый активный front с однородным цветом straight-alpha. */
bool plane_color(FVM_Context *context, unsigned int index, unsigned char red,
    unsigned char green, unsigned char blue, unsigned char alpha)
{
    const unsigned char expected[] = {red, green, blue, alpha};
    unsigned char data[16];
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    if (fvm_stage3d_info(context, index, &info) != FVM_OK || info.width != 2 ||
        info.height != 2 || info.present_id != 1 ||
        fvm_stage3d_readback(context, index, data, sizeof(data)) != FVM_OK)
    {
        return false;
    }
    for (unsigned int pixel = 0; pixel < 4; ++pixel)
    {
        if (std::memcmp(data + pixel * 4U, expected, 4))
        {
            return false;
        }
    }
    return true;
}


/* EN: Verify exact overlapping pixels on a padded two-row raster.
 * RU: Сверить точные пиксели пересечения на растре с padding. */
bool planes_pixels(FVM_Context *context, const unsigned char (&row)[12])
{
    unsigned char actual[32];
    unsigned char expected[32];
    const unsigned char background[] = {0,0,0,255};
    const FVM_Affine view = {1,0,0,1,0,0};
    FVM_RasterSurface target = {actual, 3, 2, 16};
    std::memset(actual, 97, sizeof(actual));
    std::memset(expected, 97, sizeof(expected));
    for (unsigned int y = 0; y < 2; ++y)
    {
        std::memcpy(expected + y * 16U, row, sizeof(row));
        for (unsigned int x = 0; x < 3; ++x)
        {
            std::memcpy(actual + y * 16U + x * 4U, background, 4);
        }
    }
    return fvm_stage3d_composite(context, &target, &view) == FVM_OK &&
        std::memcmp(actual, expected, sizeof(actual)) == 0;
}


/* [GC:] EN: Execute independent AS3 planes, fair requests, host alpha policy,
 * retirement and recreation across GC in interpreter and real native JIT.
 * RU: Независимые AS3-слои, справедливая очередь, режим альфы, удаление и
 * пересоздание после GC в интерпретаторе и настоящем JIT. */
bool run_planes(FVM_Runtime *runtime, const Bytes &film, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    Trace output;
    unsigned int count = 99;
    int alpha = -1;
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    const unsigned char blue[] = {0,0,255,255, 0,0,255,255, 0,0,0,255};
    const unsigned char opaque[] = {0,0,255,255, 255,0,0,255, 255,0,0,255};
    const unsigned char over[] = {0,0,255,255, 128,0,127,255, 128,0,0,255};
    const unsigned char green[] = {0,0,255,255, 0,255,0,255, 0,255,0,255};
    const unsigned char black[] = {0,0,0,255, 0,0,0,255, 0,0,0,255};
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_stage3d_get_config(context, &count, &alpha) == FVM_OK &&
        count == FVM_STAGE3D_DEFAULT_PLANES && alpha == 0 &&
        fvm_stage3d_configure(context, FVM_STAGE3D_MAX_PLANES + 1U, 0) == FVM_INVALID_ARGUMENT &&
        fvm_stage3d_configure(context, 2, 2) == FVM_INVALID_ARGUMENT &&
        fvm_stage3d_configure(context, FVM_STAGE3D_MAX_PLANES, 0) == FVM_OK &&
        fvm_stage3d_get_config(context, &count, &alpha) == FVM_OK &&
        count == FVM_STAGE3D_MAX_PLANES && alpha == 0 &&
        fvm_stage3d_configure(context, 2, 0) == FVM_OK &&
        fvm_stage_video_configure(context, 1) == FVM_OK &&
        first_frame(film, output, context) == FVM_OK &&
        output.lines.size() == 1 && output.lines[0] == "planes pending 2 true" &&
        fvm_stage3d_info(context, 1, &info) == FVM_NOT_FOUND &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 2 && output.lines[1] == "plane zero" &&
        plane_color(context, 0, 0, 0, 255, 255) && planes_pixels(context, blue) &&
        fvm_stage3d_info(context, 1, &info) == FVM_NOT_FOUND &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 3 && output.lines[2] == "plane one 1" &&
        plane_color(context, 0, 0, 0, 255, 255) &&
        plane_color(context, 1, 255, 0, 0, 128) && planes_pixels(context, opaque) &&
        fvm_avm2::stage3d_device(context, 0) != fvm_avm2::stage3d_device(context, 1) &&
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
        avm2_stage_frame_test::video_layer(context) && avm2_stage_frame_test::full_frame(context, output.root, 1, false) &&
        avm2_stage_frame_test::full_frame(context, output.root, 2, false) &&
#endif
        fvm_stage3d_configure(context, 2, 1) == FVM_OK && planes_pixels(context, over) &&
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
        avm2_stage_frame_test::full_frame(context, output.root, 1, true) && avm2_stage_frame_test::full_frame(context, output.root, 2, true) &&
#endif
        plane_color(context, 1, 255, 0, 0, 128) &&
        fvm_stage3d_configure(context, 1, 1) == FVM_OK && planes_pixels(context, blue) &&
        fvm_stage3d_info(context, 1, &info) == FVM_INVALID_ARGUMENT &&
        fvm_stage3d_configure(context, 2, 1) == FVM_OK &&
        fvm_stage3d_info(context, 1, &info) == FVM_NOT_FOUND &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 4 && output.lines[3] == "planes retired 2" &&
        planes_pixels(context, blue) &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 5 && output.lines[4] == "plane one 2" &&
        plane_color(context, 1, 0, 255, 0, 255) && planes_pixels(context, green) &&
        fvm_stage3d_configure(context, 0, 0) == FVM_OK && planes_pixels(context, black) &&
        fvm_stage3d_get_config(context, &count, &alpha) == FVM_OK && count == 0 && alpha == 0 &&
        fvm_gc_collect(context, 0) == FVM_OK;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    ok = ok && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    if (ok)
    {
        std::printf("Stage frame video, 3D, HUD and resize engine %d: PASS\n", mode);
    }
#endif
    std::printf("Stage3D multi-plane engine %d: %s native=%lu fallback=%lu\n",
        mode, ok ? "PASS" : "FAIL", static_cast<unsigned long>(ok ? stats.native_entries : 0),
        static_cast<unsigned long>(ok ? stats.fallbacks : 0));
    if (!ok)
    {
        for (size_t line = 0; line < output.lines.size(); ++line)
        {
            std::fprintf(stderr, "%s\n", output.lines[line].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}

/* [GC:] EN: Repeatedly lose only the second plane while its RTT/D24S8 lease
 * is active. The first plane remains attached and the third is never created.
 * RU: Многократно терять только второй слой при активных RTT/D24S8.
 * Первый слой сохраняется, третий ни разу не создаётся. */
bool run_plane_loss(FVM_Runtime *runtime, const Bytes &film, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    Trace output;
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    const unsigned char lower[] = {0,0,255,255, 0,0,255,255, 0,0,0,255};
    const unsigned char both[] = {0,0,255,255, 255,0,0,255, 255,0,0,255};
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_stage3d_configure(context, 3, 0) == FVM_OK &&
        first_frame(film, output, context) == FVM_OK &&
        output.lines.size() == 1 && output.lines[0] == "loss pending" &&
        fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 2 && output.lines[1] == "loss lower" &&
        plane_color(context, 0, 0, 0, 255, 255) && planes_pixels(context, lower) &&
        fvm_stage_prepare_render(context) == FVM_OK &&
        output.lines.size() == 3 && output.lines[2] == "loss upper 0" &&
        plane_color(context, 1, 255, 0, 0, 255) && planes_pixels(context, both) &&
        fvm_stage3d_info(context, 1, &info) == FVM_OK;
    /* EN: Equal live resource accounting across generations, not pointer identity.
     * RU: Равный учёт живых ресурсов поколений, не равенство адресов. */
    const size_t bytes = ok ? info.used_bytes : 0;
    const unsigned int buffers = ok ? info.buffers : 0;
    FVM_GraphicsDevice *persistent = ok ? fvm_avm2::stage3d_device(context, 0) : 0;
    const unsigned int cycles = 16;
    for (unsigned int cycle = 0; ok && cycle < cycles; ++cycle)
    {
        FVM_GraphicsDevice *upper = fvm_avm2::stage3d_device(context, 1);
        unsigned int width = 0, height = 0;
        unsigned char depth[64];
        int redraw = 0;
        const size_t lines = output.lines.size();
        ok = upper && upper != persistent && bytes && buffers &&
            fvm_graphics_device_render_size(upper, &width, &height) == FVM_OK &&
            width == 4 && height == 4 &&
            fvm_graphics_device_read_reference_depth(upper, depth, sizeof(depth)) == FVM_OK &&
            depth[3] == 7 &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_stage_take_update(context, &redraw) == FVM_OK &&
            fvm_stage3d_lose(context, 1) == FVM_OK &&
            fvm_stage3d_info(context, 1, &info) == FVM_NOT_FOUND &&
            fvm_stage3d_lose(context, 1) == FVM_NOT_FOUND &&
            fvm_stage3d_lose(context, 2) == FVM_NOT_FOUND &&
            fvm_stage_get_update(context, &redraw) == FVM_OK && redraw &&
            fvm_avm2::stage3d_device(context, 0) == persistent &&
            plane_color(context, 0, 0, 0, 255, 255) &&
            planes_pixels(context, lower) &&
            fvm_gc_collect(context, 0) == FVM_OK &&
            fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == lines + 1 && output.lines[lines] == "loss upper 2" &&
            fvm_stage3d_info(context, 2, &info) == FVM_NOT_FOUND &&
            fvm_stage3d_info(context, 1, &info) == FVM_OK &&
            info.used_bytes == bytes && info.buffers == buffers &&
            plane_color(context, 1, 255, 0, 0, 255) &&
            plane_color(context, 0, 0, 0, 255, 255) && planes_pixels(context, both) &&
            fvm_stage_prepare_render(context) == FVM_OK &&
            output.lines.size() == lines + 1;
        if (!ok)
        {
            std::fprintf(stderr, "Stage3D repeated loss cycle %u failed\n", cycle);
        }
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    ok = ok && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries) &&
        /* EN: Reload with active leases, then assert no front survives.
         * RU: Перезагрузить с активными областями; ни одного старого front. */
        fvm_load_memory(context, &film[0], film.size()) == FVM_OK &&
        fvm_stage3d_info(context, 0, &info) == FVM_NOT_FOUND &&
        fvm_stage3d_info(context, 1, &info) == FVM_NOT_FOUND &&
        fvm_gc_collect(context, 0) == FVM_OK;
    std::printf("Stage3D repeated RTT loss engine %d: %s cycles=%u native=%lu fallback=%lu\n",
        mode, ok ? "PASS" : "FAIL", cycles, static_cast<unsigned long>(ok ? stats.native_entries : 0),
        static_cast<unsigned long>(ok ? stats.fallbacks : 0));
    if (!ok)
    {
        for (size_t line = 0; line < output.lines.size(); ++line)
        {
            std::fprintf(stderr, "%s\n", output.lines[line].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}

}


/* EN: Shared ASC test protocol; gate SWF12/13 and seven API profiles.
 * RU: Общий протокол ASC; допуск SWF12/13 и семи профилей. */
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
    const std::istreambuf_iterator<char> start(input);
    Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream reference(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(reference, line))
    {
        expected.push_back(line);
    }
    /* EN: Pending plus eight events, including targets and post-GC.
     * Report fixture preflight failures separately from VM execution.
     * RU: Pending и восемь событий, включая цели и проверку после GC.
     * Ошибки проверки фикстуры отделять от выполнения VM. */
    if (film.size() < 8 || film[0] != 'F' || film[3] != 13 || expected.size() != 9)
    {
        std::fprintf(stderr, "Stage3DDraw invalid SWF13 fixture or trace count: %lu bytes, %lu lines (expected 9)\n",
            static_cast<unsigned long>(film.size()), static_cast<unsigned long>(expected.size()));
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        std::fprintf(stderr, "Stage3DDraw runtime initialization failed\n");
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2,
        FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    bool ok = true;
    for (unsigned char version = 12; version <= 13; ++version)
    {
        film[3] = version;
        for (size_t i = 0; i < sizeof(profiles) / sizeof(*profiles); ++i)
        {
            const bool allowed = version == 13 &&
                (profiles[i] == FVM_AVM2_API_AUTO || profiles[i] == FVM_AVM2_API_FP11_0);
            ok = run(runtime, film, profiles[i], FVM_EXECUTION_INTERPRETER, allowed, expected) && ok;
            if (fvm_jit_available())
            {
                ok = run(runtime, film, profiles[i], FVM_EXECUTION_JIT, allowed, expected) && ok;
            }
        }
    }
    film[3] = 13;
    ok = run_planes(runtime, film, FVM_EXECUTION_INTERPRETER) && ok;
    ok = run_plane_loss(runtime, film, FVM_EXECUTION_INTERPRETER) && ok;
    if (fvm_jit_available())
    {
        ok = run_planes(runtime, film, FVM_EXECUTION_JIT) && ok;
        ok = run_plane_loss(runtime, film, FVM_EXECUTION_JIT) && ok;
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
