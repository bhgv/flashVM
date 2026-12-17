/* Copyright (c) 2026 bhgv
 * EN: Drive Player 9 fullscreen with an independent host and trusted input events.
 * RU: Проверить полноэкранный режим Player 9 с независимым хостом и штатным вводом.
 */
#include "player9_movie.hpp"
#include "flashvm/input.h"
#include "flashvm/jit.h"
#include "flashvm/stage.h"
#include "flashvm/stage_fullscreen.h"
#include "flashvm/mouse.h"
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

struct NativeDisplay
{
    bool active;      /* Confirmed window state, including exit by the platform. */
    unsigned entries;/* Attempted entries, including the first refused request. */
    unsigned leaves; /* Script-requested exits. */
};


/* EN: Refuse the first entry and confirm later transitions with independent geometry.
 * RU: Отклонить первый вход и подтвердить остальные переходы с независимыми размерами. */
FVM_Result operation(unsigned int action, FVM_StageFullscreenDisplay *out, void *userdata)
{
    NativeDisplay &host = *static_cast<NativeDisplay *>(userdata);
    if (action == FVM_STAGE_FULLSCREEN_ENTER)
    {
        if (host.active || ++host.entries == 1)
        {
            return FVM_NOT_FOUND;
        }
        host.active = true;
    }
    else if (action == FVM_STAGE_FULLSCREEN_LEAVE)
    {
        if (!host.active)
        {
            return FVM_INVALID_ARGUMENT;
        }
        host.active = false;
        ++host.leaves;
    }
    else if (action != FVM_STAGE_FULLSCREEN_QUERY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->width = 1920;
    out->height = 1080;
    out->active = host.active;
    return FVM_OK;
}


/* EN: Sample the native state and verify the host's immutable crop before delivering FullScreenEvent.
 * RU: Сверить нативное состояние и неизменившуюся область перед FullScreenEvent. */
FVM_Result present(FVM_Context *context, bool active)
{
    FVM_StageFullscreenView view;
    FVM_Result result = fvm_stage_sync_fullscreen(context, &view);
    if (result != FVM_OK)
    {
        return result;
    }
    if (view.active != active || view.cropped != active ||
        (active && (view.x != 30 || view.y != 20 || view.width != 280 || view.height != 180)))
    {
        return FVM_ERROR;
    }
    return fvm_stage_prepare_render(context);
}


/* EN: Send a physical click to the real Stage listeners, then render the confirmed mode.
 * RU: Передать физический щелчок штатным слушателям Stage, затем вывести подтверждённый режим. */
FVM_Result click(FVM_Context *context, bool active)
{
    FVM_Result result = fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 10, 10);
    if (result == FVM_OK)
    {
        result = fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 10, 10);
    }
    return result == FVM_OK ? present(context, active) : result;
}


/* EN: Check both denial paths, confirmed entry and exit, and a host-initiated exit.
 * RU: Проверить оба отказа, подтверждённый переход туда и обратно и выход со стороны хоста. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    NativeDisplay display = {};
    Movie movie;
    FVM_Result result = movie.load(runtime, mode, image, "fullscreen.swf");
    if (result == FVM_OK)
    {
        result = fvm_stage_set_fullscreen_host(movie.context, operation, &display);
    }
    if (result == FVM_OK)
    {
        result = present(movie.context, false);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const bool modes[] = {false, true, false, true};
    for (size_t i = 0; result == FVM_OK && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        result = click(movie.context, modes[i]);
    }
    if (result == FVM_OK)
    {
        display.active = false;
        result = present(movie.context, false);
    }
    const char *const expected[] = {
        "display normal 1920 1080 true 320 240", "crop 30 20 280 180", "bad crop 2004 280", "bad mode 2008",
        "refused 2152 normal", "refused 2152 normal", "requested fullScreen",
        "confirmed true true true fullScreen 320 240", "refused 2152 fullScreen", "crop locked 2152 280",
        "requested normal", "confirmed false true true normal 320 240", "requested fullScreen",
        "confirmed true true true fullScreen 320 240", "refused 2152 fullScreen", "crop locked 2152 280",
        "confirmed false true true normal 320 240"
    };
    return movie.match(mode, expected, sizeof(expected) / sizeof(*expected), result) &&
        display.entries == 3 && display.leaves == 1;
}
}


/* EN: Exercise both VM engines with external fixture bytes.
 * RU: Прогнать оба движка ВМ на внешнем тестовом SWF. */
int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || image.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image);
    const bool compiled = !fvm_jit_available() || verify(runtime, FVM_EXECUTION_JIT, image);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
