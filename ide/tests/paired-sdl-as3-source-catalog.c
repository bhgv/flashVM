/* Copyright (c) 2026 bhgv
 * EN: Expand an API branch and use its two context actions.
 * RU: Раскрыть ветвь API и воспользоваться обеими контекстными командами.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>


/* EN: Leave an empty gate for the controller of this paired test.
 * RU: Оставить пустой файл-сигнал для контроллера парного теста. */
static void gate(const char *name)
{
    FILE *marker = fopen(name, "w");
    if (!marker || fclose(marker))
    {
        exit(2);
    }
}


/* EN: Request a table scroll with Dis suspended, then open Files during the receipt wait.
 * RU: Запросить прокрутку стола при остановленном Dis и открыть «Файлы» в ожидании ответа. */
static Uint32 SDLCALL scroll_and_open(Uint32 delay, void *unused)
{
    SDL_Event event = {0};
    (void)unused;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = -1;
    event.wheel.preciseY = -1;
    event.wheel.mouseX = 880;
    event.wheel.mouseY = 530;
    post(&event);
    click(968, 20);
    return 0;
}

/* EN: Post physical right-click transitions on a catalog row.
 * RU: Отправить переходы ПКМ по строке каталога. */
static void secondary(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_RIGHT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    post(&event);
}

/* EN: Detect a changed visible row even if it retains its alternating background.
 * RU: Найти изменение видимой строки при сохранении фона. */
static unsigned long row(SDL_Renderer *renderer)
{
    const SDL_Rect sample = {111, 121, 112, 16};
    unsigned char pixels[112 * 16 * 3];
    unsigned long result = 0;
    if (SDL_RenderReadPixels(renderer, &sample, SDL_PIXELFORMAT_RGB24, pixels, 112 * 3))
    {
        exit(2);
    }
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        result = result * 31 + pixels[i];
    }
    return result;
}


/* EN: Match an in-class category band without matching its localized glyphs.
 * RU: Найти полосу категории внутри класса независимо от языка надписи. */
static int category_visible(SDL_Renderer *renderer)
{
    for (int y = 110; y < 200; ++y)
    {
        if (pixel(renderer, 247, y) == 0xd2dfea)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Verify the first bytes persisted by ordinary Ctrl+S.
 * RU: Проверить первые байты, сохранённые обычной командой Ctrl+S. */
static int saved(void)
{
    const char expected[] = "Array.CASEINSENSITIVE";
    char text[sizeof(expected) - 1];
    FILE *source = fopen("Outline.as3", "rb");
    if (!source)
    {
        return 0;
    }
    const int exact = fread(text, 1, sizeof(text), source) == sizeof(text) &&
        !memcmp(text, expected, sizeof(text));
    fclose(source);
    return exact;
}


/* EN: Confirm the caret accepted native input while the help article was still minimized.
 * RU: Сверить нативный ввод с каретки, пока статья справки остаётся свёрнутой. */
static int edit_saved(void)
{
    const char expected[] = "// edited after help\n";
    char text[sizeof(expected) - 1];
    FILE *source = fopen("Outline.as3", "rb");
    if (!source)
    {
        return 0;
    }
    const int exact = fseek(source, -(long)sizeof(text), SEEK_END) == 0 &&
        fread(text, 1, sizeof(text), source) == sizeof(text) && !memcmp(text, expected, sizeof(text));
    fclose(source);
    return exact;
}


/* EN: Inspect the text copied by the running reader, including off-screen sections.
 * RU: Сверить текст, скопированный ридером, включая разделы за пределами экрана. */
static int article_copied(const char *declaration, const char *contract, const char *example)
{
    char *text = SDL_GetClipboardText();
    int exact = text && strstr(text, declaration) && strstr(text, contract) && strstr(text, example);
    SDL_free(text);
    return exact;
}


/* EN: Act only on visible branch and reader transitions.
 * RU: Действовать только после видимых переходов дерева и окна справки. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase;
    int width, height; /* EN/RU: Actual SDL renderer output / фактический размер вывода SDL. */
    static unsigned long closed, expanded;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == 0 && pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        ++phase;
        click(178, 45);
    }
    else if (phase == 1 && pixel(renderer, 175, 40) == 0xaed4f2 &&
             pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        closed = row(renderer);
        ++phase;
        click(158, 66);
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        chord(SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
    }
    else if (phase == 2 && row(renderer) != closed && category_visible(renderer))
    {
        puts("PASS AS3 expanded an API class with the arrow keys and grouped its symbols");
        fflush(stdout);
        expanded = row(renderer);
        ++phase;
        click(158, 66);
        type_text("Array.CASEINSENSITIVE");
    }
    else if (phase == 3 && pixel(renderer, 251, 130) == 0xe9eff5 && row(renderer) != expanded)
    {
        expanded = row(renderer);
        ++phase;
        secondary(146, 128);
    }
    else if (phase == 4 && pixel(renderer, 149, 129) == 0x293d53)
    {
        ++phase;
        click(170, 143);
    }
    else if (phase == 5 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        click(210, 232);
    }
    else if (phase == 6 && pixel(renderer, 738, 140) == 0xcfe8fb)
    {
        ++phase;
        puts("PASS AS3 followed the localized ZIP reference link on a white page");
        fflush(stdout);
        SDL_SetClipboardText("");
        click(601, 255);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 7 && article_copied("CASEINSENSITIVE:uint = 1", "Игнорирует", "items.sort(Array.CASEINSENSITIVE)"))
    {
        ++phase;
        puts("PASS AS3 read the Russian constant declaration, behavior and working sorting example from ZIP");
        fflush(stdout);
        click(749, 78);
    }
    else if (phase == 8 && pixel(renderer, 183, 125) != 0xffffff && row(renderer) == expanded)
    {
        ++phase;
        click(39, 320);
    }
    else if (phase == 9 && pixel(renderer, 183, 125) == 0xffffff && pixel(renderer, 738, 140) == 0xcfe8fb)
    {
        ++phase;
        puts("PASS AS3 restored minimized help from its shelf card");
        fflush(stdout);
        click(773, 78);
    }
    else if (phase == 10 && pixel(renderer, 183, 125) != 0xffffff && row(renderer) == expanded)
    {
        ++phase;
        click(146, 128);
        click(146, 128);
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 11 && saved() && row(renderer) == expanded)
    {
        ++phase;
        puts("PASS AS3 inserted the selected API constant by double-click and saved it");
        fflush(stdout);
        secondary(146, 128);
    }
    else if (phase == 12 && pixel(renderer, 149, 129) == 0x293d53)
    {
        ++phase;
        click(170, 173);
    }
    else if (phase == 13 && pixel(renderer, 183, 125) == 0xffffff)
    {
        phase = 32;
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 32 && article_copied("Array.CASEINSENSITIVE", "items.sort(Array.CASEINSENSITIVE)", "trace(result)"))
    {
        phase = 14;
        puts("PASS AS3 opened the selected constant's example from the context menu");
        fflush(stdout);
        click(773, 78);
    }
    else if (phase == 14 && pixel(renderer, 183, 125) != 0xffffff && row(renderer) == expanded)
    {
        ++phase;
        click(158, 66);
        select_all();
        type_text("flash.utils.setTimeout");
    }
    else if (phase == 15 && pixel(renderer, 251, 148) == 0xf6f8fc && row(renderer) != expanded)
    {
        ++phase;
        secondary(146, 148);
    }
    else if (phase == 16 && pixel(renderer, 149, 149) == 0x293d53)
    {
        ++phase;
        click(170, 163);
    }
    else if (phase == 17 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        SDL_SetClipboardText("");
        click(601, 255);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 18 && article_copied("closure:Function, delay:Number, ...arguments):uint",
             "Delay in milliseconds", "}, 250, "))
    {
        ++phase;
        puts("PASS AS3 read the English function signature, parameter units and timer example from ZIP");
        fflush(stdout);
        click(749, 78);
    }
    else if (phase == 19 && pixel(renderer, 183, 125) != 0xffffff)
    {
        ++phase;
        click(323, 45);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        type_text("// edited after help\n");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 20 && edit_saved())
    {
        ++phase;
        puts("PASS AS3 edited and saved with help minimized");
        fflush(stdout);
        gate("table-ready");
        if (!SDL_AddTimer(20, scroll_and_open, NULL))
        {
            exit(2);
        }
    }
    else if (phase == 21 && pixel(renderer, 970, 29) == 0xffca6d && pixel(renderer, 915, 12) != 0x4e5355)
    {
        ++phase;
        present(renderer);
        /* A 4K viewport exceeds the old size cap. / Размер 4K превышает старый предел. */
        SDL_SetWindowSize(SDL_RenderGetWindow(renderer), 3840, 2160);
        return;
    }
    else if (phase == 22 && SDL_GetRendererOutputSize(renderer, &width, &height) == 0 &&
             width == 3840 && height == 2160 && pixel(renderer, 3810, 29) == 0xffca6d &&
             pixel(renderer, 2, 2140) != 0 && pixel(renderer, 3838, 2140) != 0)
    {
        ++phase;
        gate("table-shifted");
        puts("PASS AS3 repainted the resized native window while Dis was paused");
        fflush(stdout);
    }
    else if (phase == 23 && pixel(renderer, 3755, 12) == 0x4e5355)
    {
        ++phase;
        puts("PASS AS3 enabled the open Files menu when the viewport reply arrived");
        fflush(stdout);
        click(3808, 20);
    }
    else if (phase == 24 && pixel(renderer, 3810, 29) != 0xffca6d)
    {
        ++phase;
        puts("PASS AS3 clicked the Files control at the new right edge");
        fflush(stdout);
        present(renderer);
        SDL_SetWindowSize(SDL_RenderGetWindow(renderer), 1000, 600);
        return;
    }
    else if (phase == 25 && SDL_GetRendererOutputSize(renderer, &width, &height) == 0 &&
             width == 1000 && height == 600 && pixel(renderer, 948, 9) != 0)
    {
        ++phase;
        click(968, 20);
    }
    else if (phase == 26 && pixel(renderer, 970, 29) == 0xffca6d && pixel(renderer, 915, 12) == 0x4e5355)
    {
        ++phase;
        puts("PASS AS3 restored the native width and its Files hit target");
        fflush(stdout);
        close_native_window(renderer);
    }
    present(renderer);
}
