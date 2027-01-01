/* Copyright (c) 2026 bhgv
 * EN: Verify SMD frame stepping, IK and camera gestures using real FlashVM input.
 * RU: Проверить переходы между позами SMD, ИК и камеру через события FlashVM.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bitmap_smd_index.hpp"
#include "../src/core/runtime.hpp"
#include "../src/capi/graphics_acceleration.h"
#include "../ports/monotonic_port.h"
#include "flashvm/execution_mode.h"
#include "flashvm/keyboard.h"
#include "flashvm/mouse.h"
#include "flashvm/raster.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d_renderer.h"
#include "flashvm/standard_text.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

// EN: Keep every check active in release builds. RU: Оставить проверки включёнными и в выпуске.
#define CHECK(test)                                                                 \
    do                                                                              \
    {                                                                               \
        if (!(test))                                                                \
        {                                                                           \
            std::fprintf(stderr, "SWF9 rig viewer:%d: %s\n", __LINE__, #test);    \
            return false;                                                           \
        }                                                                           \
    } while (0)

namespace
{
/* EN: Force one bucket. Distinct joints and weights at coincident positions
 * must remain independent even when their hashes collide.
 * RU: Оставить одну ячейку. Совпадающие координаты при разных костях или
 * весах должны оставаться независимыми даже в случае коллизии. */
bool checked_smd_index()
{
    fvm_avm2::SmdPointIndex index(0);
    FvmBitmapSkin skin;
    FvmSkinPoint p = {};
    p.length = 2;
    p.links[1] = 1;
    CHECK(index.add(skin, p) == 0);
    CHECK(index.add(skin, p) == 0);
    p.links[0] = 1;
    CHECK(index.add(skin, p) == 1);
    p.length = 4;
    p.links[1] = p.links[3] = 0.5;
    CHECK(index.add(skin, p) == 2);
    p.links[1] = 0.75;
    p.links[3] = 0.25;
    CHECK(index.add(skin, p) == 3);
    p.rest[1] = 0.5;
    CHECK(index.add(skin, p) == 4);
    CHECK(index.add(skin, p) == 4 && skin.points.size() == 5);
    return true;
}


using avm2_test::Bytes;
const unsigned int Width = 620;   /* Window width in pixels / Ширина окна в пикселях. */
const unsigned int Height = 438;  /* Window height / Высота окна. */

/* EN: Compare both the actual skin and the overlay of pickable joints.
 * RU: Сверять и поверхность модели, и слой с доступными для захвата суставами. */
enum Shot
{
    Initial,     /* Bind pose / Исходная поза. */
    Skin,        /* Bind pose with bones hidden / Исходная модель без костей. */
    BetweenSkin, /* Interpolated quarter-time pose / Промежуточная поза. */
    BetweenReset, /* Return to time zero / Возврат к нулю. */
    RaisedSkin,  /* Next sample, skin only / Следующая поза без костей. */
    Raised,      /* Bones visible again / Скелет снова виден. */
    RaisedDrag,  /* IK over authored pose / ИК поверх записанной позы. */
    Restored,    /* Back one sample / Переход на кадр назад. */
    Dragged,     /* Wrist IK at rest / ИК кисти в исходной позе. */
    Reset,       /* Pose reset / Сброс позы. */
    Kick,        /* Foot IK / ИК стопы. */
    KickSkin,    /* Foot IK without bones / ИК стопы без скелета. */
    RestSkin,    /* Reset while bones hidden / Сброс при скрытом скелете. */
    Zoomed,      /* Wheel without Shift / Колесо без Shift. */
    CameraReset, /* Camera reset / Сброс камеры. */
    Count        /* Number of captures / Число кадров. */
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


/* EN: Capture the stage, then compare only model pixels, excluding toolbar and caption.
 * RU: Снять кадр сцены и сверять только область модели без панели и надписи. */
bool render(FVM_Context *context, FVM_Object *root, Bytes &pixels)
{
    pixels.assign(Width * Height * 4U, 0);
    FVM_RasterSurface surface = {&pixels[0], Width, Height, Width * 4U};
    CHECK(fvm_stage_prepare_render(context) == FVM_OK);
    CHECK(fvm_movieclip_render(context, root, &surface) == FVM_OK);
    return true;
}


/* EN: Count differing pixels in the specified horizontal band of the viewport.
 * RU: Подсчитать несовпавшие пиксели в заданной полосе области просмотра. */
unsigned int difference(const Bytes &a, const Bytes &b, unsigned int top = 54, unsigned int bottom = 372)
{
    unsigned int changed = 0;
    for (unsigned int y = top; y < bottom; ++y)
    {
        for (unsigned int x = 12; x < 608; ++x)
        {
            const size_t offset = (y * Width + x) * 4U;
            if (std::memcmp(&a[offset], &b[offset], 4))
            {
                ++changed;
            }
        }
    }
    return changed;
}


/* EN: Use physical pointer events for a drag or a click, without calling AS3 controls directly.
 * RU: Передать жест мыши через события указателя без прямого вызова методов AS3. */
bool gesture(FVM_Context *context, int x, int y, int endX, int endY)
{
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, x, y) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, x, y) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, endX, endY) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, endX, endY) == FVM_OK);
    return true;
}


/* EN: Arm gestures must leave the legs fixed. Unmodified wheel must zoom the entire model.
 * RU: Движения руки сохраняют ноги на месте. Колесо без Shift масштабирует всю модель. */
bool inspect(const Bytes *frames, const Bytes *reference)
{
    for (int i = 0; i < Count; ++i)
    {
        const bool skin = i == Skin || i == BetweenSkin || i == BetweenReset || i == RaisedSkin || i == KickSkin || i == RestSkin;
        const Bytes &base = frames[skin ? Skin : Initial];
        const unsigned int changed = difference(base, frames[i]);
        const unsigned int legs = difference(base, frames[i], 245);
        std::printf("%s shot=%d changed=%u legs=%u\n", reference ? "JIT" : "INT", i, changed, legs);
        if (reference)
        {
            CHECK(difference(frames[i], reference[i]) == 0);
        }
        if (i == BetweenSkin || i == Raised || i == RaisedSkin || i == RaisedDrag || i == Dragged)
        {
            CHECK(changed > 200 && !legs);
        }
        else if (i == Kick || i == KickSkin)
        {
            CHECK(legs > 200 && difference(base, frames[i], 54, 185) == 0);
        }
        else if (i == Zoomed)
        {
            CHECK(legs > 100);
        }
        else
        {
            CHECK(!changed);
        }
    }
    CHECK(difference(frames[Initial], frames[Skin]) > 200);
    CHECK(difference(frames[BetweenSkin], frames[RaisedSkin]) > 200);
    CHECK(difference(frames[Raised], frames[RaisedDrag]) > 200);
    CHECK(difference(frames[Raised], frames[Dragged]) > 200);
    return true;
}


/* EN: Time actual pointer input, including mesh rendering in the non-batched
 * test viewer. Capture the full stage separately. Restore the starting pose.
 * RU: Замерить ввод вместе с выводом сетки в тестовом просмотрщике без
 * группировки событий. Отдельно снять кадр сцены. Восстановить начальную позу. */
bool measure(FVM_Context *context, FVM_Object *root, FVM_ExecutionMode mode, bool wrist)
{
    Bytes frame;
    if (wrist)
    {
        CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 390, 214) == FVM_OK);
        CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 390, 214) == FVM_OK);
    }
    for (int i = 0; i < 24; ++i)
    {
        double start, drawn, captured;
        CHECK(fvm_port_monotonic_ms(&start));
        if (wrist)
        {
            CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, i%2 ? 386 : 373, i%2 ? 209 : 168) == FVM_OK);
        }
        else
        {
            CHECK(fvm_input_dispatch_mouse_wheel(context, i%2 ? -1 : 1, 310, 213) == FVM_OK);
        }
        CHECK(fvm_port_monotonic_ms(&drawn));
        CHECK(render(context, root, frame));
        CHECK(fvm_port_monotonic_ms(&captured));
        std::printf("rig %s mode=%d sample=%d input_ms=%.5f stage_ms=%.5f total_ms=%.5f\n",
            wrist ? "wrist" : "wheel", static_cast<int>(mode), i, drawn-start, captured-drawn, captured-start);
    }
    if (wrist)
    {
        CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 386, 209) == FVM_OK);
        CHECK(gesture(context, 187, 23, 187, 23));
    }
    return true;
}


/* EN: Replay a real Shift transition, mouse wheel, joint drags and both reset buttons.
 * RU: Воспроизвести нажатие Shift, прокрутку колеса, перетаскивание суставов и оба сброса. */
bool play(FVM_Context *context, FVM_ExecutionMode mode, const Bytes &font, const Bytes &movie,
          avm2_test::Trace &trace, Bytes *frames, const Bytes *reference, bool gl, bool series)
{
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_standard_text_register_font(context, "Mono", &font[0], font.size(), 0) == FVM_OK);
    CHECK(fvm_stage3d_set_renderer(context, gl ? FVM_STAGE3D_ALLOW_SOFTWARE_GL : FVM_STAGE3D_CPU) == FVM_OK);
    CHECK(avm2_test::first_frame(movie, trace, context) == FVM_OK && trace.root);
    CHECK(trace.lines.size() == 1 && trace.lines[0] == "rig loaded true");
    CHECK(render(context, trace.root, frames[Initial]));

    CHECK(gesture(context, 325, 23, 325, 23));
    CHECK(render(context, trace.root, frames[Skin]));
    FVM_KeyboardState state = {};
    state.struct_size = sizeof(state);
    state.last_code = FVM_KEY_SHIFT;
    state.down[FVM_KEY_SHIFT] = 1;
    CHECK(fvm_input_dispatch_keyboard(context, &state, 1) == FVM_OK);
    state.last_code = FVM_KEY_CONTROL;
    state.down[FVM_KEY_CONTROL] = 1;
    CHECK(fvm_input_dispatch_keyboard(context, &state, 1) == FVM_OK);
    if (series)
    {
        CHECK(measure(context, trace.root, mode, false));
    }
    CHECK(fvm_input_dispatch_mouse_wheel(context, 1, 310, 213) == FVM_OK);
    CHECK(render(context, trace.root, frames[BetweenSkin]));
    CHECK(fvm_input_dispatch_mouse_wheel(context, -1, 310, 213) == FVM_OK);
    CHECK(render(context, trace.root, frames[BetweenReset]));
    state.down[FVM_KEY_CONTROL] = 0;
    CHECK(fvm_input_dispatch_keyboard(context, &state, 0) == FVM_OK);
    state.last_code = FVM_KEY_SHIFT;
    CHECK(fvm_input_dispatch_mouse_wheel(context, 1, 310, 213) == FVM_OK);
    CHECK(render(context, trace.root, frames[RaisedSkin]));
    CHECK(gesture(context, 325, 23, 325, 23));
    CHECK(render(context, trace.root, frames[Raised]));
    CHECK(gesture(context, 415, 158, 380, 125));
    CHECK(render(context, trace.root, frames[RaisedDrag]));
    CHECK(fvm_input_dispatch_mouse_wheel(context, -1, 310, 213) == FVM_OK);
    state.down[FVM_KEY_SHIFT] = 0;
    CHECK(fvm_input_dispatch_keyboard(context, &state, 0) == FVM_OK);
    CHECK(render(context, trace.root, frames[Restored]));

    // EN: Grab the projected wrist, pull it towards the shoulder and reset the pose.
    // RU: Потянуть запястье к плечу, затем сбросить позу.
    if (series)
    {
        CHECK(measure(context, trace.root, mode, true));
    }
    CHECK(gesture(context, 390, 214, 373, 168));
    CHECK(render(context, trace.root, frames[Dragged]));
    CHECK(gesture(context, 187, 23, 187, 23));
    CHECK(render(context, trace.root, frames[Reset]));

    // EN: Pull a foot, hide the skeleton and check that resetting also restores the skin.
    // RU: Потянуть стопу, скрыть скелет и проверить восстановление поверхности при сбросе.
    CHECK(gesture(context, 326, 326, 367, 282));
    CHECK(render(context, trace.root, frames[Kick]));
    CHECK(gesture(context, 325, 23, 325, 23));
    CHECK(render(context, trace.root, frames[KickSkin]));
    CHECK(gesture(context, 187, 23, 187, 23));
    CHECK(render(context, trace.root, frames[RestSkin]));
    CHECK(gesture(context, 325, 23, 325, 23));

    CHECK(fvm_input_dispatch_mouse_wheel(context, 1, 310, 213) == FVM_OK);
    CHECK(render(context, trace.root, frames[Zoomed]));
    CHECK(gesture(context, 530, 409, 530, 409));
    CHECK(render(context, trace.root, frames[CameraReset]));

    FVM_Stage3DRendererInfo info = {};
    info.struct_size = sizeof(info);
    CHECK(fvm_stage3d_mesh_renderer_info(context, &info) == FVM_OK);
    std::printf("Rig: %s (%s) GL=%lu CPU=%lu\n", info.renderer, info.status, info.gles_draws, info.cpu_draws);
    CHECK(gl ? (!info.cpu_draws && info.gles_draws >= Count) : (!info.gles_draws && info.cpu_draws >= Count));
    size_t draws = 0;
    size_t uploads = 0;
    fvm_graphics_skin_stats(context->stage3d_host.mesh,&draws,&uploads);
    std::printf("Rig skin draws=%lu uploads=%lu\n",static_cast<unsigned long>(draws),
        static_cast<unsigned long>(uploads));
    CHECK(gl ? draws > 1 && uploads == 1 : !draws && !uploads);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(context, &stats) == FVM_OK);
    if (mode != FVM_EXECUTION_INTERPRETER)
    {
        CHECK(stats.native_entries && !stats.fallbacks);
    }
    else
    {
        CHECK(stats.interpreter_entries && !stats.native_entries);
    }
    return inspect(frames, reference);
}


/* EN: Leave the callback state alive until its VM context is destroyed.
 * RU: Сохранить состояние обратного вызова до уничтожения контекста VM. */
bool verify(FVM_Runtime *runtime, const Bytes &font, const Bytes &movie, bool gl, bool series)
{
    Bytes interpreted[Count];
    Bytes compiled[Count];
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};
    for (size_t i = 0; i < sizeof(modes)/sizeof(*modes); ++i)
    {
        FVM_Context *context = 0;
        avm2_test::Trace trace;
        CHECK(fvm_context_create(runtime, &context) == FVM_OK);
        const bool ok = play(context, modes[i], font, movie, trace,
                             i ? compiled : interpreted, i ? interpreted : 0, gl, series);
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
    if (!checked_smd_index())
    {
        return EXIT_FAILURE;
    }
    if (argc == 1)
    {
        return 77;
    }
    const bool series = argc == 4 && !std::strcmp(argv[1], "--rig-series");
    if (argc != 4 || (!series && std::strcmp(argv[1], "--rig") && std::strcmp(argv[1], "--rig-gl")))
    {
        std::fprintf(stderr, "usage: %s --rig|--rig-gl|--rig-series FONT SWF\n", argv[0]);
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
    const bool ok = verify(runtime, font, movie, !std::strcmp(argv[1], "--rig-gl"), series);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS SWF9 rig viewer: %d viewport comparisons, interpreter, legacy and register JIT\n", Count);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
