/* Copyright (c) 2026 bhgv
 * EN: Shared input and raster probes for the paired AS3 SDL scenarios.
 * RU: Общие события ввода и проверки растера для парных сценариев AS3 через SDL.
 */
#ifndef IDE_TEST_PAIRED_AS3_INPUT_H
#define IDE_TEST_PAIRED_AS3_INPUT_H
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Send one borrowed input event to the native widget owner.
 * RU: Передать заимствованное событие штатному владельцу виджетов. */
static void post(SDL_Event *event)
{
    if (SDL_PushEvent(event) != 1)
    {
        fprintf(stderr, "AS3 desktop input: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Deliver a native close to the window owned by the active renderer.
 * RU: Передать штатное событие закрытия окну активного владельца отрисовки. */
static void close_native_window(SDL_Renderer *renderer)
{
    SDL_Window *window = SDL_RenderGetWindow(renderer);
    SDL_Event event = {0};
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_CLOSE;
    event.window.windowID = SDL_GetWindowID(window);
    post(&event);
}

/* EN: Click one point in native window pixels.
 * RU: Щёлкнуть в точке нативного окна в пикселях. */
static void click(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    event.button.state = SDL_PRESSED;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    post(&event);
}


/* EN: Select Tutorials from the open Help shelf at the default desktop size.
 * RU: Выбрать уроки из раскрытого меню справки при штатном размере рабочего стола. */
static void click_tutorials(void)
{
    click(870, 378);
}


/* EN: Open a context menu through the native secondary button.
 * RU: Открыть контекстное меню штатной правой кнопкой мыши. */
static void context_click(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_RIGHT;
    event.button.x = x;
    event.button.y = y;
    event.button.state = SDL_PRESSED;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    post(&event);
}


/* EN: Sample one device pixel before the renderer presents the frame.
 * RU: Прочитать один пиксель устройства до показа кадра. */
static unsigned int pixel(SDL_Renderer *renderer, int x, int y)
{
    const SDL_Rect sample = {x, y, 1, 1};
    unsigned char rgb[3];
    if (SDL_RenderReadPixels(renderer, &sample, SDL_PIXELFORMAT_RGB24, rgb, 3) != 0)
    {
        return 0;
    }
    return ((unsigned int)rgb[0] << 16) | ((unsigned int)rgb[1] << 8) | rgb[2];
}


/* EN: Locate the centered file dialog using its two outside margins
 * and primary action. Ordinary text prompts keep their smaller bounds.
 * RU: Найти общий диалог по двум полям и основной кнопке. У запросов
 * обычного текста сохраняются прежние размеры. */
static int file_left, file_top;


/* EN: Match only the common chooser. / RU: Распознать только общий диалог файлов. */
static int file_dialog_visible(SDL_Renderer *renderer)
{
    int width = 0, height = 0;
    SDL_GetRendererOutputSize(renderer, &width, &height);
    file_left = width > 620 ? (width - 620) / 2 : 0;
    file_top = height > 438 ? (height - 438) / 2 : 0;
    return pixel(renderer, file_left + 5, file_top + 5) == 0xeaf0f6 &&
        pixel(renderer, file_left + 615, file_top + 430) == 0xeaf0f6 &&
        pixel(renderer, file_left + 501, file_top + 402) == 0x2269ae;
}


/* EN: Generic editor commands can also bring up a small text prompt.
 * RU: Общие команды редактора могут вызвать и малый запрос текста. */
static int prompt_visible(SDL_Renderer *renderer)
{
    return file_dialog_visible(renderer) || pixel(renderer, 660, 283) == 0x293d53;
}


/* EN: Fingerprint the current source location and stop token in the preview title.
 * RU: Снять отпечаток позиции исходника и номера остановки в заголовке. */
static unsigned movie_stop_stamp(SDL_Renderer *renderer)
{
    const SDL_Rect region = {280, 69, 220, 22};
    unsigned char data[220 * 22 * 3];
    unsigned stamp = 0;
    /* EN/RU: The Project shelf can overlap the right end / полка проекта может закрыть правый край. */
    const int status = pixel(renderer, 710, 80) == 0x395769 ||
        (pixel(renderer, 650, 80) == 0x395769 && pixel(renderer, 690, 80) == 0x395769);
    if (!status ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, data, 220 * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(data); ++i)
    {
        stamp = stamp * 31 + data[i];
    }
    return stamp;
}


/* EN: Find one flat title-band sample and return a point safe for pointer input.
 * RU: Найти ровный участок заголовка и вернуть точку для ввода указателя. */
static int title(SDL_Renderer *renderer, unsigned int color, int *x, int *y)
{
    enum { Width = 820, Height = 480 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {80, 41, Width, Height};
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int row = 2; row < Height - 14; row += 4)
    {
        for (int col = 4; col < Width - 56; col += 4)
        {
            const unsigned char *sample = pixels + (row * Width + col) * 3;
            const unsigned char *tail = sample + (8 * Width + 24) * 3;
            const unsigned int a = ((unsigned)sample[0] << 16) | ((unsigned)sample[1] << 8) | sample[2];
            const unsigned int b = ((unsigned)tail[0] << 16) | ((unsigned)tail[1] << 8) | tail[2];
            if (a == color && b == color)
            {
                *x = region.x + col + 14;
                *y = region.y + row + 4;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Detect glyph coverage in the source field below the title.
 * RU: Найти отрисованные глифы поля исходника под заголовком. */
static int source_visible(SDL_Renderer *renderer, int x, int y)
{
    const SDL_Rect region = {x - 14, y + 17, 200, 30};
    unsigned char pixels[200 * 30 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 200 * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(pixels); i += 3)
    {
        if (pixels[i] >= 100 && pixels[i] <= 183 &&
            pixels[i + 1] > pixels[i + 2] && pixels[i + 2] > pixels[i])
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Send one complete keyboard chord to the focused native control.
 * RU: Передать сочетание клавиш активному нативному контролу. */
static void chord(SDL_Keycode code, SDL_Scancode scan, Uint16 modifiers)
{
    SDL_Event event = {0};
    event.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = code;
    event.key.keysym.scancode = scan;
    event.key.keysym.mod = modifiers;
    post(&event);
    event.type = SDL_KEYUP;
    event.key.state = SDL_RELEASED;
    post(&event);
}


/* EN: Select the focused field's text with the native keyboard shortcut.
 * RU: Выделить текст активного поля штатным сочетанием клавиш. */
static void select_all(void)
{
    chord(SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
}


/* EN: Submit one committed native text event with an exact UTF-8 payload.
 * RU: Передать подтверждённое событие ввода с точным текстом UTF-8. */
static void type_text(const char *text)
{
    SDL_Event event = {0};
    event.type = SDL_TEXTINPUT;
    if (strlen(text) >= sizeof(event.text.text))
    {
        fputs("AS3 desktop text fixture exceeds one SDL text event\n", stderr);
        exit(2);
    }
    snprintf(event.text.text, sizeof(event.text.text), "%s", text);
    post(&event);
}


/* EN: Submit path in the active AS3 dialog, replacing its default if requested.
 * RU: Подтвердить path в активном диалоге AS3, при необходимости заменив начальный путь. */
static void submit_path(const char *path, int replace)
{
    if (path[0] == '/')
    {
        click(file_left + 224, file_top + 23);
        select_all();
        type_text(path);
        click(file_left + 550, file_top + 411);
        return;
    }
    click(310, 194);
    if (replace)
    {
        select_all();
    }
    type_text(path);
    click(285, 266);
}


/* EN: Focus the visible Output title and request a copy of its text.
 * RU: Сфокусировать видимое окно Output через заголовок и запросить копию текста. */
static int copy_movie_output(SDL_Renderer *renderer)
{
    for (int y = 425; y < 510; ++y)
    {
        if (pixel(renderer, 620, y) == 0x6ba3be && pixel(renderer, 640, y) == 0x6ba3be)
        {
            SDL_SetClipboardText("");
            click(620, y);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return 1;
        }
    }
    return 0;
}


#endif
