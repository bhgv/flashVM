/* Copyright (c) 2026 bhgv
 * EN: Drive the standalone SWF 9 model viewer with real pointer events, comparing
 * only the rendered viewport, never the buttons, captions or status text.
 * RU: Управлять отдельным просмотрщиком SWF 9 через события мыши и сверять
 * только пиксели области модели, исключив кнопки, подписи и строку состояния.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/mouse.h"
#include "flashvm/raster.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d_renderer.h"
#include "flashvm/standard_text.h"
#include <algorithm>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "SWF9 viewer:%d: %s\n", __LINE__, #test); return false; } } while (0)

namespace
{
using avm2_test::Bytes;
const unsigned int Width = 620;   /* Window width in pixels / Ширина окна в пикселях. */
const unsigned int Height = 438;  /* Window height / Высота окна. */
const unsigned int Left = 146;    /* Cropped viewport X / Начало области по X. */
const unsigned int Top = 54;      /* Cropped viewport Y / Начало области по Y. */
const unsigned int Columns = 328; /* Model width budget / Область модели по X. */
const unsigned int Rows = 319;    /* Model height budget / Область модели по Y. */


/* EN: Click centres in the authored viewer. A repeated frame has a named baseline.
 * RU: Координаты внутри кнопок. Для каждого повтора указан эталонный кадр. */
enum Shot
{
    Boat, Canvas, Smaller, Original, Larger, Limit, Lighthouse, Right, Back,
    Up, Level, LeftTurn, Edges, Solid, WireAgain, Reset, Triangle, Outline,
    TriangleReset, BoatAgain, Count
};



/* EN: One viewport observation. RU: Один контрольный кадр. */
struct Step
{
    const char *name; /* Diagnostic / Подпись. */
    int x;            /* Stage pixel X / Пиксель сцены X. */
    int y;            /* Stage pixel Y / Пиксель сцены Y. */
    Shot same;        /* Prior equal image or Count / Равный кадр или Count. */
};

const Step steps[Count] = {
    {"boat", 0, 0, Count},
    {"canvas", 310, 213, Boat},
    {"zoom out", 353, 409, Count},
    {"zoom in", 425, 409, Boat},
    {"maximum", 425, 409, Count},
    {"clamped", 425, 409, Larger},
    {"beacon", 185, 23, Count},
    {"right", 115, 409, Count},
    {"left", 42, 409, Lighthouse},
    {"up", 195, 409, Count},
    {"down", 270, 409, Lighthouse},
    {"left", 42, 409, Count},
    {"edges", 530, 23, Count},
    {"solid", 530, 23, LeftTurn},
    {"edges again", 530, 23, Edges},
    {"reset", 530, 409, Lighthouse},
    {"triangle", 324, 23, Count},
    {"triangle edges", 530, 23, Count},
    {"triangle reset", 530, 409, Triangle},
    {"boat again", 52, 23, Boat}
};


/* EN: Read both assets before invoking the VM. No generated artefacts are saved.
 * RU: Прочитать оба файла до старта VM. Результаты остаются в памяти. */
bool readFile(const char *path, Bytes &bytes)
{
    std::ifstream input(path, std::ios::binary);
    CHECK(input.is_open());
    bytes.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    return !input.bad() && !bytes.empty();
}


/* EN: Count high-contrast face and wire pixels separately from the dark grid.
 * RU: Считать яркие пиксели граней и рёбер отдельно от тёмной сетки фона. */
struct Frame
{
    Bytes rgba;         /* Packed pixels / Плотный массив пикселей. */
    unsigned int area;  /* Bright sample count / Светлые точки. */
    unsigned int cyan;  /* Wire pixels / Рёбра. */
    unsigned int gold;  /* Sail pixels / Парус. */
    unsigned int coral; /* Beacon stripe / Полоса маяка. */
};


/* EN: Take a fresh capture even if a click should leave the model unchanged.
 * RU: Перерисовать область и после щелчка, который не должен менять модель. */
bool render(FVM_Context *context, FVM_Object *root, Frame &frame)
{
    Bytes pixels(Width * Height * 4U, 0);
    FVM_RasterSurface surface = {&pixels[0], Width, Height, Width * 4U};
    CHECK(fvm_stage_prepare_render(context) == FVM_OK);
    CHECK(fvm_movieclip_render(context, root, &surface) == FVM_OK);
    // EN: A grid crossing outside the model sphere. Allow either side of a one-pixel stroke.
    // RU: Пересечение вне сферы модели. Учитывать обе стороны однопиксельной линии.
    const size_t paper = (67*Width+164)*4U;
    CHECK(pixels[paper] == 0x10 && pixels[paper+1] == 0x23 && pixels[paper+2] == 0x38);
    CHECK(pixels[paper+4] > pixels[paper] || pixels[paper+8] > pixels[paper]);
    CHECK(pixels[paper+Width*4U] > pixels[paper] || pixels[paper+Width*8U] > pixels[paper]);
    frame.rgba.resize(Rows * Columns * 4U);
    for (unsigned int y = 0; y < Rows; ++y)
    {
        const size_t start = ((y+Top)*Width+Left)*4U;
        std::memcpy(&frame.rgba[y*Columns*4U], &pixels[start], Columns*4U);
    }
    frame.area = 0;
    frame.cyan = 0;
    frame.gold = 0;
    frame.coral = 0;
    for (size_t i = 0; i < frame.rgba.size(); i+=4)
    {
        const unsigned int r = frame.rgba[i];
        const unsigned int g = frame.rgba[i+1];
        const unsigned int b = frame.rgba[i+2];
        CHECK(frame.rgba[i+3] == 255);
        if (r > 80 || g > 90 || b > 90)
        {
            ++frame.area;
        }
        if (r < 140 && g > 200 && b > 210)
        {
            ++frame.cyan;
        }
        if (r > 150 && g > 100 && r > g && g > 2*b)
        {
            ++frame.gold;
        }
        if (r > 125 && r > 2*g && g > b)
        {
            ++frame.coral;
        }
    }
    return true;
}


/* EN: Compare RGBA tuples, including antialiased edge coverage.
 * RU: Сверить пиксели RGBA, включая сглаженные края. */
unsigned int difference(const Frame &a, const Frame &b)
{
    unsigned int changed = 0;
    for (size_t i = 0; i < a.rgba.size(); i += 4)
    {
        if (std::memcmp(&a.rgba[i], &b.rgba[i], 4))
        {
            ++changed;
        }
    }
    return changed;
}


/* EN: Verify semantic changes in addition to equality between engines.
 * RU: Проверить смысл изменений помимо совпадения движков. */
bool inspect(const Frame *frames)
{
    CHECK(frames[Boat].area > 10000 && frames[Boat].gold > 2000);
    CHECK(frames[Smaller].area * 10 < frames[Boat].area * 9);
    CHECK(frames[Larger].area * 10 > frames[Boat].area * 11);
    CHECK(frames[Lighthouse].coral > 1000 && difference(frames[Boat], frames[Lighthouse]) > 12000);
    CHECK(difference(frames[Right], frames[LeftTurn]) > 3000);
    CHECK(difference(frames[Up], frames[Right]) > 3000);
    CHECK(frames[Edges].cyan > 1000 && frames[Edges].area < frames[LeftTurn].area);
    CHECK(frames[Triangle].gold > 12000 && frames[Triangle].gold * 10 > frames[Triangle].area * 9);
    CHECK(frames[Outline].area > 200 && frames[Outline].area < 2000 && !frames[Outline].gold);
    const size_t centre = ((213-Top)*Columns + 310-Left)*4U;
    CHECK(frames[Triangle].rgba[centre] > 170 && frames[Triangle].rgba[centre+1] > 120);
    CHECK(frames[Outline].rgba[centre] < 40 && frames[Outline].rgba[centre+1] < 70);
    return true;
}


/* EN: In CPU mode select the beacon and its edges. Time the same orbit
 * after warmup, separating event handling from full headless composition.
 * Accept older movies using vector outlines for side-by-side measurements.
 * RU: На CPU выбрать маяк и каркас. После прогрева измерить поворот
 * отдельно от полной композиции без окна. Допустить сравнение со старыми
 * роликами, где каркас рисуется векторным способом. */
bool measure_wire(FVM_Context *context, FVM_Object *root, FVM_ExecutionMode mode)
{
    const Shot buttons[] = {Lighthouse, Edges};
    for (size_t i = 0; i < 2; ++i)
    {
        const Step &step = steps[buttons[i]];
        CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, step.x, step.y) == FVM_OK);
        CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, step.x, step.y) == FVM_OK);
        CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, step.x, step.y) == FVM_OK);
    }
    const int warmup = 3;
    const int samples = 15;
    double event[samples];
    double frame[samples];
    Frame image;
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 300, 210) == FVM_OK);
    for (int i = -warmup; i < samples; ++i)
    {
        const std::clock_t begin = std::clock();
        CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 306+(i+warmup)*6, 210) == FVM_OK);
        const std::clock_t drawn = std::clock();
        CHECK(render(context, root, image) && image.cyan > 500);
        const std::clock_t end = std::clock();
        CHECK(begin != static_cast<std::clock_t>(-1) && drawn >= begin && end >= drawn);
        if (i >= 0)
        {
            event[i] = 1000.0*(drawn-begin)/CLOCKS_PER_SEC;
            frame[i] = 1000.0*(end-begin)/CLOCKS_PER_SEC;
        }
    }
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 408, 210) == FVM_OK);
    std::sort(event, event+samples);
    std::sort(frame, frame+samples);
    std::printf("%s beacon orbit, %d samples, median process CPU ms: event %.3f, event+capture %.3f\n",
        mode == FVM_EXECUTION_JIT ? "JIT" : "INT", samples, event[samples/2], frame[samples/2]);
    return true;
}


/* EN: Exercise the same SWF and all controls in both engines, without JIT fallback.
 * RU: Проверить один SWF и все кнопки в обоих движках без отката из JIT. */
bool play(FVM_Context *context, FVM_ExecutionMode mode, const Bytes &font, const Bytes &movie,
          avm2_test::Trace &trace, Frame *frames, const Frame *reference, bool gl, bool measure)
{
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_standard_text_register_font(context, "Mono", &font[0], font.size(), 0) == FVM_OK);
    FVM_Stage3DRendererInfo info = {};
    info.struct_size = sizeof(info);
    info.cpu_draws = 47;
    CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_NOT_FOUND && info.cpu_draws == 47);
    CHECK(fvm_stage3d_set_renderer(context, gl ? FVM_STAGE3D_ALLOW_SOFTWARE_GL : FVM_STAGE3D_CPU) == FVM_OK);
    CHECK(avm2_test::first_frame(movie, trace, context) == FVM_OK && trace.root);
    CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK);
    std::printf("Mesh: %s (%s) GL=%lu CPU=%lu\n", info.renderer, info.status, info.gles_draws, info.cpu_draws);
    CHECK(gl ? (info.gles && info.gles_draws == 1) : (!info.gles && info.cpu_draws == 1));
    if (measure)
    {
        return measure_wire(context, trace.root, mode);
    }
    for (int i = 0; i < Count; ++i)
    {
        const Step &step = steps[i];
        const bool wire_step = i == Edges || i == WireAgain || i == Outline;
        if (wire_step || i == Limit)
        {
            CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK);
        }
        const unsigned long before = info.gles_draws;
        const unsigned long cpu_before = info.cpu_draws;
        if (i != Boat)
        {
            CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, step.x, step.y) == FVM_OK);
            CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, step.x, step.y) == FVM_OK);
            CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, step.x, step.y) == FVM_OK);
        }
        // [GC:] EN: Keep the scene alive only through SWF roots. RU: Сцену удерживают корни SWF.
        if (i == WireAgain || i == Triangle)
        {
            CHECK(fvm_gc_collect(context, 0) == FVM_OK);
        }
        if (wire_step)
        {
            CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK);
            CHECK(info.gles_draws == before + (gl ? 1UL : 0UL));
            CHECK(info.cpu_draws == cpu_before + (gl ? 0UL : 1UL));
        }
        if (i == Limit)
        {
            CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK);
            CHECK(info.gles_draws == before && info.cpu_draws == cpu_before);
        }
        CHECK(render(context, trace.root, frames[i]));
        const unsigned int delta = i ? difference(frames[i], frames[i-1]) : 0;
        std::printf("%s %-16s area=%u changed=%u\n", reference ? "JIT" : "INT", step.name, frames[i].area, delta);
        if (step.same != Count)
        {
            CHECK(frames[i].rgba == frames[step.same].rgba);
        }
        else if (i)
        {
            CHECK(delta > 1000);
        }
        if (reference)
        {
            CHECK(frames[i].rgba == reference[i].rgba);
        }
    }
    // EN/RU: Independent real pointer gestures after the toolbar tests / реальные жесты.
    Frame orbit, scaled, panned, restored;
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 300, 210) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 350, 235) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 350, 235) == FVM_OK);
    CHECK(render(context, trace.root, orbit) && difference(orbit, frames[Count-1]) > 2000);
    CHECK(fvm_input_dispatch_mouse_wheel(context, 2, 310, 213) == FVM_OK);
    CHECK(render(context, trace.root, scaled) && difference(scaled, orbit) > 2000);
    CHECK(fvm_input_dispatch_middle_pointer(context, FVM_MOUSE_EVENT_DOWN, 300, 210) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 350, 235) == FVM_OK);
    CHECK(fvm_input_dispatch_middle_pointer(context, FVM_MOUSE_EVENT_UP, 350, 235) == FVM_OK);
    CHECK(render(context, trace.root, panned) && difference(panned, scaled) > 2000);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 530, 409) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 530, 409) == FVM_OK);
    CHECK(render(context, trace.root, restored) && restored.rgba == frames[Boat].rgba);
    CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK);
    CHECK(gl ? (info.gles_draws >= 17 && !info.cpu_draws) : (info.cpu_draws >= 17 && !info.gles_draws));
    // EN: Reuse the same SWF and mesh after changing the default, forcing a fresh draw.
    // RU: Оставить SWF и сетку после изменения режима и вызвать перерисовку.
    CHECK(fvm_stage3d_set_renderer(context, FVM_STAGE3D_CPU) == FVM_OK);
    const unsigned long previous = info.cpu_draws;
    CHECK(fvm_input_dispatch_mouse_wheel(context, 1, 310, 213) == FVM_OK);
    CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK);
    CHECK(!info.gles && info.policy == FVM_STAGE3D_CPU && info.cpu_draws == previous+1);
    std::puts("PASS LMB orbit, wheel zoom, middle pan, reset, CPU redraw");
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(context, &stats) == FVM_OK);
    if (mode == FVM_EXECUTION_JIT)
    {
        CHECK(stats.native_entries && !stats.fallbacks);
    }
    else
    {
        CHECK(stats.interpreter_entries && !stats.native_entries);
    }
    return inspect(frames);
}


/* EN: Leave the callback state alive until its VM context is destroyed.
 * RU: Сохранить состояние обратного вызова до уничтожения контекста VM. */
bool verify(FVM_Runtime *runtime, const Bytes &font, const Bytes &movie, bool gl, bool measure)
{
    Frame interpreted[Count];
    Frame compiled[Count];
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    for (int i = 0; i < 2; ++i)
    {
        FVM_Context *context = 0;
        avm2_test::Trace trace;
        CHECK(fvm_context_create(runtime, &context) == FVM_OK);
        const bool ok = play(context, modes[i], font, movie, trace,
                             i ? compiled : interpreted, i ? interpreted : 0, gl, measure);
        fvm_context_destroy(context);
        CHECK(ok);
    }
    return true;
}
}


/* EN: The optional desktop compiler supplies FONT and SWF outside standard CTest runs.
 * RU: Шрифт и SWF передаются отдельно от стандартного запуска CTest. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    const bool measure = argc == 4 && !std::strcmp(argv[1], "--wire-bench");
    if (argc != 4 || (!measure && std::strcmp(argv[1], "--viewer") && std::strcmp(argv[1], "--viewer-gl")))
    {
        std::fprintf(stderr, "usage: %s --viewer|--viewer-gl|--wire-bench FONT SWF\n", argv[0]);
        return EXIT_FAILURE;
    }
    Bytes font;
    Bytes movie;
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!readFile(argv[2], font) || !readFile(argv[3], movie) ||
        movie.size() < 8 || movie[3] != 9 || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool ok = verify(runtime, font, movie, !std::strcmp(argv[1], "--viewer-gl"), measure);
    fvm_runtime_destroy(runtime);
    if (ok && !measure)
    {
        std::printf("PASS SWF9 viewer: %d viewport comparisons, interpreter and native JIT\n", Count);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
