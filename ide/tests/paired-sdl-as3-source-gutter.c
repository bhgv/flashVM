/* Copyright (c) 2026 bhgv
 * EN: Drive source marks, a shelf divider and a real Dis breakpoint through SDL.
 * RU: Проверить отметки, разделитель полки и настоящую точку Dis через SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

enum
{
    Paper = 0xfff3cf,      /* EN/RU: Gutter / колонка. */
    Ink = 0x544725,        /* EN/RU: Numbers / номера. */
    Unsaved = 0xf39932,    /* EN/RU: Draft change / несохранённая правка. */
    Saved = 0x3278cf,      /* EN/RU: Saved change / сохранённая правка. */
    Bookmark = 0x246dcc,   /* EN/RU: Bookmark / закладка. */
    Breakpoint = 0xc92e42  /* EN/RU: Confirmed debugger point / подтверждённая точка. */
};


/* EN: Identify the visible gutter by its paper near the top of the editor.
 * RU: Найти видимую колонку по фону у начала редактора. */
static int gutter(SDL_Renderer *renderer)
{
    for (int x = 170; x < 355; ++x)
    {
        if (pixel(renderer, x + 3, 34) == Paper && pixel(renderer, x + 13, 34) == Paper)
        {
            return x + 3;
        }
    }
    return 0;
}


/* EN: Find a single marker in its probe column, reading only the bounded visible rows.
 * RU: Найти отметку в её столбце, читая только видимые строки. */
static int mark(SDL_Renderer *renderer, int x, unsigned color)
{
    for (int y = 35; y < 225; ++y)
    {
        if (pixel(renderer, x, y) == color)
        {
            return y;
        }
    }
    return 0;
}


/* EN: Read a dark number in the first few rows of the gutter.
 * RU: Найти тёмный номер в первых строках колонки. */
static int numbered(SDL_Renderer *renderer, int left)
{
    enum { Width = 19, Height = 33 };
    const SDL_Rect region = {left + 8, 35, Width, Height};
    unsigned char data[Width * Height * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, data, Width * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(data); i += 3)
    {
        if (data[i] < ((Ink >> 16) + 60) && data[i + 1] < (((Ink >> 8) & 255) + 60))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Post a held drag sample or transition on the divider.
 * RU: Передать движение или нажатие мыши на разделителе. */
static void pointer(Uint32 type, int x, int y)
{
    SDL_Event event = {0};
    event.type = type;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = y;
    }
    else
    {
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = y;
    }
    post(&event);
}


/* EN: Compare the editor's exact clipboard prefix, including line terminators.
 * RU: Сверить точное начало текста в буфере, включая переводы строк. */
static int copied(const char *prefix)
{
    char *text = SDL_GetClipboardText();
    const int same = text != NULL && !strncmp(text, prefix, strlen(prefix));
    SDL_free(text);
    return same;
}


/* EN: Press or release Ctrl as an independent input transition during a drag.
 * RU: Отправить отдельное нажатие или отпускание Ctrl во время перетаскивания. */
static void control_key(int down)
{
    SDL_Event event = {0};
    event.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    event.key.state = down ? SDL_PRESSED : SDL_RELEASED;
    event.key.keysym.sym = SDLK_LCTRL;
    event.key.keysym.scancode = SDL_SCANCODE_LCTRL;
    event.key.keysym.mod = down ? KMOD_LCTRL : KMOD_NONE;
    post(&event);
}


/* EN: Return a point just inside the source, to the right of the paper separator.
 * RU: Вернуть точку внутри исходника сразу за разделителем колонки. */
static int code_origin(SDL_Renderer *renderer, int left)
{
    int x = left + 10;
    while (x < left + 48 && pixel(renderer, x, 34) == Paper)
    {
        ++x;
    }
    return x + 3;
}


/* EN: Test field drag selection, then whole-line selection and move/copy.
 * RU: Проверить выделение в поле мышью, затем выделение строки, перенос и копирование. */
static int selection_step(SDL_Renderer *renderer, int left, int phase)
{
    const int code = code_origin(renderer, left);
    switch (phase)
    {
    case -8:
        if (!numbered(renderer, left))
        {
            return 0;
        }
        SDL_SetClipboardText("");
        pointer(SDL_MOUSEBUTTONDOWN, code, 40);
        pointer(SDL_MOUSEMOTION, code + 150, 40);
        pointer(SDL_MOUSEBUTTONUP, code + 150, 40);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        control_key(0);
        break;
    case -7:
        if (!copied("implement Probe;") || !numbered(renderer, left))
        {
            return 0;
        }
        puts("PASS AS3 selected source text by dragging inside the native field");
        /* EN: Copy does not dirty the view. Queue the next input before the renderer goes idle.
         * RU: Копирование не меняет вид. Отправить следующий ввод до остановки перерисовки. */
        SDL_SetClipboardText("");
        click(left + 14, 40);
        click(left + 14, 40);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        control_key(0);
        break;
    case -6:
        if (!copied("implement Probe;\n"))
        {
            return 0;
        }
        puts("PASS AS3 selected a full source line including its newline");
        pointer(SDL_MOUSEBUTTONDOWN, code + 26, 40);
        pointer(SDL_MOUSEMOTION, code, 77);
        pointer(SDL_MOUSEBUTTONUP, code, 77);
        break;
    case -5:
    case -3:
    case -1:
        SDL_SetClipboardText("");
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        control_key(0);
        break;
    case -4:
        if (!copied("include \"sys.m\";\nimplement Probe;\n"))
        {
            return 0;
        }
        puts("PASS AS3 moved the selected line through a drag");
        click(left + 14, 60);
        click(left + 14, 60);
        pointer(SDL_MOUSEBUTTONDOWN, code + 26, 60);
        pointer(SDL_MOUSEMOTION, code, 40);
        control_key(1);
        pointer(SDL_MOUSEBUTTONUP, code, 40);
        control_key(0);
        break;
    case -2:
        if (!copied("implement Probe;\ninclude \"sys.m\";\nimplement Probe;\n"))
        {
            return 0;
        }
        puts("PASS AS3 copied the selected line with Ctrl pressed only at release");
        click(left + 14, 77);
        click(left + 14, 77);
        chord(SDLK_DELETE, SDL_SCANCODE_DELETE, KMOD_NONE);
        break;
    default:
        return 0;
    }
    return 1;
}


/* EN: Require raster evidence after each input, save and debugger receipt.
 * RU: Проверять видимый растр после ввода, записи и подтверждения отладчика. */
static void advance(SDL_Renderer *renderer)
{
    static int phase = -8;  /* EN/RU: Last transition / последний переход. */
    static int origin; /* EN/RU: Initial divider position / исходное положение разделителя. */
    static int row;    /* EN/RU: First bookmarked row pixel / пиксель первой закладки. */
    static int step;   /* EN/RU: Logical line spacing / высота строки. */
    int left = gutter(renderer);
    int blue = left ? mark(renderer, left + 18, Bookmark) : 0;
    if (phase < 0 && left && selection_step(renderer, left, phase))
    {
        fprintf(stderr, "AS3 source selection phase %d\n", phase);
    }
    else if (phase == 0 && left && copied("implement Probe;\ninclude \"sys.m\";\nProbe:"))
    {
        origin = left;
        context_click(left + 14, 40);
        click(left + 22, 72);
    }
    else if (phase == 1 && blue)
    {
        row = blue;
        click(left + 72, 43);
        chord(SDLK_HOME, SDL_SCANCODE_HOME, KMOD_CTRL);
        type_text("# inserted\n");
    }
    else if (phase == 2 && blue > row && mark(renderer, left + 1, Unsaved))
    {
        step = blue - row;
        puts("PASS AS3 gutter numbers, bookmark relocation and unsaved change");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    }
    else if (phase == 3 && blue && mark(renderer, left + 1, Saved) && !mark(renderer, left + 1, Unsaved))
    {
        puts("PASS AS3 gutter switched to saved change after the disk receipt");
        pointer(SDL_MOUSEBUTTONDOWN, origin - 2, 123);
        pointer(SDL_MOUSEMOTION, origin + 26, 123);
    }
    else if (phase == 4 && left >= origin + 20 && blue)
    {
        pointer(SDL_MOUSEBUTTONUP, origin + 26, 123);
        pointer(SDL_MOUSEBUTTONDOWN, left - 2, 123);
        pointer(SDL_MOUSEMOTION, origin - 23, 123);
    }
    else if (phase == 5 && left && left <= origin - 16 && blue)
    {
        puts("PASS AS3 resized the shelf in both directions and kept the gutter aligned");
        pointer(SDL_MOUSEBUTTONUP, origin - 23, 123);
        click(left + 58, 42);
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 6 && left && pixel(renderer, 700, 15) == 0x395769)
    {
        click(left + 72, row + 8 * step + 3);
        chord(SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
    }
    else if (phase == 7 && left && mark(renderer, left + 18, Breakpoint))
    {
        click(left + 72, row + 8 * step + 3);
        chord(SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
    }
    else if (phase == 8 && left && !mark(renderer, left + 18, Breakpoint))
    {
        puts("PASS AS3 gutter drew and cleared a confirmed Dis breakpoint");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
    }
    else if (phase == 9 && pixel(renderer, 700, 15) != 0x395769)
    {
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 gutter phase %d\n", phase);
    ++phase;
    fflush(stdout);
}


/* EN: Sample the completed SDL back buffer, then present once.
 * RU: Проверить готовый буфер SDL, затем показать кадр один раз. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        if (!present)
        {
            exit(2);
        }
    }
    advance(renderer);
    present(renderer);
}
