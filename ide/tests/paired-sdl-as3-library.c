/* Copyright (c) 2026 bhgv
 * EN: Drive nested artwork and keys through visible AS3 library commands.
 * RU: Редактировать графику и ключи вложенного клипа видимыми командами библиотеки AS3.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

static int step;
static int reopen;
static int static_clip;
static int mixed;
static int frame_x;
static int frame_y;
static int ink_x;
static int ink_y;
static Uint32 artwork_notice;

/* EN/RU: Locate a continuous patch of a known UI color / найти участок известного цвета. */
static int patch(SDL_Renderer *renderer, SDL_Rect region, unsigned int color,
    int width, int height, int *out_x, int *out_y)
{
    enum { MaxWidth = 860, MaxHeight = 510 };
    static unsigned char pixels[MaxWidth * MaxHeight * 3];
    int pitch = region.w * 3;
    if (region.w > MaxWidth || region.h > MaxHeight ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, pitch) != 0)
    {
        return 0;
    }
    for (int y = 0; y + height < region.h; ++y)
    {
        for (int x = 0; x + width < region.w; ++x)
        {
            const unsigned char *a = pixels + y * pitch + x * 3;
            const unsigned char *b = a + width * 3;
            const unsigned char *c = a + height * pitch;
            if ((((unsigned int)a[0] << 16) | ((unsigned int)a[1] << 8) | a[2]) == color &&
                memcmp(a, b, 3) == 0 && memcmp(a, c, 3) == 0)
            {
                *out_x = region.x + x + 1;
                *out_y = region.y + y + 1;
                return 1;
            }
        }
    }
    return 0;
}

/* EN/RU: Use real mouse capture across a stroke or key drag / выполнить штрих или перенос ключа. */
static void drag(int from_x, int to_x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = from_x;
    event.button.y = y;
    post(&event);
    for (int i = 1; i <= 12; ++i)
    {
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = from_x + (to_x - from_x) * i / 12;
        event.motion.y = y;
        post(&event);
    }
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = to_x;
    event.button.y = y;
    post(&event);
}

/* EN/RU: Find a painted color in the table / найти цвет рисунка на столе. */
static int paint(SDL_Renderer *renderer, unsigned int color)
{
    int x, y;
    return patch(renderer, (SDL_Rect){81, 65, 840, 480}, color, 3, 5, &x, &y);
}

/* EN/RU: Wait for an open shelf submenu / дождаться раскрытия меню полки. */
static int pop(SDL_Renderer *renderer, int y)
{
    return pixel(renderer, 668, y) == 0x293d53;
}

/* EN: Distinguish the two successful apply receipts painted on the console rail.
 * RU: Различить два подтверждения применения на верхней панели. */
static Uint32 receipt(SDL_Renderer *renderer)
{
    const SDL_Rect region = {431, 8, 552, 21};
    unsigned char pixels[552 * 21 * 3];
    Uint32 checksum = 0;
    if (pixel(renderer, region.x, region.y) != 0x28554a ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 552 * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        checksum = (checksum << 5) - checksum + pixels[i];
    }
    return checksum;
}

/* EN: Let the paired view acknowledge its ticket before the next shelf click.
 * RU: Дать парному представлению подтвердить билет перед следующим нажатием полки. */
static Uint32 SDLCALL shelf_event(Uint32 interval, void *data)
{
    SDL_Point *point = data;
    (void)interval;
    click(point->x, point->y);
    free(point);
    return 0;
}

/* EN/RU: Queue a mouse click outside the paint callback / отложить нажатие после отрисовки. */
static void shelf_click(int x, int y)
{
    SDL_Point *point = malloc(sizeof(*point));
    if (point == NULL) { exit(2); }
    point->x = x;
    point->y = y;
    if (SDL_AddTimer(100, shelf_event, point) == 0) { exit(2); }
}

/* EN: Advance the visual workflow when the current panel is acknowledged.
 * RU: Продолжить визуальный сценарий при подтверждении текущей панели. */
static void advance(SDL_Renderer *renderer)
{
    int x, y;
    switch (step)
    {
    case 0:
        if (!paint(renderer, 0xe04444)) { return; }
        shelf_click(962, 254);
        break;
    case 1:
        if (!pop(renderer, 246)) { return; }
        shelf_click(790, static_clip ? 354 : 254);
        break;
    case 2:
        if (static_clip)
        {
            if (!pop(renderer, 246) || pop(renderer, 354)) { return; }
            shelf_click(794, 320);
            step = 4;
            break;
        }
        if (pixel(renderer, 947, 247) != 0x202e40 || !title(renderer, 0x4b657d, &x, &y) ||
            !patch(renderer, (SDL_Rect){x - 18, y + 72, 85, 24}, 0x366e74, 13, 5, &frame_x, &frame_y))
        {
            return;
        }
        if (mixed && !paint(renderer, 0x0d92da))
        {
            return;
        }
        if (reopen)
        {
            click(frame_x + 72, frame_y);
            step = 18;
        }
        else
        {
            drag(frame_x + 24, frame_x + 72, frame_y);
        }
        break;
    case 3:
        if (pixel(renderer, frame_x + 72, frame_y) == 0x366e74) {
            if (ink_x == 0) {
                shelf_click(frame_x, frame_y);
                ink_x = 1;
            }
            return;
        }
        if (pixel(renderer, frame_x + 72, frame_y) != 0x496a78 ||
            pixel(renderer, frame_x + 24, frame_y) != 0x26374a) { return; }
        shelf_click(962, 94);
        break;
    case 4:
        if (!pop(renderer, 85)) { return; }
        shelf_click(794, 94);
        break;
    case 5:
        if (!title(renderer, 0x4b657d, &x, &y) || pixel(renderer, x - 9, y + 32) != 0x366e74 ||
            !patch(renderer, (SDL_Rect){x + 28, y + 22, 260, 100}, 0xffffff, 95, 10, &x, &y)) { return; }
        ink_x = x + 20;
        ink_y = y + 9;
        drag(x + 4, x + 84, ink_y);
        break;
    case 6:
        if (pixel(renderer, ink_x, ink_y) == 0xffffff) { return; }
        shelf_click(962, 60);
        break;
    case 7:
        if (!pop(renderer, 53)) { return; }
        shelf_click(795, 62);
        break;
    case 8:
        artwork_notice = receipt(renderer);
        if (!artwork_notice) { return; }
        shelf_click(962, 60);
        break;
    case 9:
        if (!pop(renderer, 53)) { return; }
        shelf_click(795, 94);
        break;
    case 10:
        if (static_clip)
        {
            if (pixel(renderer, 947, 247) != 0x30445b) { return; }
            shelf_click(962, 60);
            step = 14;
            break;
        }
        if (!title(renderer, 0x4b657d, &x, &y) || abs(x - frame_x) > 25 ||
            abs(y + 83 - frame_y) > 10 || pixel(renderer, frame_x + 72, frame_y) != 0x496a78) { return; }
        shelf_click(962, 60);
        break;
    case 11:
        if (!pop(renderer, 53)) { return; }
        shelf_click(795, 62);
        break;
    case 12:
        if (!receipt(renderer) || receipt(renderer) == artwork_notice) { return; }
        shelf_click(962, 60);
        break;
    case 13:
        if (!pop(renderer, 53)) { return; }
        shelf_click(795, 94);
        break;
    case 14:
        if (pixel(renderer, 947, 247) != 0x30445b || !paint(renderer, 0xe04444)) { return; }
        shelf_click(962, 60);
        break;
    case 15:
        if (!pop(renderer, 53)) { return; }
        shelf_click(790, 95);
        break;
    case 16:
        if (pixel(renderer, 280, 160) != 0x293d53) { return; }
        submit_path("/Saved.svg", 1);
        break;
    case 17:
        if (access("Saved.svg", F_OK) != 0 || pixel(renderer, 280, 160) == 0x293d53) { return; }
        puts(static_clip ? "PASS native library retained edited static clip artwork" :
            "PASS native library retained edited child artwork and keys");
        click(25, 61);
        step = 24;
        break;
    case 19:
        if (pixel(renderer, frame_x + 72, frame_y) != 0x366e74 || !paint(renderer, 0x229955) ||
            (mixed && !paint(renderer, 0x0d92da)))
        {
            return;
        }
        shelf_click(962, 60);
        break;
    case 20:
        if (!pop(renderer, 53)) { return; }
        shelf_click(795, 94);
        break;
    case 21:
        if (pixel(renderer, 947, 247) != 0x30445b || !paint(renderer, 0xe04444)) { return; }
        shelf_click(962, 94);
        break;
    case 22:
        if (!pop(renderer, 85)) { return; }
        shelf_click(795, 194);
        break;
    case 23:
        if (pixel(renderer, 280, 160) != 0x293d53) { return; }
        submit_path("/Library.swf", 1);
        break;
    case 24:
        if (access("Library.swf", F_OK) != 0 || pixel(renderer, 280, 160) == 0x293d53) { return; }
        puts("PASS reopened library timeline and exported its original scene to SWF 9");
        click(25, 61);
        break;
    case 25:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(109, 187);
        break;
    default:
        return;
    }
    fprintf(stdout, "library replay step %d frame %d,%d\n", step, frame_x, frame_y);
    fflush(stdout);
    step++;
}

#include "paired-sdl-as3-nested-brush.inc"

/* EN/RU: Advance only after painting / подавать события после отрисовки. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    static const char *nested_stage; /* EN/RU: Selected nested input pass / выбранный проход. */
    if (present_real == NULL)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (present_real == NULL) { exit(2); }
        reopen = getenv("FVM_LIBRARY_REOPEN") != NULL;
        static_clip = getenv("FVM_LIBRARY_STATIC") != NULL;
        mixed = getenv("FVM_LIBRARY_BITMAP") != NULL;
        nested_stage = getenv("FVM_LIBRARY_NESTED_BRUSH");
    }
    if (nested_stage != NULL)
    {
        nested_brush(renderer, !strcmp(nested_stage, "reopen"));
    }
    else
    {
        advance(renderer);
    }
    present_real(renderer);
}
