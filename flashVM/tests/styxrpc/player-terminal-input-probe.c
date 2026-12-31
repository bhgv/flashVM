/* Copyright (c) 2026 bhgv
 * EN: Inject deterministic SDL queue events into the real paired window owner.
 * RU: Подать детерминированные события SDL в настоящий цикл парного окна.
 */
#include "input_sdl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DvmSdlInput *source; /* Borrowed only while the test window is bound. */
static Uint32 window;      /* Window selected by actual player code. */
static int sent;           /* One injection per process. */

int __real_dvm_sdl_input_bind(DvmSdlInput *, Uint32, unsigned, unsigned, int);
int __real_SDL_WaitEventTimeout(SDL_Event *, int);


/* EN: Observe binding without bypassing the producer.
 * RU: Наблюдать привязку, не обходя провайдер. */
int __wrap_dvm_sdl_input_bind(DvmSdlInput *provider, Uint32 id, unsigned w,
    unsigned h, int focused)
{
    int result = __real_dvm_sdl_input_bind(provider, id, w, h, focused);
    source = result && id ? provider : NULL;
    window = result ? id : 0;
    return result;
}


/* EN: Push through SDL, fail rather than claim rejected events.
 * RU: Подать через SDL, не считать отклонённое событие успешным. */
static void push(SDL_Event *event)
{
    if (SDL_PushEvent(event) != 1)
    {
        fprintf(stderr, "terminal probe: SDL push: %s\n", SDL_GetError());
        exit(1);
    }
}


/* EN: Inject after DVI1 fid admission, then process normal window wait.
 * RU: Подать после допуска fid DVI1, затем выполнить обычное ожидание окна. */
int __wrap_SDL_WaitEventTimeout(SDL_Event *event, int timeout)
{
    SDL_Event input;
    if (!sent && source && (dvm_sdl_input_admitted(source) || getenv("FVM_PROBE_DENIED")))
    {
        sent = 1;
        memset(&input, 0, sizeof(input));
        input.type = SDL_WINDOWEVENT;
        input.window.windowID = window;
        input.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        push(&input);
        memset(&input, 0, sizeof(input));
        input.type = SDL_MOUSEMOTION;
        input.motion.windowID = window;
        input.motion.x = 41;
        input.motion.y = 23;
        push(&input);
        memset(&input, 0, sizeof(input));
        input.type = SDL_KEYDOWN;
        input.key.windowID = window;
        input.key.keysym.scancode = SDL_SCANCODE_A;
        input.key.keysym.sym = SDLK_a;
        push(&input);
        input.type = SDL_KEYUP;
        push(&input);
        puts("PROBE SDL injected");
        fflush(stdout);
    }
    return __real_SDL_WaitEventTimeout(event, timeout);
}
