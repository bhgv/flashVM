/* Copyright (c) 2026 bhgv
 * EN: Exercise the source-built FileWindow on the SDL owner with both VM modes.
 * RU: Проверить собранное из исходников окно FileWindow у владельца SDL в обоих режимах VM.
 */
#include "../linux/file_chooser_swf.h"
#include "flashvm/flashvm.h"
#include <stdio.h>
#include <string.h>


/* EN: Identify the visible chooser through its own SDL window event.
 * RU: Найти видимый диалог по собственному событию окна SDL. */
static Uint32 prompt_id(void)
{
    SDL_Event event;
    SDL_PumpEvents();
    while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_WINDOWEVENT, SDL_WINDOWEVENT) == 1)
    {
        if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SHOWN)
        {
            SDL_Window *window = SDL_GetWindowFromID(event.window.windowID);
            if (window && !strncmp(SDL_GetWindowTitle(window), "FlashVM:", 8))
            {
                return event.window.windowID;
            }
        }
    }
    return 0;
}


/* EN: Activate a visible row by delivering the same SDL pointer records as the owner.
 * RU: Активировать строку теми же событиями указателя SDL, что доставляет владелец. */
static int click(FVM_FileWindow *prompt, Uint32 id, int x, int y)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_MOUSEMOTION;
    event.motion.windowID = id;
    event.motion.x = x;
    event.motion.y = y;
    if (!fvm_file_window_event(prompt, &event))
    {
        return 0;
    }
    SDL_zero(event);
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.windowID = id;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    if (!fvm_file_window_event(prompt, &event))
    {
        return 0;
    }
    event.type = SDL_MOUSEBUTTONUP;
    return fvm_file_window_event(prompt, &event);
}


/* EN: Deliver a non-repeated key to the chooser to exercise its registered AS3 callback.
 * RU: Доставить клавишу без повтора для проверки зарегистрированного колбэка AS3. */
static int key(FVM_FileWindow *prompt, Uint32 id, SDL_Keycode code)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_KEYDOWN;
    event.key.windowID = id;
    event.key.keysym.sym = code;
    return fvm_file_window_event(prompt, &event);
}


/* EN: Select the first visible file, then open a fresh chooser and cancel it.
 * RU: Выбрать первый видимый файл, затем открыть новый диалог и отменить его. */
static int exercise(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_FileWindow *prompt;
    FVM_FilePaths *paths = 0;
    Uint32 id;
    const char *leaf;
    int good;
    prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    id = prompt ? prompt_id() : 0;
    good = id && click(prompt, id, 40, 154) && key(prompt, id, SDLK_RETURN) && fvm_file_window_poll(prompt) > 0;
    if (good)
    {
        paths = fvm_file_window_take(prompt);
    }
    leaf = paths ? strrchr(paths->file, '/') : 0;
    good = good && leaf && !strcmp(leaf, "/input.txt") && !paths->next;
    fvm_file_window_free(paths);
    fvm_file_window_close(prompt);
    if (!good)
    {
        fputs("native chooser did not select input.txt\n", stderr);
        return 0;
    }

    prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    id = prompt ? prompt_id() : 0;
    good = id && key(prompt, id, SDLK_ESCAPE) && fvm_file_window_poll(prompt) < 0;
    if (!good)
    {
        fputs("native chooser did not cancel\n", stderr);
    }
    fvm_file_window_close(prompt);
    return good;
}


/* EN: Run one requested execution policy in the isolated test directory.
 * RU: Проверить один указанный режим исполнения в отдельном каталоге теста. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_DesktopWindow *view = 0;
    FVM_ExecutionMode mode;
    int good;
    if (argc != 2 || (strcmp(argv[1], "--no-jit") && strcmp(argv[1], "--jit")))
    {
        return 2;
    }
    mode = !strcmp(argv[1], "--jit") ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    good = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    view = good ? fvm_desktop_window_open("Native chooser test", 320, 240) : 0;
    good = view && exercise(view, context);
    if (view)
    {
        fvm_desktop_window_close(view);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (good)
    {
        printf("PASS native file selection and cancellation (%s)\n", argv[1]);
    }
    return good ? 0 : 1;
}
