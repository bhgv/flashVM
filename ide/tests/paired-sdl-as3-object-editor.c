/* Copyright (c) 2026 bhgv
 * EN: Open, diagnose and run bound AS2 source on a contour of an existing timeline.
 * RU: Открыть, диагностировать и запустить код AS2 для контура готового таймлайна.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

/* EN: Post a secondary press/release at the canvas target.
 * RU: Отправить нажатие и отпускание ПКМ по цели на холсте. */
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


/* EN: Match an exact overlay color within a bounded region of the recorded IDE.
 * RU: Найти точный цвет наложения внутри ограниченной области записываемой IDE. */
static int marked(SDL_Renderer *renderer, SDL_Rect region, unsigned color)
{
    unsigned char pixels[191 * 170 * 3];
    const size_t size = (size_t)region.w * region.h * 3;
    if (size > sizeof(pixels) ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < size; i += 3)
    {
        const unsigned sample = ((unsigned)pixels[i] << 16) | ((unsigned)pixels[i + 1] << 8) | pixels[i + 2];
        if (sample == color || (color == 0x1687df &&
            pixels[i + 2] > pixels[i] + 35 && pixels[i + 1] > pixels[i] + 15))
        {
            return 1;
        }
    }
    return 0;
}

/* EN: Observe either the balloon or the underline in the bound source viewport.
 * RU: Наблюдать балун или подчёркивание в поле привязанного исходника. */
static int diagnostic(SDL_Renderer *renderer, unsigned color)
{
    const SDL_Rect source = {264, 409, 191, 170};
    return marked(renderer, source, color);
}


/* EN: Confirm the launched movie executed member access in its MovieClip context.
 * RU: Сверить выполнение обращения к полю в контексте MovieClip запущенного ролика. */
static int rotation_traced(void)
{
    char *text = SDL_GetClipboardText();
    int rotated = text && strstr(text, "ROTATION:2");
    SDL_free(text);
    return rotated;
}


/* EN: Follow the visible error and both commands through the shared Build menu.
 * RU: Проверить видимую ошибку и обе команды через общее меню сборки. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase = -2; /* EN/RU: Begin with the existing scene's selection / начать с выделения в готовой сцене. */
    const SDL_Rect contour = {207, 123, 48, 46};
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == -2 && pixel(renderer, 226, 144) == 0xe04444)
    {
        ++phase;
        click(112, 54);
    }
    else if (phase == -1 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        ++phase;
        click(226, 144);
    }
    else if (phase == 0 && marked(renderer, contour, 0x1687df))
    {
        ++phase;
        puts("PASS AS3 selected artwork on an existing scene timeline");
        fflush(stdout);
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        secondary(226, 144);
    }
    else if (phase == 1 && pixel(renderer, 228, 145) == 0x293d53)
    {
        ++phase;
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        click(247, 190);
    }
    else if (phase == 2 && pixel(renderer, 300, 392) == 0x6ba3be &&
             pixel(renderer, 267, 418) == 0 && pixel(renderer, 268, 418) == 0xf2f3f1)
    {
        ++phase;
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        type_text("// Ж 🚀");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("this._rotation += ;");
        chord(SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
    }
    else if (phase == 3 && diagnostic(renderer, 0xffeaf0) && diagnostic(renderer, 0xbf3a1e))
    {
        ++phase;
        puts("PASS the bound AS2 compiler marked the source and displayed its diagnostic balloon");
        fflush(stdout);
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 4 && !diagnostic(renderer, 0xffeaf0) && diagnostic(renderer, 0xbf3a1e))
    {
        ++phase;
        chord(SDLK_F8, SDL_SCANCODE_F8, KMOD_NONE);
    }
    else if (phase == 5 && diagnostic(renderer, 0xffeaf0))
    {
        ++phase;
        puts("PASS Escape hid the message and F8 reopened it on the same error");
        fflush(stdout);
        click(302, 420);
        select_all();
        type_text("this._rotation += 2;");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("this.gotoAndPlay(1);");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("trace(\"ROTATION:\" + ");
        type_text("this._rotation);");
        chord(SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
    }
    else if (phase == 6 && pixel(renderer, 431, 8) == 0x28554a && !diagnostic(renderer, 0xffeaf0))
    {
        ++phase;
        click(968, 346);
    }
    else if (phase == 7 && pixel(renderer, 970, 356) == 0xffca6d &&
             pixel(renderer, 915, 339) == 0x4e5355)
    {
        ++phase;
        click(894, 346);
    }
    else if (phase == 8 && pixel(renderer, 800, 542) == 0xf2f3f1 &&
             pixel(renderer, 431, 8) == 0x28554a)
    {
        ++phase;
        SDL_SetClipboardText("");
        click(800, 542);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 9 && rotation_traced())
    {
        ++phase;
        puts("PASS Build Run opened a movie for the bound AS2 rotation script");
        fflush(stdout);
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        close_native_window(renderer);
    }
    else if (phase == 9)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 10 && pixel(renderer, 870, 52) == 0x293d53)
    {
        ++phase;
        click(630, 119);
    }
    present(renderer);
}
