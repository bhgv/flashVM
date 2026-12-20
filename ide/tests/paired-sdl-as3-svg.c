/* Copyright (c) 2026 bhgv
 * EN: Drive SVG Open and Close through the paired AS3 desktop and check the rendered path colors.
 * RU: Проверить Open и Close для SVG через рабочий стол AS3 и сверить цвета контуров.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

static int step; /* Number of admitted replay transitions. */


/* EN: Count pixels of the given fill in the canvas, excluding window chrome.
 * RU: Посчитать пиксели заданной заливки на холсте вне рамок окон. */
static unsigned int fill_area(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 285, Height = 182 };
    const SDL_Rect region = {137, 64, Width, Height};
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread canvas readback. */
    unsigned int matches = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        unsigned int rgb = ((unsigned int)pixels[byte] << 16) |
            ((unsigned int)pixels[byte + 1] << 8) | pixels[byte + 2];
        if (rgb == color)
        {
            ++matches;
        }
    }
    return matches;
}


/* EN: Require visible fill coverage beyond the area of a single palette swatch.
 * RU: Проверить заливку на площади больше одного образца палитры. */
static int has_fill(SDL_Renderer *renderer, unsigned int color)
{
    return fill_area(renderer, color) >= 120;
}


/* EN: Locate the empty upper strip of the SVG paper before replaying a stroke.
 * RU: Найти пустую верхнюю полосу бумаги SVG перед воспроизведением штриха. */
static int paper(SDL_Renderer *renderer, int *px, int *py)
{
    enum { Width = 820, Height = 470 };
    const SDL_Rect region = {81, 65, Width, Height};
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread canvas readback. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int y = 0; y + 10 < Height; y += 2)
    {
        for (int x = 0; x + 120 < Width; x += 2)
        {
            const unsigned char *first = pixels + (y * Width + x) * 3;
            const unsigned char *last = pixels + ((y + 10) * Width + x + 120) * 3;
            if (first[0] == 255 && first[1] == 255 && first[2] == 255 &&
                last[0] == 255 && last[1] == 255 && last[2] == 255)
            {
                *px = region.x + x + 12;
                *py = region.y + y + 10;
                return 1;
            }
        }
    }
    return 0;
}


#include "paired-sdl-as3-svg-shelf.inc"


/* EN: Find the two SVG tools in the window gutter and return the upper button.
 * RU: Найти две кнопки на поле окна SVG и вернуть координаты верхней. */
static int tools(SDL_Renderer *renderer, int pen, int *x, int *y)
{
    enum { Width = 830, Height = 470, Row = Width * 3 };
    const SDL_Rect region = {81, 65, Width, Height};
    static unsigned char pixels[Height * Row]; /* Color probes on the renderer owner. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Row) != 0)
    {
        return 0;
    }
    for (int row = 0; row < Height - 48; ++row)
    {
        for (int col = 0; col < Width - 24; ++col)
        {
            const unsigned char *upper = pixels + row * Row + col * 3;
            const unsigned char *lower = upper + 24 * Row;
            if (upper[0] == (pen ? 0x32 : 0x36) && upper[1] == (pen ? 0x4b : 0x6e) &&
                upper[2] == (pen ? 0x61 : 0x74) && lower[0] == (pen ? 0x36 : 0x32) &&
                lower[1] == (pen ? 0x6e : 0x4b) && lower[2] == (pen ? 0x74 : 0x61))
            {
                *x = region.x + col + 2;
                *y = region.y + row + 2;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Draw an open stroke with genuine SDL press, motion and release events.
 * RU: Нарисовать открытый штрих настоящими событиями нажатия, движения и отпускания SDL. */
static void stroke(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    for (int at = 5; at <= 100; at += 5)
    {
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x + at;
        event.motion.y = y;
        post(&event);
    }
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = x + 100;
    event.button.y = y;
    post(&event);
}


/* EN: Deliver one physical wheel step while Ctrl is held at the given title point.
 * RU: Передать один шаг колеса с зажатым Ctrl в заданной точке заголовка. */
static void zoom_wheel(int x, int y, int delta)
{
    SDL_Event control = {0};
    control.type = SDL_KEYDOWN;
    control.key.state = SDL_PRESSED;
    control.key.keysym.sym = SDLK_LCTRL;
    control.key.keysym.scancode = SDL_SCANCODE_LCTRL;
    control.key.keysym.mod = KMOD_LCTRL;
    post(&control);

    SDL_Event wheel = {0};
    wheel.type = SDL_MOUSEWHEEL;
    wheel.wheel.y = delta;
    wheel.wheel.preciseY = (float)delta;
    wheel.wheel.mouseX = x;
    wheel.wheel.mouseY = y;
    post(&wheel);

    control.type = SDL_KEYUP;
    control.key.state = SDL_RELEASED;
    control.key.keysym.mod = KMOD_NONE;
    post(&control);
}


#include "paired-sdl-as3-pinch.inc"


/* EN: Open, retire and reopen independent vector pane owners using public input.
 * RU: Открыть, закрыть и заново открыть независимые векторные окна штатным вводом. */
static void advance(SDL_Renderer *renderer)
{
    static unsigned int normal_area; /* Unscaled second document's raster. */
    static unsigned char empty_preview[ShelfBytes]; /* First document before the brush edit. */
    int x, y;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 61) != 0x30445b)
        {
            return;
        }
        click(110, 63);
        break;
    case 2:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Контур.svg", 0);
        break;
    case 3:
        if (!has_fill(renderer, 0xe18437) || !has_fill(renderer, 0x741ee9) || !paper(renderer, &x, &y) ||
            !shelf_color(renderer, 0xe18437) || !read_shelf(renderer, empty_preview))
        {
            return;
        }
        puts("PASS AS3 rendered straight and curved SVG paths");
        stroke(x, y);
        break;
    case 4:
        if (!has_fill(renderer, 0x245ac4) || preview_equals(renderer, empty_preview))
        {
            return;
        }
        puts("PASS AS3 committed a native SVG brush stroke");
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 5:
        if (has_fill(renderer, 0x245ac4) || !has_fill(renderer, 0xe18437) ||
            !preview_equals(renderer, empty_preview))
        {
            return;
        }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 6:
        if (!has_fill(renderer, 0x245ac4) || preview_equals(renderer, empty_preview))
        {
            return;
        }
        puts("PASS AS3 undid and restored the SVG brush stroke");
        puts("PASS AS3 refreshed the live shelf thumbnail after drawing, Undo and Redo");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 7:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Копия.svg", 1);
        break;
    case 8:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Копия.svg", F_OK) != 0)
        {
            return;
        }
        chord(SDLK_w, SDL_SCANCODE_W, KMOD_CTRL);
        break;
    case 9:
        if (has_fill(renderer, 0xe18437) || has_fill(renderer, 0x245ac4))
        {
            return;
        }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 10:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Копия.svg", 0);
        break;
    case 11:
        if (!has_fill(renderer, 0xe18437) || !has_fill(renderer, 0x245ac4) || !dock(renderer))
        {
            return;
        }
        puts("PASS AS3 reopened the saved SVG with the stroke");
        break;
    case 12:
        if (has_fill(renderer, 0xe18437) || !shelf_color(renderer, 0xe18437))
        {
            return;
        }
        puts("PASS AS3 copied the saved SVG to the shelf");
        click(25, 166);
        break;
    case 13:
        if (!has_fill(renderer, 0xe18437))
        {
            return;
        }
        puts("PASS AS3 restored the saved SVG from the shelf");
        chord(SDLK_w, SDL_SCANCODE_W, KMOD_CTRL);
        break;
    case 14:
        if (has_fill(renderer, 0xe18437) || has_fill(renderer, 0x245ac4) || shelf_color(renderer, 0xe18437))
        {
            return;
        }
        puts("PASS AS3 discarded the closed SVG thumbnail");
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 15:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/other.svg", 0);
        break;
    case 16:
        if (!has_fill(renderer, 0x19bd85) || has_fill(renderer, 0xe18437) || !dock(renderer))
        {
            return;
        }
        break;
    case 17:
        if (has_fill(renderer, 0x19bd85) || !shelf_color(renderer, 0x19bd85) || shelf_color(renderer, 0xe18437))
        {
            return;
        }
        puts("PASS AS3 replaced the closed SVG window geometry and copied its shelf thumbnail");
        click(25, 166);
        break;
    case 18:
        normal_area = fill_area(renderer, 0x19bd85);
        if (normal_area < 60 || !title(renderer, 0x4b657d, &x, &y))
        {
            return;
        }
        puts("PASS AS3 restored the SVG using its thumbnail");
        zoom_wheel(x, y, 1);
        break;
    case 19:
        if (fill_area(renderer, 0x19bd85) <= normal_area + normal_area / 10 ||
            !title(renderer, 0x4b657d, &x, &y))
        {
            return;
        }
        zoom_wheel(x, y, -1);
        break;
    case 20:
        if (fill_area(renderer, 0x19bd85) != normal_area || pixel(renderer, 90, 590) != 0x192331)
        {
            return;
        }
        puts("PASS AS3 zoomed the SVG window with Ctrl-wheel and restored its fill area");
        zoom_wheel(90, 590, 1);
        break;
    case 21:
        if (fill_area(renderer, 0x19bd85) <= normal_area + normal_area / 10 ||
            pixel(renderer, 90, 590) != 0x192331 || pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        zoom_wheel(90, 590, -1);
        break;
    case 22:
        if (!pinch_roundtrip(renderer, normal_area))
        {
            return;
        }
        if (fill_area(renderer, 0x19bd85) != normal_area || !tools(renderer, 0, &x, &y))
        {
            return;
        }
        puts("PASS AS3 zoomed the desktop with Ctrl-wheel while the rail stayed fixed");
        click(x, y + 24);
        break;
    case 23:
        if (!tools(renderer, 1, &x, &y))
        {
            return;
        }
        puts("PASS AS3 selected Pen via the committed SVG tools");
        click(x + 14, y + 72);
        break;
    case 24:
        if (!tools(renderer, 1, &x, &y) || pixel(renderer, x + 11, y + 68) != 0xe9eff5)
        {
            return;
        }
        click(x + 15, y + 51);
        break;
    case 25:
        if (!tools(renderer, 1, &x, &y) || pixel(renderer, x + 6, y + 62) != 0xe9eff5 ||
            !paper(renderer, &x, &y))
        {
            return;
        }
        stroke(x, y);
        break;
    case 26:
        if (!has_fill(renderer, 0xe04444) || !tools(renderer, 1, &x, &y))
        {
            return;
        }
        click(x, y);
        break;
    case 27:
        if (!tools(renderer, 0, &x, &y))
        {
            return;
        }
        puts("PASS AS3 switched the same document back to Brush");
        click(25, 61);
        break;
    case 28:
        if (pixel(renderer, 85, 125) != 0x30445b)
        {
            return;
        }
        click(110, 125);
        break;
    case 29:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        puts("PASS AS3 opened Save As for the authored Pen stroke");
        submit_path("/Перо.svg", 1);
        break;
    case 30:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Перо.svg", F_OK) != 0)
        {
            return;
        }
        puts("PASS AS3 saved the authored Pen stroke");
        click(25, 61);
        break;
    case 31:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}

#include "paired-sdl-as3-svg-figures.inc"
#include "paired-sdl-as3-svg-paint.inc"
#include "paired-sdl-as3-svg-colors.inc"
#include "paired-sdl-as3-svg-appearance.inc"
#include "paired-sdl-as3-svg-timeline.inc"
#include "paired-sdl-as3-svg-mixed.inc"
#include "paired-sdl-as3-svg-workspace.inc"
#include "paired-sdl-as3-svg-layers.inc"
#include "paired-sdl-as3-svg-keys.inc"
#include "paired-sdl-as3-svg-layerstructure.inc"
#include "paired-sdl-as3-svg-nodes.inc"

/* EN: Run the replay on the owning SDL renderer before its normal presentation.
 * RU: Выполнить сценарий у владельца растеризатора SDL перед обычным показом. */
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
    void (*replay)(SDL_Renderer *) = getenv("FVM_PAIRED_TEST_AS3_FIGURES") ? figures : advance;
    if (getenv("FVM_PAIRED_TEST_AS3_PAINT"))
    {
        replay = advance_paint;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_OPACITY"))
    {
        replay = advance_opacity;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_COLORS"))
    {
        replay = advance_colors;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_TIMELINE"))
    {
        replay = getenv("FVM_PAIRED_TEST_WORKSPACE_SHELF") ? advance_workspace_shelf :
            getenv("FVM_PAIRED_TEST_MIXED_ASSETS") ? advance_mixed :
            getenv("FVM_PAIRED_TEST_NESTED") ? advance_nested :
            getenv("FVM_PAIRED_TEST_TWEENS") ? advance_tweens : advance_timeline;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_APPEARANCE"))
    {
        replay = advance_appearance;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_LAYERS"))
    {
        replay = advance_layers;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_KEYS"))
    {
        replay = getenv("FVM_PAIRED_TEST_KEY_DRAG") ? advance_key_drag : advance_keys;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_STRUCTURE"))
    {
        replay = advance_layerstructure;
    }
    if (getenv("FVM_PAIRED_TEST_AS3_NODES"))
    {
        replay = getenv("FVM_AS3_GEOMETRY") ? advance_geometry : advance_nodes;
    }
    replay(renderer);
    present_real(renderer);
}
