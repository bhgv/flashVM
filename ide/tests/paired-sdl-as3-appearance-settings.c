/* Copyright (c) 2026 bhgv
 * EN: Choose desktop theme and editor size from the right shelf and verify restart.
 * RU: Выбрать тему и кегль с правой полки и проверить перезапуск.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static int step;
static int baseline;
#define CAPTION_BYTES (44 * 19 * 3)
static unsigned char english[CAPTION_BYTES];

/* EN/RU: Measure the source glyphs on the active editor's first line / измерить глифы первой строки. */
static int glyph_span(SDL_Renderer *renderer)
{
    enum { Span = 280, Lines = 32 };
    int x, y, col, row, first = Span, last = -1;
    unsigned char data[Span * Lines * 3];
    SDL_Rect text;
    if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y))
    {
        return 0;
    }
    text = (SDL_Rect){x - 14, y + 20, Span, Lines};
    if (SDL_RenderReadPixels(renderer, &text, SDL_PIXELFORMAT_RGB24, data, Span * 3) != 0)
    {
        return 0;
    }
    for (row = 0; row < Lines; ++row)
    {
        for (col = 0; col < Span; ++col)
        {
            const unsigned char *glyph = data + (row * Span + col) * 3;
            if (glyph[0] >= 100 && glyph[1] > glyph[2] && glyph[2] > glyph[0])
            {
                if (first > col) { first = col; }
                if (last < col) { last = col; }
            }
        }
    }
    return last - first + 1;
}

/* EN/RU: Copy the Files caption independently of the workspace / скопировать подпись кнопки Files. */
static int caption(SDL_Renderer *renderer, unsigned char *pixels)
{
    const SDL_Rect region = {17, 51, 44, 19};
    return SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 44 * 3) == 0;
}

static void verify_restored(SDL_Renderer *renderer)
{
    int width;
    unsigned char actual[CAPTION_BYTES], saved[CAPTION_BYTES];
    FILE *fixture;
    if (pixel(renderer, 10, 10) != 0x1a212d)
    {
        return;
    }
    fixture = fopen("baseline-width", "r");
    if (fixture == NULL || fscanf(fixture, "%d", &baseline) != 1 || fclose(fixture) != 0)
    {
        exit(2);
    }
    width = glyph_span(renderer);
    if (width < baseline * 5 / 4)
    {
        return;
    }
    fixture = fopen("russian-caption", "rb");
    if (fixture == NULL || fread(saved, 1, sizeof(saved), fixture) != sizeof(saved) || fclose(fixture) != 0)
    {
        exit(2);
    }
    if (!caption(renderer, actual) || memcmp(actual, saved, sizeof(actual)) != 0)
    {
        return;
    }
    puts("PASS AS3 restored the theme, editor size and Russian interface after reopening");
    fflush(stdout);
    click(25, 61);
    step = 11;
}

static void advance(SDL_Renderer *renderer)
{
    FILE *fixture;
    unsigned char localized[CAPTION_BYTES];
    const unsigned int panel = pixel(renderer, 668, 177);
    const unsigned int font = pixel(renderer, 872, 217);
    switch (step)
    {
    case 0:
        if (getenv("FVM_REOPEN_AS3_APPEARANCE") != NULL)
        {
            verify_restored(renderer);
            return;
        }
        baseline = glyph_span(renderer);
        if (baseline < 55 || pixel(renderer, 10, 10) != 0x26374a || !caption(renderer, english))
        {
            return;
        }
        click(962, 253);
        break;
    case 1:
        if (pixel(renderer, 947, 282) != 0x30445b) { return; }
        click(962, 190);
        break;
    case 2:
        if (panel != 0x293d53) { return; }
        click(795, 289);
        break;
    case 3:
        if (panel != 0x293d53 || pixel(renderer, 806, 217) != 0x30445b) { return; }
        click(858, 224);
        break;
    case 4:
        if (pixel(renderer, 10, 10) != 0x1a212d) { return; }
        click(962, 190);
        break;
    case 5:
        if (panel != 0x293d53) { return; }
        click(795, 321);
        break;
    case 6:
        if (panel != 0x293d53 || (font != 0x30445b && font != 0x405e78)) { return; }
        click(899, 224);
        break;
    case 7:
        if (glyph_span(renderer) < baseline * 5 / 4) { return; }
        fixture = fopen("baseline-width", "w");
        if (fixture == NULL || fprintf(fixture, "%d\n", baseline) < 0 || fclose(fixture) != 0) { exit(2); }
        click(962, 190);
        break;
    case 8:
        if (panel != 0x293d53) { return; }
        click(795, 255);
        break;
    case 9:
        if (panel != 0x293d53 || pixel(renderer, 668, 305) == 0x293d53) { return; }
        click(795, 255);
        break;
    case 10:
        if (!caption(renderer, localized) || memcmp(english, localized, sizeof(localized)) == 0) { return; }
        fixture = fopen("russian-caption", "wb");
        if (fixture == NULL || fwrite(localized, 1, sizeof(localized), fixture) != sizeof(localized) ||
            fclose(fixture) != 0) { exit(2); }
        puts("PASS AS3 applied theme, editor size and Russian interface through visible shelf controls");
        click(25, 61);
        break;
    case 11:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(109, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}

void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (present_real == NULL)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (present_real == NULL) { exit(2); }
    }
    advance(renderer);
    present_real(renderer);
}
