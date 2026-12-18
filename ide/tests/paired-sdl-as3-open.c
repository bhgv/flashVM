/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 Open dialog through real SDL input and rendered state.
 * RU: Проверить AS3-диалог Open через ввод SDL и отрисованное состояние.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>

static int step; /* Number of admitted replay transitions. */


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


/* EN: Find a sample inside the unique resize grip of the single open pane.
 * RU: Найти точку внутри ручки изменения размера единственного открытого окна. */
static int resize_grip(SDL_Renderer *renderer, int *x, int *y)
{
    enum { Width = 820, Height = 490 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {80, 80, Width, Height};
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int row = 2; row < Height - 8; row += 3)
    {
        for (int col = 2; col < Width - 8; col += 3)
        {
            const unsigned char *sample = pixels + (row * Width + col) * 3;
            const unsigned char *tail = sample + (5 * Width + 5) * 3;
            if (sample[0] == 0x73 && sample[1] == 0x94 && sample[2] == 0xaf &&
                tail[0] == 0x73 && tail[1] == 0x94 && tail[2] == 0xaf)
            {
                *x = region.x + col + 2;
                *y = region.y + row + 2;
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


/* EN: Drag a title by a known delta; keep the press, motion and release ordered.
 * RU: Переместить заголовок на заданное смещение с сохранением порядка событий. */
static void drag(int x, int y, int dx, int dy)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    event.button.state = SDL_PRESSED;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.x = x + dx;
    event.motion.y = y + dy;
    event.motion.state = SDL_BUTTON_LMASK;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x + dx;
    event.button.y = y + dy;
    event.button.state = SDL_RELEASED;
    post(&event);
}


/* EN: Select the focused field's text with the native keyboard shortcut.
 * RU: Выделить текст активного поля штатным сочетанием клавиш. */
static void select_all(void)
{
    SDL_Event event = {0};
    event.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = SDLK_a;
    event.key.keysym.scancode = SDL_SCANCODE_A;
    event.key.keysym.mod = KMOD_CTRL;
    post(&event);
    event.type = SDL_KEYUP;
    event.key.state = SDL_RELEASED;
    post(&event);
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
    click(310, 194);
    if (replace)
    {
        select_all();
    }
    type_text(path);
    click(285, 266);
}


/* EN: Advance the replay only after the previous visible result exists.
 * RU: Продвинуть сценарий только после появления предыдущего видимого результата. */
static void advance(SDL_Renderer *renderer)
{
    enum { GrowX = 28, GrowY = 20 };
    static int grip_x, grip_y; /* Resize grip before changing the first pane. */
    static int maximized_y; /* Title sample in the confirmed maximized pane. */
    static int held_x, held_y; /* Point in the first title before moving it. */
    static int inactive_x, inactive_y; /* Point in the unfocused title before activating it. */
    const unsigned int menu = pixel(renderer, 225, 58);
    const unsigned int modal = pixel(renderer, 660, 283);
    struct stat saved_file;
    const struct utimbuf old_times = {1, 1};
    int x, y;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b) { return; }
        click(25, 61);
        break;
    case 1:
    case 4:
    case 11:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 2:
        if (modal != 0x293d53) { return; }
        click(355, 266);
        break;
    case 3:
        if (modal == 0x293d53) { return; }
        puts("PASS AS3 Open cancellation cleared the Limbo dialog");
        click(25, 61);
        break;
    case 5:
        if (modal != 0x293d53) { return; }
        submit_path("/probe-Я.as3", 0);
        break;
    case 6:
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, &held_x, &held_y) ||
            !source_visible(renderer, held_x, held_y)) { return; }
        puts("PASS AS3 received and painted source text through the workspace channel");
        puts("PASS AS3 Open displayed the requested workspace document");
        click(held_x + 24, held_y + 23);
        select_all();
        type_text("trace(\"Я 🚀\");\n");
        drag(held_x, held_y, 75, 120);
        break;
    case 7:
        if (pixel(renderer, held_x + 75, held_y + 120) != 0x4b657d ||
            pixel(renderer, held_x, held_y) == 0x4b657d ||
            !resize_grip(renderer, &grip_x, &grip_y)) { return; }
        puts("PASS AS3 moved the pane by native pointer input");
        click(25, 61);
        break;
    case 8:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(25, 61);
        break;
    case 9:
        if (menu == 0x293d53) { return; }
        drag(grip_x, grip_y, GrowX, GrowY);
        break;
    case 10:
        if (pixel(renderer, grip_x + GrowX, grip_y + GrowY) != 0x7394af ||
            pixel(renderer, grip_x, grip_y) == 0x7394af) { return; }
        click(25, 61);
        break;
    case 12:
        if (modal != 0x293d53) { return; }
        submit_path("/second.as3", 0);
        break;
    case 13:
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, &x, &y) ||
            !title(renderer, 0x3d5369, &inactive_x, &inactive_y) ||
            !source_visible(renderer, x, y)) { return; }
        click(x + 24, y + 23);
        select_all();
        type_text("trace(\"Второй\");\n");
        click(inactive_x, inactive_y);
        break;
    case 14:
        if (pixel(renderer, inactive_x, inactive_y) != 0x4b657d ||
            pixel(renderer, grip_x + GrowX, grip_y + GrowY) != 0x7394af ||
            pixel(renderer, grip_x, grip_y) == 0x7394af) { return; }
        puts("PASS AS3 retained the resized pane after the next Limbo snapshot");
        puts("PASS AS3 switched focus between two workspace panes");
        click(grip_x + GrowX, inactive_y);
        break;
    case 15:
        if (!title(renderer, 0x4b657d, &x, &maximized_y) ||
            pixel(renderer, 850, maximized_y) != 0x4b657d) { return; }
        for (x = 940; x >= 850; --x)
        {
            if (pixel(renderer, x, maximized_y) == 0x4b657d)
            {
                break;
            }
        }
        click(x - 9, maximized_y);
        break;
    case 16:
        if (pixel(renderer, 850, maximized_y) == 0x4b657d ||
            pixel(renderer, grip_x + GrowX, grip_y + GrowY) != 0x7394af) { return; }
        puts("PASS AS3 maximized the pane and restored its previous size");
        click(grip_x + GrowX - 21, inactive_y);
        break;
    case 17:
        if (pixel(renderer, inactive_x, inactive_y) == 0x4b657d ||
            pixel(renderer, 13, 160) != 0x30445b) { return; }
        click(25, 160);
        break;
    case 18:
        if (pixel(renderer, 13, 160) == 0x30445b ||
            !title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 restored the same source document from the Limbo shelf state");
        click(25, 61);
        break;
    case 19:
        if (menu != 0x293d53 || pixel(renderer, 85, 159) != 0x30445b) { return; }
        click(110, 156);
        break;
    case 20:
        if (pixel(renderer, 870, 52) != 0x293d53) { return; }
        click(758, 119);
        break;
    case 21:
        if (pixel(renderer, 870, 52) == 0x293d53 || !title(renderer, 0x4b657d, &x, &y)) { return; }
        puts("PASS AS3 cancelled closing a source with unsaved edits");
        click(25, 61);
        break;
    case 22:
        if (menu != 0x293d53 || pixel(renderer, 85, 127) != 0x30445b) { return; }
        click(110, 125);
        break;
    case 23:
        if (modal != 0x293d53) { return; }
        click(355, 266);
        break;
    case 24:
        if (modal == 0x293d53) { return; }
        puts("PASS AS3 cancelled Save As through the Limbo dialog");
        click(25, 61);
        break;
    case 25:
        if (menu != 0x293d53 || pixel(renderer, 85, 127) != 0x30445b) { return; }
        click(110, 125);
        break;
    case 26:
        if (modal != 0x293d53) { return; }
        submit_path("/копия.as3", 1);
        break;
    case 27:
        if (modal == 0x293d53) { return; }
        if (utime("копия.as3", &old_times) != 0)
        {
            perror("AS3 Save As fixture");
            exit(2);
        }
        puts("PASS AS3 submitted a Unicode Save As path");
        click(25, 61);
        break;
    case 28:
        if (menu != 0x293d53 || pixel(renderer, 85, 94) != 0x30445b) { return; }
        click(110, 93);
        break;
    case 29:
        if (stat("копия.as3", &saved_file) != 0 || saved_file.st_mtime <= old_times.modtime) { return; }
        puts("PASS AS3 Save wrote to the new path after Save As");
        click(25, 61);
        break;
    case 30:
        if (menu != 0x293d53 || pixel(renderer, 85, 159) != 0x30445b) { return; }
        click(110, 156);
        break;
    case 31:
        if (title(renderer, 0x3d5369, &x, &y) || !title(renderer, 0x4b657d, &x, &y)) { return; }
        puts("PASS AS3 closed the focused pane and kept the other document");
        if (utime("second.as3", &old_times) != 0)
        {
            perror("AS3 second editor fixture");
            exit(2);
        }
        click(25, 61);
        break;
    case 32:
        if (menu != 0x293d53 || pixel(renderer, 85, 94) != 0x30445b) { return; }
        click(110, 93);
        break;
    case 33:
        if (stat("second.as3", &saved_file) != 0 || saved_file.st_mtime <= old_times.modtime) { return; }
        puts("PASS AS3 saved the second edited source after switching focus");
        click(25, 61);
        break;
    case 34:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 35:
        if (modal != 0x293d53) { return; }
        submit_path("/копия.as3", 0);
        break;
    case 36:
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, &x, &y) ||
            !title(renderer, 0x3d5369, &inactive_x, &inactive_y) ||
            !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 reopened the saved source from the workspace");
        click(x + 24, y + 23);
        select_all();
        type_text("trace(3);");
        click(25, 61);
        break;
    case 37:
        if (menu != 0x293d53 || pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 187);
        break;
    case 38:
        if (pixel(renderer, 870, 52) != 0x293d53) { return; }
        puts("PASS AS3 asked for confirmation before quitting with unsaved edits");
        click(630, 119);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Observe UI state before calling the real SDL presentation.
 * RU: Проверить состояние интерфейса перед штатным показом SDL. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (!present_real)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (!present_real)
        {
            exit(2);
        }
    }
    advance(renderer);
    present_real(renderer);
}
