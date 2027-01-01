/* Copyright (c) 2027 bhgv
 * EN: Count SDL uploads across 100 mesh poses. Only the test reads the backbuffer.
 * RU: Считать загрузки SDL для 100 поз модели. Обратное чтение только в тесте.
 */
#include "../../src/standard/bitmap_state.hpp"
#include "../../src/core/object_root_scope.hpp"
#include "flashvm/standard.h"
#include <cstdio>
#include <SDL.h>
extern "C"
{
#include "../common/window_model.h"


/* EN: Original SDL functions behind the Linux test wrappers.
 * RU: Функции SDL за тестовыми обёртками Linux. */
void __real_SDL_RenderPresent(SDL_Renderer *);
int __real_SDL_UpdateTexture(SDL_Texture *, const SDL_Rect *, const void *, int);
}

namespace
{
const unsigned Edge = 64; /* Both plane dimensions / Размер каждого слоя. */
unsigned uploads; /* Calls for desktop planes / Загрузки слоёв интерфейса. */
unsigned frames; /* Frames submitted to SDL / Кадры, переданные SDL. */
unsigned incorrect; /* Missing or stale pixels / Пропавшие или старые пиксели. */
unsigned center; /* Expected triangle X / Ожидаемый центр по X. */
}


/* EN: Count texture updates without changing the source pointer or pitch.
 * RU: Считать обновления текстур, сохраняя исходные адрес и шаг строк. */
extern "C" int __wrap_SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *area,
                                       const void *pixels, int pitch)
{
    ++uploads;
    return __real_SDL_UpdateTexture(texture, area, pixels, pitch);
}


/* EN: Require a red center and a clear previous location before every swap.
 * RU: Проверить красный центр и очистку прошлой позиции перед каждым обменом. */
extern "C" void __wrap_SDL_RenderPresent(SDL_Renderer *renderer)
{
    unsigned char frame[Edge * Edge * 4];
    ++frames;
    if (SDL_RenderReadPixels(renderer, 0, SDL_PIXELFORMAT_RGBA32, frame, Edge * 4) ||
        frame[(24 * Edge + center) * 4] < 220 || frame[(24 * Edge + Edge - center) * 4] > 4)
    {
        ++incorrect;
    }
    __real_SDL_RenderPresent(renderer);
}


namespace
{
/* [GC:] EN: Keep the bitmap rooted through all pose changes and use two static planes.
 * RU: Удерживать растр до конца смены поз и использовать два неизменных слоя. */
bool exercise(FVM_DesktopWindow *view, FVM_Context *context)
{
    const FvmPreviewVertex model[] = {
        {{-1,-1,0},{0,0,1},{255,0,0}}, {{1,-1,0},{0,0,1},{255,0,0}}, {{0,1,0},{0,0,1},{255,0,0}}
    };
    FVM_Value image;
    if (fvm_standard_install(context) != FVM_OK ||
        fvm_bitmap_create_solid(context, Edge, Edge, true, 0, &image) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope root(context, image.object);
    FVM_BitmapState *state = fvm_bitmap_pixels(image.object);
    if (!state)
    {
        return false;
    }
    for (unsigned i = 0; i < 3; ++i)
    {
        state->preview_vertices.push_back(model[i]);
    }
    double pose[] = {0,0,12,16,24};
    unsigned char front[Edge * Edge * 4] = {0}, rear[Edge * Edge * 4] = {0};
    FVM_RasterSurface overlay = {};
    overlay.width = overlay.height = Edge;
    overlay.stride = Edge * 4;
    overlay.pixels = front;
    FVM_RasterSurface background = overlay;
    background.pixels = rear;
    for (unsigned i = 0; i < 100; ++i)
    {
        center = i % 2 ? 16 : 48;
        pose[3] = center;
        if (!fvm_desktop_window_model_stage(view, context, image.object, pose, 0, 0, 0, Edge, Edge) ||
            !fvm_desktop_window_present_model(view, &background, sizeof(rear), &overlay))
        {
            return false;
        }
    }
    return uploads == 2 && frames == 100 && !incorrect;
}
}


/* [GC:] EN: Skip hosts without shared EGL. Destroy the window before the VM.
 * RU: Пропустить хосты без общего EGL. Уничтожить окно до остановки VM. */
int main()
{
    FVM_DesktopWindow *view = fvm_desktop_window_open_models("model", Edge, Edge, FVM_STAGE3D_ALLOW_SOFTWARE_GL);
    const int path = fvm_desktop_window_model_path(view);
    if (!path)
    {
        std::printf("No shared SDL GLES3 context: %s\n", SDL_GetError());
        fvm_desktop_window_close(view);
        return 77;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && exercise(view, context);
    std::printf("path=%d frames=%u uploads=%u wrong=%u result=%s\n", path, frames, uploads, incorrect,
        ok ? "PASS" : "FAIL");
    fvm_desktop_window_close(view);
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return ok ? 0 : 1;
}
