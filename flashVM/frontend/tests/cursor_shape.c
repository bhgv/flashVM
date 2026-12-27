/* Copyright (c) 2026 bhgv
 * EN: Real SDL shapes and lease transitions; requires a video display (Xvfb in CI).
 * RU: Реальные формы SDL и переходы владения; требуется видео (Xvfb в CI).
 */
#include <stdio.h>
#include <stdlib.h>
#include "flashvm/gc.h"
#include "../common/sdl_window.c"

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "cursor shape line %d: %s (%s)\n", __LINE__, #x, SDL_GetError()); \
    return EXIT_FAILURE; } } while (0)


/* EN: Drive actual mouse focus, not a forged window event.
 * RU: Получить реальный фокус мыши, а не поддельное оконное событие. */
static int focus(FVM_DesktopWindow *view)
{
    Uint32 start = SDL_GetTicks();
    SDL_RaiseWindow(view->window);
    SDL_WarpMouseInWindow(view->window, 24, 24);
    do
    {
        SDL_PumpEvents();
        if (SDL_GetMouseFocus() == view->window)
        {
            view->cursor_inside = 1;
            return 1;
        }
        SDL_Delay(10);
    } while (SDL_GetTicks() - start < 1500U);
    return 0;
}


/* EN: No hardware-pointer claim in dummy or offscreen; verify real native objects otherwise.
 * RU: Без декларации физического указателя в dummy/offscreen; иначе проверить объекты SDL. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_DesktopWindow *view, *second, *offscreen;
    SDL_Cursor *host_cursor, *replacement, *current;
    FVM_CursorState state;
    SDL_Event event;
    int native;
    FVM_CursorImage image;
    unsigned char rgba[8] = {128, 64, 32, 255, 64, 128, 32, 192};

    SDL_SetMainReady();
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    offscreen = fvm_desktop_window_open_offscreen(8, 8);
    CHECK(offscreen && fvm_input_set_cursor_persistent(context, 1) == FVM_OK);
    CHECK(fvm_input_set_cursor_native(context, 1) == FVM_OK);
    CHECK(fvm_desktop_window_bind_cursor(offscreen, context) == FVM_OK);
    CHECK(fvm_input_get_cursor_native(context, &native) == FVM_OK && !native);
    state.struct_size = sizeof(state);
    CHECK(fvm_input_get_cursor_state(context, &state) == FVM_OK && state.persistent == 0);
    CHECK(fvm_input_set_cursor_kind(context, FVM_CURSOR_HAND) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(offscreen, context) == FVM_OK && !cursor_shape_owner);
    fvm_desktop_window_close(offscreen);

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
    {
        puts("SKIP SDL video unavailable");
        fvm_context_destroy(context);
        fvm_runtime_destroy(runtime);
        return 77;
    }
    view = fvm_desktop_window_open("shape test", 64, 64);
    CHECK(view);
    CHECK(fvm_desktop_window_bind_cursor(view, context) == FVM_OK);
    CHECK(fvm_input_get_cursor_state(context, &state) == FVM_OK);
    if (!cursor_shape_available(&view->cursor_shape))
    {
        CHECK(!state.persistent);
        CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK && !cursor_shape_owner);
        fvm_desktop_window_close(view);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        fvm_context_destroy(context);
        fvm_runtime_destroy(runtime);
        puts("SKIP SDL system shapes unavailable; negative capability verified");
        return 77;
    }
    CHECK(state.persistent);
    CHECK(fvm_input_get_cursor_native(context, &native) == FVM_OK && native);
    host_cursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_CROSSHAIR);
    replacement = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_WAIT);
    CHECK(host_cursor && replacement);
    SDL_SetCursor(host_cursor);
    CHECK(focus(view));

    CHECK(fvm_input_set_cursor_kind(context, FVM_CURSOR_ARROW) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == view->cursor_shape.arrow);
    CHECK(fvm_input_set_cursor_kind(context, FVM_CURSOR_BUTTON) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == view->cursor_shape.hand);
    CHECK(fvm_input_set_cursor_kind(context, FVM_CURSOR_IBEAM) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == view->cursor_shape.ibeam);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == view->cursor_shape.ibeam && view->cursor_shape.baseline == host_cursor);

    /* EN: Both shapes and color frames share the actual SDL lease.
     * RU: Формы и цветные кадры используют настоящее владение SDL. */
    image.struct_size = sizeof(image);
    image.width = image.height = 1;
    image.frame_count = 2;
    image.hotspot_x = image.hotspot_y = 0;
    image.frame_rate = 12.5;
    image.rgba = rgba;
    image.rgba_size = sizeof(rgba);
    CHECK(fvm_input_register_cursor(context, "demo", 4, &image) == FVM_OK);
    CHECK(fvm_input_select_cursor(context, "demo", 4) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(view->cursor_shape.custom && SDL_GetCursor() == view->cursor_shape.custom);
    CHECK(view->cursor_shape.baseline == host_cursor && view->cursor_shape.pixels[0] == 128);
    CHECK(fvm_input_get_cursor_native(context, &native) == FVM_OK && native);
    /* EN: Deterministic phase across SDL tick wrap, no wall-clock race.
     * RU: Детерминированная фаза при переполнении ticks, без гонки часов. */
    view->cursor_shape.animation_revision = 0;
    cursor_shape_custom(&view->cursor_shape, context, 1, (Uint32)-40);
    CHECK(cursor_shape_wait(&view->cursor_shape, -1, (Uint32)-40) == 80);
    CHECK(cursor_shape_wait(&view->cursor_shape, 500, 20) == 20);
    CHECK(cursor_shape_wait(&view->cursor_shape, 10, 20) == 10);
    CHECK(cursor_shape_wait(&view->cursor_shape, 500, 40) == 0);
    current = view->cursor_shape.custom;
    cursor_shape_custom(&view->cursor_shape, context, 1, 40);
    CHECK(view->cursor_shape.custom != current && SDL_GetCursor() == view->cursor_shape.custom);
    CHECK(view->cursor_shape.pixels[0] == 64 && view->cursor_shape.pixels[3] == 192);
    cursor_shape_custom(&view->cursor_shape, context, 0, 40);
    CHECK(SDL_GetCursor() == host_cursor && !cursor_shape_owner);
    CHECK(cursor_shape_wait(&view->cursor_shape, 500, 40) == 500);
    cursor_shape_custom(&view->cursor_shape, context, 1, 50);
    CHECK(SDL_GetCursor() == view->cursor_shape.custom && view->cursor_shape.pixels[0] == 128);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    rgba[0] = 77;
    CHECK(fvm_input_register_cursor(context, "demo", 4, &image) == FVM_OK);
    cursor_shape_custom(&view->cursor_shape, context, 1, 60);
    CHECK(SDL_GetCursor() == view->cursor_shape.custom && view->cursor_shape.pixels[0] == 77);
    CHECK(fvm_input_set_cursor_kind(context, FVM_CURSOR_HAND) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == view->cursor_shape.hand);
    CHECK(fvm_input_set_cursor_kind(context, FVM_CURSOR_AUTO) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == host_cursor && !cursor_shape_owner);

    CHECK(fvm_input_set_cursor_kind(context, FVM_CURSOR_HAND) == FVM_OK);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == view->cursor_shape.hand);
    memset(&event, 0, sizeof(event));
    event.type = SDL_WINDOWEVENT;
    event.window.windowID = SDL_GetWindowID(view->window);
    event.window.event = SDL_WINDOWEVENT_LEAVE;
    CHECK(handle_event(view, &event));
    CHECK(SDL_GetCursor() == host_cursor && !cursor_shape_owner);
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK && SDL_GetCursor() == host_cursor);
    CHECK(focus(view));
    CHECK(fvm_desktop_window_sync_cursor(view, context) == FVM_OK);
    CHECK(SDL_GetCursor() == view->cursor_shape.hand);

    /* EN: Transfer one SDL-global lease without retaining another window's owned pointer.
     * RU: Передать глобальное владение, не сохраняя собственный указатель другого окна. */
    second = fvm_desktop_window_open("second shape test", 64, 64);
    CHECK(second && cursor_shape_available(&second->cursor_shape));
    CHECK(focus(second));
    CHECK(fvm_desktop_window_sync_cursor(second, context) == FVM_OK);
    CHECK(SDL_GetCursor() == second->cursor_shape.hand && second->cursor_shape.baseline == host_cursor);
    current = SDL_GetCursor();
    fvm_desktop_window_close(view);
    CHECK(SDL_GetCursor() == current);

    /* EN: An independent host change is not overwritten by close.
     * RU: При закрытии не затирать независимую замену курсора хостом. */
    SDL_SetCursor(replacement);
    fvm_desktop_window_close(second);
    CHECK(SDL_GetCursor() == replacement && !cursor_shape_owner);
    SDL_SetCursor(SDL_GetDefaultCursor());
    SDL_FreeCursor(replacement);
    SDL_FreeCursor(host_cursor);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    puts("PASS SDL system and animated RGBA cursors, tick wrap, replacement, AUTO, focus lease, two windows, external cursor, offscreen capability");
    return EXIT_SUCCESS;
}
