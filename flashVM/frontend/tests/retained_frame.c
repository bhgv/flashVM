/* Real SDL dummy renderer: copied frame lifetime, pitch and rejected input. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>

static int fail_create;
static unsigned creates;
static int fail_draw;


static int test_copy(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *a, const SDL_Rect *b)
{
    if (fail_draw)
    {
        SDL_SetError("injected repaint failure");
        return -1;
    }
    return SDL_RenderCopy(r, t, a, b);
}


static SDL_Texture *test_create(SDL_Renderer *r, Uint32 f, int a, int w, int h)
{
    ++creates;
    if (fail_create)
    {
        SDL_SetError("injected texture allocation failure");
        return NULL;
    }
    return SDL_CreateTexture(r, f, a, w, h);
}

static int sample_present, sampled_red, fail_update;


/* EN: Read the model pixel while the SDL backbuffer is still valid.
 * RU: Прочитать пиксель модели до обмена буферов SDL. */
static void test_present(SDL_Renderer *renderer)
{
    if (sample_present)
    {
        const SDL_Rect sample = {0, 0, 1, 1};
        unsigned char rgba[4];
        sampled_red = SDL_RenderReadPixels(renderer, &sample, SDL_PIXELFORMAT_RGBA32, rgba, 4) ? -1 : rgba[0];
    }
    SDL_RenderPresent(renderer);
}


static unsigned uploads;
static SDL_Rect area;


static int test_update(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch)
{
    ++uploads;
    if (fail_update)
    {
        return -1;
    }
    memset(&area, 0, sizeof(area));
    if (rect)
    {
        area = *rect;
    }
    return SDL_UpdateTexture(texture, rect, pixels, pitch);
}

#define SDL_UpdateTexture test_update

#define SDL_RenderPresent test_present
#define SDL_RenderCopy test_copy
#define SDL_CreateTexture test_create
#include "../common/sdl_window.c"

#undef SDL_CreateTexture
#undef SDL_RenderPresent
#undef SDL_RenderCopy
#undef SDL_UpdateTexture



/* Check partial upload extent, padded input, a no-op frame and restoration. */
static int test_damage(void)
{
    unsigned char pixels[532 * 3] = {0};
    unsigned char expected[520 * 3] = {0};
    FVM_RasterSurface surface;
    FVM_DesktopWindow *view = fvm_desktop_window_open("damage", 130, 3);
    int ok;
    surface.pixels = pixels;
    surface.width = 130;
    surface.height = 3;
    surface.stride = 532;
    ok = view && fvm_desktop_window_present(view, &surface, sizeof(pixels));
    if (ok)
    {
        pixels[532 + 129 * 4 + 3] = 255;
        expected[520 + 129 * 4 + 3] = 255;
        uploads = 0;
        ok = fvm_desktop_window_present_delta(view, &surface, sizeof(pixels), 0) &&
            uploads == 1 && area.x == 128 && area.y == 1 && area.w == 2 && area.h == 1 &&
            !memcmp(expected, view->last_frame, sizeof(expected));
        ok = ok && fvm_desktop_window_present_delta(view, &surface, sizeof(pixels), 0) && uploads == 1;
        view->texture_invalid = 1;
        ok = ok && restore_texture(view) && uploads == 2 &&
            !memcmp(expected, view->last_frame, sizeof(expected));
    }
    if (ok)
    {
        unsigned char *packed = malloc(sizeof(expected));
        if (packed)
        {
            unsigned char *previous = view->last_frame;
            expected[3] = 127;
            memcpy(packed, expected, sizeof(expected));
            surface.pixels = packed;
            surface.stride = 520;
            ok = fvm_desktop_window_present_delta(view, &surface, sizeof(expected), 1) &&
                uploads == 3 && area.x == 0 && area.y == 0 && area.h == 1 &&
                view->last_frame == packed && surface.pixels == previous;
            free(surface.pixels);
        }
        else
        {
            ok = 0;
        }
    }
    if (ok)
    {
        const int rect[4] = {35, 2, 36, 3};
        memset(pixels, 189, sizeof(pixels));
        memset(expected + 520 * 2 + 35 * 4, 189, 4);
        surface.pixels = pixels;
        surface.stride = 532;
        ok = fvm_desktop_window_present_region(view, &surface, rect) &&
            uploads == 4 && area.x == 35 && area.y == 2 && area.w == 1 && area.h == 1 &&
            !memcmp(expected, view->last_frame, sizeof(expected)) &&
            fvm_desktop_window_present_region(view, &surface, rect) && uploads == 4;
    }
    fvm_desktop_window_close(view);
    return ok;
}

#include "retained_model.inc"


int main(void)
{
    FVM_DesktopWindow *view;
    FVM_RasterSurface surface;
    unsigned char source[24] = {1, 2, 3, 255, 4,  5,  6,  255, 99, 99, 99, 99,
                                7, 8, 9, 255, 10, 11, 12, 255, 99, 99, 99, 99};
    const unsigned char expected[16] = {1, 2, 3, 255, 4, 5, 6, 255, 7, 8, 9, 255, 10, 11, 12, 255};
    if (!(SDL_setenv("SDL_VIDEODRIVER", "dummy", 1) == 0))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software")))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!test_model_damage())
    {
        fprintf(stderr, "model layers failed uploads=%u red=%d error=%s\n", uploads, sampled_red, SDL_GetError());
        return EXIT_FAILURE;
    }
    if (!test_damage())
    {
        fprintf(stderr, "camera damage upload failed\n");
        return EXIT_FAILURE;
    }
    view = fvm_desktop_window_open("retained-frame", 2, 2);
    if (!(view))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    {
        SDL_Event event;
        memset(&event, 0, sizeof(event));
        event.type = SDL_RENDER_DEVICE_RESET;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(!view->ready && !view->last_frame && !view->texture_invalid))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(view) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    memset(&surface, 0, sizeof(surface));
    surface.pixels = source;
    surface.width = 2;
    surface.height = 2;
    surface.stride = 12;
    if (!(fvm_desktop_window_present(view, &surface, sizeof(source))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(view->last_frame_size == sizeof(expected)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(!memcmp(view->last_frame, expected, sizeof(expected))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    {
        SDL_Event event;
        unsigned char pixels[16];
        memset(&event, 0, sizeof(event));
        event.type = SDL_RENDER_DEVICE_RESET;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(view) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(SDL_RenderClear(view->renderer) == 0))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(SDL_RenderCopy(view->renderer, view->texture, NULL, NULL) == 0))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(SDL_RenderReadPixels(view->renderer, NULL, SDL_PIXELFORMAT_RGBA32, pixels, 8) == 0))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(!memcmp(pixels, expected, sizeof(expected))))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        event.type = SDL_RENDER_TARGETS_RESET;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(view) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(NULL) == FVM_INVALID_ARGUMENT))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    {
        SDL_Event event;
        SDL_Texture *old = view->texture;
        unsigned before = creates;
        memset(&event, 0, sizeof(event));
        event.type = SDL_APP_WILLENTERBACKGROUND;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        event.type = SDL_RENDER_DEVICE_RESET;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(view->texture_invalid && view->texture == old && creates == before))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        event.type = SDL_APP_WILLENTERFOREGROUND;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(view->texture_invalid && creates == before))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        event.type = SDL_APP_DIDENTERFOREGROUND;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(!view->texture_invalid && creates == before + 1))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(view) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(!memcmp(view->last_frame, expected, sizeof(expected))))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    memset(source, 0, sizeof(source));
    if (!(!memcmp(view->last_frame, expected, sizeof(expected))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    surface.width = 1;
    if (!(!fvm_desktop_window_present(view, &surface, sizeof(source))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(!memcmp(view->last_frame, expected, sizeof(expected))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    surface.width = 2;
    if (!(!fvm_desktop_window_present(view, &surface, 1)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(!memcmp(view->last_frame, expected, sizeof(expected))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_desktop_window_present(view, &surface, sizeof(source))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(view->last_frame[0] == 0 && view->last_frame[15] == 0))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    {
        SDL_Event event;
        SDL_Texture *old = view->texture;
        memset(&event, 0, sizeof(event));
        event.type = SDL_RENDER_DEVICE_RESET;
        fail_create = 1;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(view->texture == old))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(view) == FVM_ERROR))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        fail_create = 0;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(view) == FVM_ERROR))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    fvm_desktop_window_close(view);
    view = fvm_desktop_window_open("repaint-error", 2, 2);
    if (!(view))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_desktop_window_present(view, &surface, sizeof(source))))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    {
        SDL_Event event;
        memset(&event, 0, sizeof(event));
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_EXPOSED;
        fail_draw = 1;
        if (!(handle_event(view, &event)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_status(view) == FVM_ERROR))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        fail_draw = 0;
    }
    fvm_desktop_window_close(view);
    return 0;
}
