/* Copyright (c) 2026 bhgv
 * EN: Drive attached AS1 and AS3 scripts in the installed desktop.
 * RU: Проверить привязанные скрипты AS1 и AS3 в установленной IDE.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Match the current authored line or complete guest Output from the clipboard.
 * RU: Сверить текущую строку исходника или полный вывод гостя из буфера обмена. */
static int copied(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int matches = text && !strcmp(text, expected);
    SDL_free(text);
    return matches;
}


/* EN: Wait for an exact diagnostic marker within a small area of the editor.
 * RU: Дождаться отметки конкретного цвета в небольшой области редактора. */
static int marker(SDL_Renderer *renderer, SDL_Rect region, unsigned int color)
{
    unsigned char pixels[48 * 90 * 3];
    size_t count = (size_t)region.w * region.h * 3;
    if (count > sizeof(pixels) ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < count; i += 3)
    {
        if ((((unsigned int)pixels[i] << 16) | ((unsigned int)pixels[i + 1] << 8) | pixels[i + 2]) == color)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Copy the selected line after the desktop has presented the current stop.
 * RU: Скопировать выделенную строку после отображения текущей остановки. */
static void copy_line(void)
{
    SDL_SetClipboardText("");
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Confirm the edited frame has reached the saved SVG.
 * RU: Убедиться, что изменённый кадр записан в SVG. */
static int timeline_saved(int as1)
{
    FILE *file = fopen("Scene.svg", "r");
    if (!file)
    {
        return 0;
    }
    const char *prefix = as1 ? "I|2|" : "J|2|";
    char row[128];
    int found = 0;
    while (fgets(row, sizeof(row), file))
    {
        if (!strncmp(row, prefix, 4))
        {
            found = 1;
            break;
        }
    }
    fclose(file);
    return found;
}


/* EN: Drive the scene through entry, step, a bound-editor breakpoint and trace.
 * RU: Проверить вход, шаг, точку останова в привязанном редакторе и вывод trace. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;               /* EN/RU: Next UI transition / следующий переход. */
    static unsigned previous;       /* EN/RU: Prior stop fingerprint / отпечаток прежней остановки. */
    const int as1 = getenv("FVM_REPLAY_MOVIE_AS1") != NULL;
    const int timeline = getenv("FVM_REPLAY_TIMELINE_CODE") != NULL;
    const char *entry = as1 ? "var value = 40;" : "var value:Number = 40;";
    const unsigned stop = phase >= 4 ? movie_stop_stamp(renderer) : 0;
    int x, y;
    if (phase == 0 && timeline && pixel(renderer, 226, 144) == 0xe04444)
    {
        phase = 29;
        click(620, 43);
    }
    else if (phase == 30 && pixel(renderer, 650, 51) == 0xffcb71 && pixel(renderer, 523, 59) == 0x324b61)
    {
        click(533, 65);
    }
    else if (phase == 31 && pixel(renderer, 324, 144) == 0x202020)
    {
        click(965, 285);
    }
    else if (phase == 32 && pixel(renderer, 938, 285) == 0x252b2e)
    {
        click(as1 ? 870 : 755, as1 ? 381 : 413);
    }
    else if (phase == 33 && pixel(renderer, 938, 285) == 0x252b2e)
    {
        phase = 2;
        click(807, 285);
    }
    else if (phase == 0 && !timeline && pixel(renderer, 226, 144) == 0xe04444)
    {
        click(112, 54);
    }
    else if (phase == 1 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        context_click(226, 144);
    }
    else if (phase == 2 && pixel(renderer, 228, 145) == 0x293d53)
    {
        click(247, as1 ? 159 : 221);
    }
    else if (phase == 3 && ((timeline && pixel(renderer, 301, 398) == 0x6ba3be) ||
             (pixel(renderer, 300, 392) == 0x6ba3be && pixel(renderer, 288, 418) == 0 &&
              pixel(renderer, 289, 418) == 0xf2f3f1)))
    {
        if (timeline)
        {
            click(335, 419);
        }
        select_all();
        type_text(entry);
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("value = value + 2;");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("trace(value);");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("value = value + 1;");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 4 && stop)
    {
        previous = stop;
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
    }
    else if (phase == 5 && title(renderer, 0x212f3d, &x, &y))
    {
        copy_line();
    }
    else if (phase == 6 && copied(entry))
    {
        puts("PASS bound Debug opened at the first authored line");
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
    }
    else if (phase == 7 && stop && stop != previous)
    {
        previous = stop;
        copy_line();
    }
    else if (phase == 8 && copied("value = value + 2;"))
    {
        puts("PASS bound Debug stepped to the second authored line");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 9 && !title(renderer, 0x212f3d, &x, &y))
    {
        click(136, 397);
    }
    else if (phase == 10 && marker(renderer, (SDL_Rect){264, 410, 22, 72}, 0x785210))
    {
        click(335, 450);
        chord(SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
    }
    else if (phase == 11 && marker(renderer, (SDL_Rect){264, 438, 22, 22}, 0xc92e42))
    {
        previous = stop;
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 12 && stop && stop != previous)
    {
        previous = stop;
        click(883, 150);
    }
    else if (phase == 13 && title(renderer, 0x212f3d, &x, &y))
    {
        copy_line();
    }
    else if (phase == 14 && copied("trace(value);"))
    {
        puts("PASS bound Debug honored the source editor breakpoint");
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
    }
    else if (phase == 15 && stop && stop != previous)
    {
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 16 && !title(renderer, 0x212f3d, &x, &y))
    {
        click(36, 535);
    }
    else if (phase == 17 && copy_movie_output(renderer))
    {
        /* EN/RU: The visible pane now has keyboard focus / видимое окно получило фокус. */
    }
    else if (phase == 18 && copied("42\n"))
    {
        puts("PASS bound Debug produced the exact guest trace");
        if (timeline && !as1)
        {
            phase = 50;
            previous = stop;
            chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        }
        else
        {
            chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        }
    }
    else if (phase == 51 && stop && stop != previous && copy_movie_output(renderer))
    {
        /* EN/RU: Capture the trace from the later frame / скопировать вывод следующего кадра. */
    }
    else if (phase == 52 && copied("42\nLater frame\n"))
    {
        puts("PASS AS3 executed a separate script on the later frame");
        phase = 18;
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
    }
    else if (phase == 19 && timeline && !stop)
    {
        phase = 39;
        click(36, 36);
    }
    else if (phase == 40 && !marker(renderer, (SDL_Rect){150, 380, 40, 10}, 0x2546d4))
    {
        click(967, 20);
    }
    else if (phase == 41 && pixel(renderer, 765, 257) == 0x252b2e)
    {
        click(792, 85);
    }
    else if (phase == 42 && timeline_saved(as1))
    {
        puts("PASS saved the authored frame in the scene SVG");
        phase = 19;
        close_native_window(renderer);
    }
    else if (phase == 19 && !stop)
    {
        close_native_window(renderer);
    }
    else if (phase == 20 && pixel(renderer, 870, 52) == 0x293d53)
    {
        click(630, 119);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 bound source replay phase %d\n", phase);
    ++phase;
}


/* EN: Advance the replay on the owning SDL thread before presenting a frame.
 * RU: Выполнить переход сценария на потоке SDL перед показом кадра. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    advance(renderer);
    present(renderer);
}
