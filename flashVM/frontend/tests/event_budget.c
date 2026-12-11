/* Actual SDL queue: native event storms yield without dropping later close/input. */
#include <stdio.h>
#include <stdlib.h>
#include "../common/sdl_window.c"


/* EN: Saturate the host FIFO, then verify that a wake bypasses queued
 * wheel input and that reversing direction survives when space returns.
 * RU: Заполнить очередь хоста, получить сигнал из-за колеса и проверить,
 * что после освобождения места сохранился шаг в обратную сторону. */
static int full_wheel_queue(FVM_DesktopWindow *view)
{
    SDL_Event event = {0};
    FVM_DesktopHostEvent first, reverse;
    const Uint32 wake = SDL_RegisterEvents(1);
    unsigned index;
    int woke = 0;
    fvm_desktop_window_host_input(view, 1);
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = 1;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    event.wheel.preciseY = 1;
#endif
    for (index = 0; index < FVM_DESKTOP_PENDING_EVENTS; ++index)
    {
        if (!handle_event(view, &event))
        {
            return 0;
        }
    }
    event.wheel.direction = SDL_MOUSEWHEEL_FLIPPED;
    if (wake == (Uint32)-1 || SDL_PushEvent(&event) != 1)
    {
        return 0;
    }
    event.type = wake;
    if (SDL_PushEvent(&event) != 1 || !fvm_desktop_window_wait(view, 0, wake, &woke) || !woke ||
        fvm_desktop_window_status(view) != FVM_OK || !SDL_HasEvent(SDL_MOUSEWHEEL) ||
        !fvm_desktop_window_take_input(view, FVM_DESKTOP_EVENT_WHEEL, &first) ||
        fvm_desktop_window_coalesce_wheel(view, &first) != FVM_DESKTOP_PENDING_EVENTS * FVM_DESKTOP_WHEEL_LINES_PER_UNIT)
    {
        return 0;
    }
    return fvm_desktop_window_wait(view, 0, wake, &woke) && !woke &&
        fvm_desktop_window_take_input(view, FVM_DESKTOP_EVENT_WHEEL, &reverse) &&
        reverse.wheel == -FVM_DESKTOP_WHEEL_LINES_PER_UNIT && fvm_desktop_window_status(view) == FVM_OK;
}


int main(void)
{
    FVM_DesktopWindow *v;
    SDL_Event e;
    unsigned i;
    int before;
    if (!(SDL_setenv("SDL_VIDEODRIVER", "dummy", 1) == 0))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    v = fvm_desktop_window_open("event-budget", 32, 32);
    if (!(v))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    memset(&e, 0, sizeof(e));
    e.type = SDL_USEREVENT;
    for (i = 0; i < FVM_DESKTOP_EVENT_BATCH * 3; ++i)
    {
        if (!(SDL_PushEvent(&e) == 1))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = SDLK_LEFT;
    if (!(SDL_PushEvent(&e) == 1))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    for (i = 0; i < 3; ++i)
    {
        before = SDL_PeepEvents(NULL, 0, SDL_PEEKEVENT, SDL_FIRSTEVENT, SDL_LASTEVENT);
        if (!(before > 0))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(fvm_desktop_window_events(v, 10000)))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(SDL_PeepEvents(NULL, 0, SDL_PEEKEVENT, SDL_FIRSTEVENT, SDL_LASTEVENT) ==
              before - (int)FVM_DESKTOP_EVENT_BATCH))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
        if (!(!v->event_count))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    if (!(fvm_desktop_window_events(v, 0) && v->event_count == 1 && v->input.left))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    memset(&e, 0, sizeof(e));
    e.type = SDL_USEREVENT;
    for (i = 0; i < FVM_DESKTOP_EVENT_BATCH; ++i)
    {
        if (!(SDL_PushEvent(&e) == 1))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    e.type = SDL_QUIT;
    if (!(SDL_PushEvent(&e) == 1))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_desktop_window_events(v, 10000)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(!fvm_desktop_window_events(v, 0)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_desktop_window_status(v) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!full_wheel_queue(v))
    {
        fputs("full wheel queue lost a wake or a wheel reversal\n", stderr);
        fvm_desktop_window_close(v);
        return EXIT_FAILURE;
    }
    fvm_desktop_window_close(v);
    return 0;
}
