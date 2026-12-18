/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 Open dialog through real SDL input and rendered state.
 * RU: Проверить AS3-диалог Open через ввод SDL и отрисованное состояние.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>

static int step = -2; /* Current replay state, starting with keyboard menu navigation. */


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


/* EN: Locate a flat tab background in the visible MDI group.
 * RU: Найти ровный участок фона вкладки видимой группы MDI. */
static int tab_point(SDL_Renderer *renderer, unsigned int color, int *x, int *y)
{
    enum { Width = 850, Height = 470 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {80, 52, Width, Height};
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int row = 0; row < Height - 8; row += 3)
    {
        for (int col = 0; col < Width - 8; col += 3)
        {
            const unsigned char *sample = pixels + (row * Width + col) * 3;
            const unsigned char *tail = sample + (5 * Width + 5) * 3;
            const unsigned int a = ((unsigned int)sample[0] << 16) | ((unsigned int)sample[1] << 8) | sample[2];
            const unsigned int b = ((unsigned int)tail[0] << 16) | ((unsigned int)tail[1] << 8) | tail[2];
            if (a == color && b == color)
            {
                *x = region.x + col + 2;
                *y = region.y + row + 2;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Roll delta detents over an empty part of the table.
 * RU: Прокрутить колесо на delta шагов над свободным местом стола. */
static void wheel(int delta)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = delta;
    event.wheel.preciseY = (float)delta;
    event.wheel.mouseX = 880;
    event.wheel.mouseY = 530;
    post(&event);
}


/* EN: Compare the clipboard on the SDL owner, then release the returned text.
 * RU: Сверить содержимое буфера у владельца SDL и освободить полученный текст. */
static int clipboard_matches(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int matches = text && strcmp(text, expected) == 0;
    SDL_free(text);
    return matches;
}


/* EN: Seed clipboard text as another client would. Abort on a broken fixture.
 * RU: Поместить текст в буфер как внешний клиент. Остановить тест при ошибке SDL. */
static void clipboard_seed(const char *text)
{
    if (SDL_SetClipboardText(text) != 0)
    {
        fprintf(stderr, "AS3 SDL clipboard fixture: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Advance the replay only after the previous visible result exists.
 * RU: Продвинуть сценарий только после появления предыдущего видимого результата. */
static void advance(SDL_Renderer *renderer)
{
    enum { GrowX = 28, GrowY = 20 };
    static int grip_x, grip_y; /* Resize grip before changing the first pane. */
    static int maximized_y; /* Title sample in the confirmed maximized pane. */
    static int tab_x, tab_y; /* Point in the other MDI tab before selecting it. */
    static int group_x, group_y; /* Point in the shared MDI title before moving it. */
    static int group_step; /* Local drag and resize phases within the MDI scenario. */
    static int held_x, held_y; /* Point in the first title before moving it. */
    static int clip_step; /* System clipboard exchange before the first drag. */
    static int inactive_x, inactive_y; /* Point in the unfocused title before activating it. */
    const unsigned int menu = pixel(renderer, 225, 58);
    const unsigned int modal = pixel(renderer, 660, 283);
    struct stat saved_file;
    const struct utimbuf old_times = {1, 1};
    int x, y;
    const char *expected_clipboard = "trace(\"Я 🚀\");\n";
    switch (step)
    {
    case -2:
        if (pixel(renderer, 13, 61) != 0x30445b)
        {
            return;
        }
        chord(SDLK_F10, SDL_SCANCODE_F10, KMOD_NONE);
        break;
    case -1:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b)
        {
            return;
        }
        chord(SDLK_UP, SDL_SCANCODE_UP, KMOD_NONE);
        break;
    case 0:
        if (menu != 0x293d53 || pixel(renderer, 85, 179) != 0x336d73)
        {
            return;
        }
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        break;
    case 1:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x336d73)
        {
            return;
        }
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 4:
    case 13:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 2:
        if (modal != 0x293d53)
        {
            return;
        }
        puts("PASS AS3 keyboard selected and opened the Limbo dialog");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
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
        if (clip_step == 0)
        {
            if (modal == 0x293d53 || !title(renderer, 0x4b657d, &held_x, &held_y) ||
                !source_visible(renderer, held_x, held_y))
            {
                return;
            }
            puts("PASS AS3 received and painted source text through the workspace channel");
            puts("PASS AS3 Open displayed the requested workspace document");
            clipboard_seed("trace(\"Я 🚀\");\r\n");
            click(held_x + 24, held_y + 23);
            select_all();
            chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
            select_all();
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            clip_step++;
            return;
        }
        if (!clipboard_matches(expected_clipboard))
        {
            return;
        }
        if (clip_step == 1)
        {
            clipboard_seed("");
            chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            clip_step++;
            return;
        }
        if (clip_step == 2)
        {
            clipboard_seed("external text before cut");
            chord(SDLK_x, SDL_SCANCODE_X, KMOD_CTRL);
            clip_step++;
            return;
        }
        /* Collapse any stale selection before pasting. A failed cut would leave duplicate bytes. */
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        puts("PASS AS3 exchanged Unicode with the SDL clipboard and ignored empty paste");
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
        chord(SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_NONE);
        wheel(-1);
        break;
    case 10:
        if (pixel(renderer, held_x + 75, held_y) != 0x4b657d ||
            pixel(renderer, held_x + 75, held_y + 120) == 0x4b657d)
        {
            return;
        }
        wheel(1);
        break;
    case 11:
        if (pixel(renderer, held_x + 75, held_y + 120) != 0x4b657d ||
            pixel(renderer, grip_x, grip_y) != 0x7394af)
        {
            return;
        }
        puts("PASS AS3 scrolled the workspace and restored the same window geometry");
        drag(grip_x, grip_y, GrowX, GrowY);
        break;
    case 12:
        if (pixel(renderer, grip_x + GrowX, grip_y + GrowY) != 0x7394af ||
            pixel(renderer, grip_x, grip_y) == 0x7394af) { return; }
        click(25, 61);
        break;
    case 14:
        if (modal != 0x293d53) { return; }
        submit_path("/second.as3", 0);
        break;
    case 15:
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, &x, &y) ||
            !title(renderer, 0x3d5369, &inactive_x, &inactive_y) ||
            !source_visible(renderer, x, y)) { return; }
        grip_y += inactive_y - (held_y + 120);
        click(x + 24, y + 23);
        select_all();
        type_text("trace(\"Второй\");\n");
        click(25, 160);
        break;
    case 16:
        if (pixel(renderer, inactive_x, inactive_y) != 0x4b657d || pixel(renderer, 13, 160) != 0x336d73 ||
            pixel(renderer, grip_x + GrowX, grip_y + GrowY) != 0x7394af ||
            pixel(renderer, grip_x, grip_y) == 0x7394af) { return; }
        puts("PASS AS3 retained the resized pane after the next Limbo snapshot");
        puts("PASS AS3 switched focus between two workspace panes");
        puts("PASS AS3 selected an open source from the Limbo shelf");
        click(grip_x + GrowX, inactive_y);
        break;
    case 17:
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
    case 18:
        if (pixel(renderer, 850, maximized_y) == 0x4b657d ||
            pixel(renderer, grip_x + GrowX, grip_y + GrowY) != 0x7394af) { return; }
        puts("PASS AS3 maximized the pane and restored its previous size");
        click(grip_x + GrowX - 21, inactive_y);
        break;
    case 19:
        if (pixel(renderer, inactive_x, inactive_y) == 0x4b657d ||
            pixel(renderer, 13, 160) != 0x30445b) { return; }
        click(25, 160);
        break;
    case 20:
        if (pixel(renderer, 13, 160) == 0x30445b ||
            !title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 restored the same source document from the Limbo shelf state");
        click(25, 61);
        break;
    case 21:
        if (menu != 0x293d53 || pixel(renderer, 85, 159) != 0x30445b) { return; }
        click(110, 156);
        break;
    case 22:
        if (pixel(renderer, 870, 52) != 0x293d53) { return; }
        click(758, 119);
        break;
    case 23:
        if (pixel(renderer, 870, 52) == 0x293d53 || !title(renderer, 0x4b657d, &x, &y)) { return; }
        puts("PASS AS3 cancelled closing a source with unsaved edits");
        click(x + 24, y + 23);
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        click(25, 61);
        break;
    case 24:
        if (menu != 0x293d53 || pixel(renderer, 85, 127) != 0x30445b) { return; }
        click(110, 125);
        break;
    case 25:
        if (modal != 0x293d53) { return; }
        submit_path("/отмена.as3", 1);
        break;
    case 26:
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, &x, &y) ||
            !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 saved the result of Undo");
        click(x + 24, y + 23);
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        click(25, 61);
        break;
    case 27:
        if (menu != 0x293d53 || pixel(renderer, 85, 127) != 0x30445b) { return; }
        click(110, 125);
        break;
    case 28:
        if (modal != 0x293d53) { return; }
        click(355, 266);
        break;
    case 29:
        if (modal == 0x293d53) { return; }
        puts("PASS AS3 cancelled Save As through the Limbo dialog");
        click(25, 61);
        break;
    case 30:
        if (menu != 0x293d53 || pixel(renderer, 85, 127) != 0x30445b) { return; }
        click(110, 125);
        break;
    case 31:
        if (modal != 0x293d53) { return; }
        submit_path("/копия.as3", 1);
        break;
    case 32:
        if (modal == 0x293d53) { return; }
        if (utime("копия.as3", &old_times) != 0)
        {
            perror("AS3 Save As fixture");
            exit(2);
        }
        puts("PASS AS3 submitted a Unicode Save As path");
        click(25, 61);
        break;
    case 33:
        if (menu != 0x293d53 || pixel(renderer, 85, 94) != 0x30445b) { return; }
        click(110, 93);
        break;
    case 34:
        if (stat("копия.as3", &saved_file) != 0 || saved_file.st_mtime <= old_times.modtime) { return; }
        puts("PASS AS3 Save wrote to the new path after Save As");
        click(25, 61);
        break;
    case 35:
        if (menu != 0x293d53 || pixel(renderer, 85, 159) != 0x30445b) { return; }
        click(110, 156);
        break;
    case 36:
        if (title(renderer, 0x3d5369, &x, &y) || !title(renderer, 0x4b657d, &x, &y)) { return; }
        puts("PASS AS3 closed the focused pane and kept the other document");
        if (utime("second.as3", &old_times) != 0)
        {
            perror("AS3 second editor fixture");
            exit(2);
        }
        click(25, 61);
        break;
    case 37:
        if (menu != 0x293d53 || pixel(renderer, 85, 94) != 0x30445b) { return; }
        click(110, 93);
        break;
    case 38:
        if (stat("second.as3", &saved_file) != 0 || saved_file.st_mtime <= old_times.modtime) { return; }
        puts("PASS AS3 saved the second edited source after switching focus");
        click(25, 61);
        break;
    case 39:
        if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 40:
        if (modal != 0x293d53) { return; }
        submit_path("/копия.as3", 0);
        break;
    case 41:
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, &x, &y) ||
            !title(renderer, 0x3d5369, &inactive_x, &inactive_y) ||
            !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 reopened the saved source from the workspace");
        click(x + 24, y + 23);
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 42:
        if (!tab_point(renderer, 0x52788c, &x, &y) ||
            !title(renderer, 0x3d5369, &inactive_x, &inactive_y)) { return; }
        click(inactive_x, inactive_y);
        break;
    case 43:
        if (pixel(renderer, inactive_x, inactive_y) != 0x4b657d ||
            !source_visible(renderer, inactive_x, inactive_y)) { return; }
        click(inactive_x + 24, inactive_y + 23);
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 44:
        if (group_step == 0)
        {
            if (!tab_point(renderer, 0x52788c, &x, &y) ||
                !tab_point(renderer, 0x344c61, &tab_x, &tab_y))
            {
                return;
            }
            chord(SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_NONE);
            wheel(1);
            click(25, 61);
            group_step++;
            return;
        }
        /* A visible enabled command confirms that the last geometry reply was consumed. */
        if (group_step % 2 == 1)
        {
            if (menu != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b)
            {
                return;
            }
            click(25, 61);
            group_step++;
            return;
        }
        if (menu == 0x293d53)
        {
            return;
        }
        if (group_step == 2)
        {
            if (!title(renderer, 0x314758, &group_x, &group_y))
            {
                return;
            }
            drag(group_x, group_y, 16, 36);
            click(25, 61);
            group_step++;
            return;
        }
        if (pixel(renderer, group_x + 16, group_y + 36) != 0x314758 ||
            pixel(renderer, group_x, group_y) == 0x314758)
        {
            return;
        }
        if (group_step == 4)
        {
            if (!resize_grip(renderer, &grip_x, &grip_y))
            {
                return;
            }
            drag(grip_x, grip_y, 20, 16);
            click(25, 61);
            group_step++;
            return;
        }
        if (pixel(renderer, grip_x + 20, grip_y + 16) != 0x7394af ||
            pixel(renderer, grip_x, grip_y) == 0x7394af ||
            !tab_point(renderer, 0x344c61, &tab_x, &tab_y))
        {
            return;
        }
        click(tab_x, tab_y);
        break;
    case 45:
        if (group_step == 7)
        {
            if (!title(renderer, 0x314758, &x, &y) || y > 60 ||
                pixel(renderer, grip_x + 20, grip_y + 16) == 0x7394af)
            {
                return;
            }
            for (x = 939; x >= 850; --x)
            {
                if (pixel(renderer, x, y) == 0x314758)
                {
                    break;
                }
            }
            if (x < 850)
            {
                return;
            }
            click(x - 9, y);
            group_step++;
            return;
        }
        if (pixel(renderer, tab_x, tab_y) != 0x52788c ||
            !title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        if (pixel(renderer, grip_x + 20, grip_y + 16) != 0x7394af ||
            pixel(renderer, group_x + 16, group_y + 36) != 0x314758)
        {
            return;
        }
        if (group_step == 6)
        {
            puts("PASS AS3 moved and resized the MDI container through Limbo");
            puts("PASS AS3 switched between two documents in one Limbo MDI group");
            click(grip_x + 19, group_y + 36);
            group_step++;
            return;
        }
        puts("PASS AS3 maximized and restored the MDI group without changing the selected tab");
        click(x + 24, y + 23);
        chord(SDLK_d, SDL_SCANCODE_D, KMOD_CTRL);
        break;
    case 46:
        if (tab_point(renderer, 0x344c61, &x, &y) ||
            !title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 detached the focused MDI tab into an ordinary editor");
        click(x + 24, y + 23);
        select_all();
        type_text("trace(3);");
        click(25, 61);
        break;
    case 47:
        if (menu != 0x293d53 || pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 187);
        break;
    case 48:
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
