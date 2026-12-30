/* Copyright (c) 2026 bhgv
 * EN: Execute source-built SWF13 Stage3D, inspect actual RGBA8 and lifecycle
 * through the owner C API, and require native JIT entries with zero fallback.
 * RU: Исполнить собранный из исходников SWF13 Stage3D, проверить RGBA8
 * и жизненный цикл через C API владельца; требовать JIT без fallback.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d_renderer.h"
#include "flashvm/graphics_vertex.h"
#include "../src/avm2/stage3d_objects.hpp"
#include "../src/capi/graphics_device_internal.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Read an owned SWF image from path.
 * RU: Прочитать собственный образ SWF из path. */
Bytes read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return Bytes(start, std::istreambuf_iterator<char>());
}


/* EN: Check the real native program pair by evaluating its two uploaded
 * stages. Count retained local resources and their byte budget, not trace.
 * RU: Проверить настоящую пару через вычисление обеих загруженных стадий.
 * Посчитать удерживаемые локальные ресурсы и бюджет, а не trace. */
bool programs(FVM_Context *context, unsigned int expected, unsigned long &bytes)
{
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, 0);
    if (!device)
    {
        return false;
    }
    unsigned int found = 0;
    for (unsigned int i = 0; i < device->config.buffer_limit; ++i)
    {
        const DeviceBuffer &entry = device->buffers[i];
        if (!entry.token || !entry.local)
        {
            continue;
        }
        FVM_GraphicsHandle program;
        program.owner = device;
        program.token = entry.token;
        FVM_GraphicsShaderInputs input;
        FVM_GraphicsShaderOutputs output;
        std::memset(&input, 0, sizeof(input));
        std::memset(&output, 0, sizeof(output));
        input.struct_size = sizeof(input);
        output.struct_size = sizeof(output);
        input.constants[0][0] = 0.25f;
        input.constants[0][1] = 0.5f;
        input.constants[0][2] = 0.75f;
        input.constants[0][3] = 1.0f;
        for (int stage = 0; stage <= 1; ++stage)
        {
            if (fvm_graphics_program_run(device, program,
                static_cast<FVM_GraphicsShaderStage>(stage), &input, &output) != FVM_OK ||
                output.discarded || std::memcmp(output.output, input.constants[0], sizeof(output.output)))
            {
                return false;
            }
        }
        bytes += static_cast<unsigned long>(entry.bytes);
        ++found;
    }
    if (found != expected)
    {
        return false;
    }
    FVM_GraphicsHandle bound;
    if (!expected)
    {
        /* EN: New device or explicit disposal cleared selection and banks.
         * RU: Новое устройство или явное удаление сняло выбор и банки. */
        const float zero[4] = {0, 0, 0, 0};
        return fvm_graphics_program_get_bound(device, &bound) == FVM_NOT_FOUND &&
            !std::memcmp(device->vertex_constants[0], zero, sizeof(zero)) &&
            !std::memcmp(device->fragment_constants[0], zero, sizeof(zero));
    }
    const float vertex[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const float fragment[4] = {0.25f, 0.5f, 0.75f, 1};
    const float raw[16] = {1,2,3,4, 5,6,7,8, 9,10,11,12, 13,14,15,16};
    const float transpose[16] = {1,5,9,13, 2,6,10,14, 3,7,11,15, 4,8,12,16};
    if (fvm_graphics_program_get_bound(device, &bound) != FVM_OK ||
        std::memcmp(device->vertex_constants[0], vertex, sizeof(vertex)) ||
        std::memcmp(device->fragment_constants[0], fragment, sizeof(fragment)) ||
        std::memcmp(device->fragment_constants[27], vertex, sizeof(fragment)) ||
        std::memcmp(device->vertex_constants[4], raw, sizeof(raw)) ||
        std::memcmp(device->vertex_constants[8], transpose, sizeof(transpose)))
    {
        return false;
    }
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    std::memset(&input, 0, sizeof(input));
    std::memset(&output, 0, sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    /* EN: Run the real selected token after GC; caller constants are zero.
     * RU: Выполнить выбранный токен после GC; константы вызывающего нулевые. */
    return fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_VERTEX, &input, &output) == FVM_OK &&
        !std::memcmp(output.output, vertex, sizeof(output.output)) &&
        fvm_graphics_program_run_bound(device, FVM_GRAPHICS_SHADER_FRAGMENT, &input, &output) == FVM_OK &&
        !std::memcmp(output.output, fragment, sizeof(output.output));
}


/* EN: Validate a presented 4x3 surface including every pixel and present serial.
 * RU: Проверить показанную поверхность 4x3, каждый пиксель и номер показа. */
bool pixel(FVM_Context *context, unsigned char red, unsigned char green, unsigned char blue,
           unsigned long serial, unsigned int buffers, unsigned long bytes, unsigned int program_expected)
{
    if (!programs(context, program_expected, bytes))
    {
        return false;
    }
    buffers += program_expected;
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    unsigned char rgba[48] = {0};
    if (fvm_stage3d_info(context, 0, &info) != FVM_OK || info.width != 4 ||
        info.height != 3 || info.present_id != serial || info.used_bytes != 96 + bytes || info.buffers != buffers ||
        fvm_stage3d_readback(context, 0, rgba, sizeof(rgba)) != FVM_OK)
    {
        return false;
    }
    unsigned char short_buffer = 61;
    if (fvm_stage3d_readback(context, 0, &short_buffer, 1) != FVM_INVALID_ARGUMENT || short_buffer != 61)
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(rgba); i += 4)
    {
        if (rgba[i] != red || rgba[i + 1] != green || rgba[i + 2] != blue || rgba[i + 3] != 255)
        {
            return false;
        }
    }
    return true;
}


/* EN: Inspect the actual CPU provider, not a reconstruction from AS3 trace.
 * Invalid uploads, source mutations and temporary GC buffers must leave the
 * precise wire bytes and live resource count unchanged.
 * RU: Проверить настоящее CPU-хранилище, а не реконструкцию из trace.
 * Ошибки, изменения источника и GC временного буфера сохраняют точные байты. */
bool geometry(FVM_Context *context, bool index_expected)
{
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, 0);
    if (!device)
    {
        return false;
    }
    const unsigned char vertices[] = {
        0,0,0,63, 0,0,128,190, 0,0,192,63, 0,0,0,192, 0,0,80,64, 0,0,128,64
    };
    const unsigned char indices[] = {2,1, 1,0, 255,255, 2,0};
    unsigned int found_vertices = 0;
    unsigned int found_indices = 0;
    unsigned int found_temporary = 0;
    const unsigned char zero[16] = {0};
    for (unsigned int i = 0; i < device->config.buffer_limit; ++i)
    {
        const DeviceBuffer &entry = device->buffers[i];
        if (!entry.native || entry.texture.faces)
        {
            continue;
        }
        if (entry.kind == FVM_GRAPHICS_BUFFER_VERTEX_F32 && entry.elements == 3 &&
            entry.components == 2 && entry.stride == 8 && entry.bytes == sizeof(vertices) &&
            std::memcmp(entry.native, vertices, sizeof(vertices)) == 0)
        {
            ++found_vertices;
        }
        else if (entry.kind == FVM_GRAPHICS_BUFFER_INDEX_U16 && entry.elements == 4 &&
                 entry.components == 1 && entry.stride == 2 && entry.bytes == sizeof(indices) &&
                 std::memcmp(entry.native, indices, sizeof(indices)) == 0)
        {
            ++found_indices;
        }
        else if (entry.kind == FVM_GRAPHICS_BUFFER_VERTEX_F32 && entry.elements == 1 &&
                 entry.components == 4 && entry.bytes == sizeof(zero) &&
                 std::memcmp(entry.native, zero, sizeof(zero)) == 0)
        {
            ++found_temporary;
        }
        else
        {
            return false;
        }
    }
    FVM_GraphicsVertexBinding binding;
    FVM_GraphicsShaderInputs input;
    std::memset(&input, 0, sizeof(input));
    input.struct_size = sizeof(input);
    binding.struct_size = sizeof(binding);
    /* EN: Check actual attribute values and state after GC. A disposed
     * wrapper in slots 3/4 must be absent; slot 7 survives only until unbound.
     * RU: Проверить настоящие значения после GC. Удалённая обёртка в 3/4
     * отсутствует; слот 7 живёт только до отвязки. */
    return found_vertices == 1 && found_indices == (index_expected ? 1U : 0U) &&
        found_temporary == (index_expected ? 1U : 0U) &&
        fvm_graphics_vertex_read(device, 1, index_expected ? 7U : 5U, &input) == FVM_OK &&
        input.attributes[0][0] == 1.5f && input.attributes[0][1] == -2.0f &&
        input.attributes[0][2] == 0.0f && input.attributes[0][3] == 1.0f &&
        input.attributes[1][0] == (index_expected ? -2.0f : 0.0f) &&
        input.attributes[2][2] == 192.0f / 255.0f && input.attributes[2][3] == 63.0f / 255.0f &&
        fvm_graphics_vertex_get_binding(device, 1, &binding) == (index_expected ? FVM_OK : FVM_NOT_FOUND) &&
        fvm_graphics_vertex_get_binding(device, 3, &binding) == FVM_NOT_FOUND &&
        fvm_graphics_vertex_get_binding(device, 4, &binding) == FVM_NOT_FOUND &&
        fvm_graphics_vertex_get_binding(device, 7, &binding) == (index_expected ? FVM_OK : FVM_NOT_FOUND) &&
        (!index_expected || (fvm_graphics_vertex_read(device, 0, 0x80U, &input) == FVM_OK &&
            input.attributes[7][0] == 0.0f && input.attributes[7][3] == 0.0f));
}


/* EN: Compare the actual native texture payload, including every untouched
 * mip/face byte. The original bitmap and byte array are modified by the movie.
 * RU: Сравнить настоящее хранилище текстур, включая каждый нетронутый
 * байт уровней и граней. Фильм изменяет исходные bitmap и ByteArray. */
bool textures(FVM_Context *context, bool cube_expected)
{
    const FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, 0);
    if (!device)
    {
        return false;
    }
    const unsigned char image[] = {
        0x12,0x34,0x56,0xff, 0x78,0x9a,0xbc,0xff,
        0x12,0x34,0x56,0xff, 0x12,0x34,0x56,0xff, 1,2,3,4
    };
    unsigned char cube[120] = {0};
    std::memcpy(cube + 40, image, 16);
    std::memcpy(cube + 116, image + 16, 4);
    unsigned int found_image = 0;
    unsigned int found_cube = 0;
    for (unsigned int i = 0; i < device->config.buffer_limit; ++i)
    {
        const DeviceBuffer &entry = device->buffers[i];
        if (!entry.native || !entry.texture.faces)
        {
            continue;
        }
        if (entry.texture.width != 2 || entry.texture.height != 2 ||
            entry.texture.levels != 2 || entry.texture.face_bytes != 20)
        {
            return false;
        }
        if (entry.texture.faces == 1 && entry.bytes == sizeof(image) &&
            std::memcmp(entry.native, image, sizeof(image)) == 0)
        {
            ++found_image;
        }
        else if (entry.texture.faces == 6 && entry.bytes == sizeof(cube) &&
                 std::memcmp(entry.native, cube, sizeof(cube)) == 0)
        {
            ++found_cube;
        }
        else
        {
            return false;
        }
    }
    return found_image == 1 && found_cube == (cube_expected ? 1U : 0U);
}


/* EN: No live device must leave the caller's info and pixel buffers unchanged.
 * RU: Без живого устройства info и пиксели вызывающего должны сохраняться. */
bool absent(FVM_Context *context)
{
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    info.width = 77;
    unsigned char rgba = 19;
    return fvm_stage3d_info(context, 0, &info) == FVM_NOT_FOUND && info.width == 77 &&
        fvm_stage3d_readback(context, 0, &rgba, 1) == FVM_NOT_FOUND && rgba == 19 &&
        fvm_stage3d_info(context, 1, &info) == FVM_INVALID_ARGUMENT;
}


/* EN: Execute one owner presentation and collect retained objects afterward.
 * RU: Выполнить один вывод владельца и собрать удерживаемые объекты после. */
bool render(FVM_Context *context, const Trace &output, size_t lines)
{
    return fvm_gc_collect(context, 0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK && output.lines.size() == lines;
}


/* EN: Exercise load gates or full lifecycle in a fresh context. All inputs are
 * borrowed; context is destroyed on every exit.
 * RU: Проверить допуск загрузки либо жизненный цикл в новом контексте.
 * Входы заимствованы; контекст удаляется при любом выходе. */
bool run(FVM_Runtime *runtime, const Bytes &film, FVM_AVM2ApiProfile profile,
         FVM_ExecutionMode mode, bool allowed, const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    Trace output;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_stage3d_set_renderer(context, FVM_STAGE3D_CPU) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    FVM_Result result = ok ? first_frame(film, output, context) : FVM_ERROR;
    if (allowed)
    {
        ok = ok && result == FVM_OK && output.lines.size() == 3 && absent(context) &&
            render(context, output, 7) && pixel(context, 255, 0, 0, 1, 5, 188, 2) && geometry(context, true) && textures(context, true) &&
            render(context, output, 9) && pixel(context, 0, 255, 0, 2, 2, 44, 1) && geometry(context, false) && textures(context, false) &&
            render(context, output, 11) && absent(context) &&
            render(context, output, 13) && pixel(context, 0, 0, 255, 1, 0, 0, 0) &&
            render(context, output, 15) && absent(context) &&
            render(context, output, 15) && output.lines == expected &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                stats.interpreter_entries && !stats.native_entries);
        if (ok)
        {
            /* EN: Reload a live context before disposal; no old plane is visible.
             * RU: Заменить фильм с живым контекстом до dispose; старой плоскости нет. */
            output.lines.clear();
            ok = first_frame(film, output, context) == FVM_OK &&
                render(context, output, 7) && pixel(context, 255, 0, 0, 1, 5, 188, 2) && geometry(context, true) && textures(context, true) &&
                fvm_load_memory(context, &film[0], film.size()) == FVM_OK && absent(context);
        }
    }
    else
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            !stats.native_entries && !stats.interpreter_entries;
    }
    std::printf("Stage3D SWF %u profile %d engine %d: %s native=%lu\n",
        static_cast<unsigned int>(film[3]), profile, mode, ok ? "PASS" : "FAIL",
        static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        std::fprintf(stderr, "result=%d, allowed=%d, lines=%lu\n", result, allowed,
            static_cast<unsigned long>(output.lines.size()));
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}

/* [GC:] EN: The real SWF keeps old buffers/programs/textures through a
 * host-forced loss, then receives the normal creation event and proves
 * stale-generation rejection. Exercise without modifying the guest trace.
 * RU: Реальный SWF удерживает буферы/программы/текстуры при потере от хоста,
 * получает обычное событие создания и проверяет старое поколение. */
bool run_host_loss(FVM_Runtime *runtime, const Bytes &film, FVM_ExecutionMode mode,
    const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    Trace output;
    int redraw = 0;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_stage3d_set_renderer(context, FVM_STAGE3D_CPU) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        first_frame(film, output, context) == FVM_OK &&
        output.lines.size() == 3 && absent(context) &&
        fvm_stage3d_lose(context, 1) == FVM_INVALID_ARGUMENT &&
        fvm_stage3d_lose(context, 0) == FVM_NOT_FOUND &&
        render(context, output, 7) && pixel(context, 255, 0, 0, 1, 5, 188, 2) &&
        geometry(context, true) && textures(context, true) &&
        render(context, output, 9) && pixel(context, 0, 255, 0, 2, 2, 44, 1) &&
        geometry(context, false) && textures(context, false) &&
        fvm_stage_take_update(context, &redraw) == FVM_OK &&
        fvm_stage3d_lose(context, 0) == FVM_OK && absent(context) &&
        fvm_stage_get_update(context, &redraw) == FVM_OK && redraw &&
        fvm_stage3d_lose(context, 0) == FVM_NOT_FOUND && output.lines.size() == 9 &&
        render(context, output, 11) && absent(context) &&
        render(context, output, 13) && pixel(context, 0, 0, 255, 1, 0, 0, 0) &&
        render(context, output, 15) && absent(context) &&
        render(context, output, 15) && output.lines == expected;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    ok = ok && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    std::printf("Stage3D host context loss engine %d: %s native=%lu fallback=%lu\n",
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

}


/* EN: Standard ASC runner; compile both optimization modes outside Git.
 * RU: Стандартный раннер ASC; собрать оба режима оптимизации вне Git. */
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
    Bytes film = read_file(argv[2]);
    std::ifstream reference(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(reference, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || film[0] != 'F' || film[3] != 13 || expected.size() != 15 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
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
    ok = run_host_loss(runtime, film, FVM_EXECUTION_INTERPRETER, expected) && ok;
    if (fvm_jit_available())
    {
        ok = run_host_loss(runtime, film, FVM_EXECUTION_JIT, expected) && ok;
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
