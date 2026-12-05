/* Copyright (c) 2026 bhgv
 * EN: Drive the stock DesktopIDE window through its ordinary SDL event queue after migration.
 * RU: Управлять штатным окном DesktopIDE через обычную очередь SDL после переноса.
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int __real_SDL_PollEvent(SDL_Event *event);
int __real_SDL_WaitEventTimeout(SDL_Event *event, int timeout);

static int phase; /* Readiness, edit, save, optional filename and quit. */


/* EN: Copy an ordinary event into SDL's queue. The test stops if SDL rejects it.
 * RU: Скопировать обычное событие в очередь SDL. При отказе остановить проверку. */
static void push(SDL_Event *event)
{
    if (SDL_PushEvent(event) != 1)
    {
        fprintf(stderr, "desktop migration fixture: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Submit one keyboard transition with the supplied modifiers.
 * RU: Передать один переход клавиши с указанными модификаторами. */
static void key(Uint32 type, SDL_Keycode code, Uint16 modifiers)
{
    SDL_Event event = {0};
    event.type = type;
    event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    event.key.keysym.sym = code;
    event.key.keysym.mod = modifiers;
    push(&event);
}


/* EN: Deliver a short, committed test string through the stock SDL text input path.
 * RU: Передать короткую тестовую строку штатным событием ввода текста SDL. */
static void text_input(const char *text)
{
    SDL_Event event = {0};
    event.type = SDL_TEXTINPUT;
    SDL_strlcpy(event.text.text, text, sizeof(event.text.text));
    push(&event);
}


/* EN: Acknowledge startup and wait for the test to confirm the receiving owner before typing.
 * RU: Подтвердить запуск и дождаться проверки владельца на получателе перед вводом. */
static void drive(void)
{
    if (!phase && SDL_IsTextInputActive())
    {
        FILE *ready = fopen("desktop-ready", "w");
        if (!ready || fclose(ready))
        {
            exit(2);
        }
        phase = 1;
    }
    if (phase == 1 && !access("desktop-edit", F_OK))
    {
        phase = 2;
        text_input("after-move ");
        FILE *queued = fopen("desktop-typed", "w");
        if (!queued || fclose(queued))
        {
            exit(2);
        }
    }
    if (phase == 2 && !access("desktop-save", F_OK))
    {
        phase = 3;
        key(SDL_KEYDOWN, SDLK_LCTRL, KMOD_LCTRL);
        key(SDL_KEYDOWN, SDLK_s, KMOD_LCTRL);
        key(SDL_KEYUP, SDLK_s, KMOD_LCTRL);
        key(SDL_KEYUP, SDLK_LCTRL, KMOD_NONE);
    }
    if (phase == 3 && !access("desktop-name", F_OK))
    {
        phase = 4;
        text_input("moved-note.b");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        key(SDL_KEYUP, SDLK_RETURN, KMOD_NONE);
    }
    if ((phase == 3 || phase == 4) && !access("desktop-quit", F_OK))
    {
        phase = 5;
        SDL_Event quit = {0};
        quit.type = SDL_QUIT;
        push(&quit);
    }
}


/* EN: Inject the test's queued input before the real nonblocking SDL poll.
 * RU: Подать тестовый ввод перед настоящим неблокирующим опросом SDL. */
int __wrap_SDL_PollEvent(SDL_Event *event)
{
    drive();
    return __real_SDL_PollEvent(event);
}


/* EN: Poll the controller's filesystem gate even while the test window is idle.
 * RU: Проверять файловый сигнал теста даже во время простоя окна. */
int __wrap_SDL_WaitEventTimeout(SDL_Event *event, int timeout)
{
    drive();
    return __real_SDL_WaitEventTimeout(event, timeout < 0 || timeout > 25 ? 25 : timeout);
}
