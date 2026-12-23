/* Copyright (c) 2026 bhgv
 * EN: Verify that the API shelf opens the example for the exact method, property or constant.
 * RU: Убедиться, что полка API открывает пример выбранного метода, свойства или константы.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Ask the active reader to copy its page. Read the resulting bytes on a later frame.
 * RU: Попросить ридер скопировать страницу и прочитать результат в следующем кадре. */
static void copy_example(void)
{
    SDL_SetClipboardText("");
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Check both the localized example heading and the code of the clicked symbol.
 * RU: Проверить локальный заголовок примера и код выбранного символа. */
static int example_matches(const char *heading, const char *code)
{
    char *text = SDL_GetClipboardText();
    int matches = text && strstr(text, heading) && strstr(text, code);
    SDL_free(text);
    return matches;
}


/* EN: Replay two independent API actions in the selected workspace language.
 * RU: Открыть два независимых примера API на выбранном языке рабочего стола. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase, reported;
    const int avm1 = getenv("FVM_REPLAY_API_TUTORIAL_AVM1") != NULL;
    const char *heading = getenv("FVM_REPLAY_API_TUTORIAL_RU") == NULL ? "Example" : "Пример";
    const char *first = avm1 ? "Button.getDepth" : "Array.sort";
    const char *second = avm1 ? "Button._parent" : "Array.CASEINSENSITIVE";
    const char *first_code = avm1 ? "trace(button.getDepth());" : "Array.sort: ";
    const char *second_code = avm1 ? "trace(button._parent._name);" : "items.sort(Array.CASEINSENSITIVE)";
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == 0 && pixel(renderer, 112, 40) == 0xaed4f2 && pixel(renderer, 251, 66) == 0xffffff)
    {
        ++phase;
        click(178, 45);
    }
    else if (phase == 1 && pixel(renderer, 175, 40) == 0xaed4f2)
    {
        ++phase;
        click(158, 66);
        type_text(first);
    }
    else if ((phase == 2 || phase == 7) && pixel(renderer, 251, 130) == 0xe9eff5 &&
             pixel(renderer, 251, 166) != 0xe9eff5)
    {
        ++phase;
        context_click(146, 128);
    }
    else if ((phase == 3 || phase == 8) && pixel(renderer, 149, 129) == 0x293d53)
    {
        ++phase;
        click(170, 173);
    }
    else if ((phase == 4 || phase == 9) && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        copy_example();
    }
    else if (phase == 5 && example_matches(heading, first_code))
    {
        ++phase;
        puts("PASS API Tutorial opened the exact method example");
        click(773, 78);
    }
    else if (phase == 6 && pixel(renderer, 183, 125) != 0xffffff)
    {
        ++phase;
        click(158, 66);
        select_all();
        type_text(second);
    }
    else if (phase == 10 && example_matches(heading, second_code))
    {
        ++phase;
        puts("PASS API Tutorial opened a different example for the property or constant");
        click(773, 78);
    }
    else if (phase == 11 && pixel(renderer, 183, 125) != 0xffffff)
    {
        ++phase;
        close_native_window(renderer);
    }
    else if (phase == 12 && pixel(renderer, 870, 52) == 0x293d53)
    {
        ++phase;
        click(630, 119);
    }
    if (phase != reported)
    {
        reported = phase;
        fprintf(stderr, "AS3 API example replay step %d\n", phase);
        fflush(stdout);
    }
    present(renderer);
}
