/* Copyright (c) 2026 bhgv
 * EN: Build with a live dependency from the native AS3 menu and observe scene results.
 * RU: Собрать проект с живой зависимостью через меню AS3 и проверить результаты на сцене.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static int step; /* Number of admitted replay transitions. */


/* EN: Confirm an error field with the diagnostic color inside the workspace.
 * RU: Найти поле диагностики указанного цвета внутри рабочей области. */
static int color_visible(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 850, Height = 510 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {80, 60, Width, Height};
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        const unsigned int actual = ((unsigned int)pixels[byte] << 16) |
            ((unsigned int)pixels[byte + 1] << 8) | pixels[byte + 2];
        if (actual == color)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Replace the dependency through committed text input, with a chosen valid or
 * invalid tail. Multiple SDL events keep each UTF-8 transfer within its field.
 * RU: Заменить зависимость подтверждённым вводом с корректным или ошибочным
 * окончанием. Разделить UTF-8 на события, умещающиеся в поля SDL. */
static void dependency(int x, int y, const char *expression)
{
    click(x + 24, y + 23);
    select_all();
    type_text("package project {\n");
    type_text("public function price(");
    type_text("value:Number):Number {\n");
    type_text("var total:Number = ");
    type_text(expression);
    type_text(";\nreturn total;\n}\n}\n");
}


/* EN: Admit each menu click only after the previous visible result exists.
 * RU: Допускать нажатие очередной команды после появления предыдущего результата. */
static void advance(SDL_Renderer *renderer)
{
    const unsigned int modal = pixel(renderer, 660, 283);
    const unsigned int build = pixel(renderer, 220, 100);
    int x, y, inactive_x, inactive_y;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 13, 61) != 0x30445b) { return; }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 2:
        if (modal != 0x293d53) { return; }
        submit_path("/Project.as3", 0);
        break;
    case 3:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        click(25, 61);
        break;
    case 4:
        if (pixel(renderer, 85, 61) != 0x30445b) { return; }
        click(110, 63);
        break;
    case 5:
        if (modal != 0x293d53) { return; }
        submit_path("/project/price.as3", 0);
        break;
    case 6:
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, &x, &y) ||
            !source_visible(renderer, x, y) || !title(renderer, 0x3d5369, &inactive_x, &inactive_y)) { return; }
        dependency(x, y, "value +");
        click(inactive_x, inactive_y);
        break;
    case 7:
        if (!title(renderer, 0x4b657d, &x, &y) || y > 150) { return; }
        click(25, 94);
        break;
    case 8:
        if (build != 0x293d53 || pixel(renderer, 85, 93) != 0x30445b) { return; }
        click(110, 93);
        break;
    case 9:
        if (!color_visible(renderer, 0x623b36) || !title(renderer, 0x4b657d, &x, &y) ||
            !title(renderer, 0x3d5369, &inactive_x, &inactive_y)) { return; }
        puts("PASS AS3 Compile showed an error in the unsaved dependency");
        dependency(x, y, "value + 19");
        click(inactive_x, inactive_y);
        break;
    case 10:
        if (!title(renderer, 0x4b657d, &x, &y) || y > 150) { return; }
        click(25, 94);
        break;
    case 11:
        if (build != 0x293d53 || pixel(renderer, 85, 125) != 0x30445b) { return; }
        click(110, 124);
        break;
    case 12:
        if (color_visible(renderer, 0x623b36) || !title(renderer, 0x4b657d, &x, &y)) { return; }
        click(25, 94);
        break;
    case 13:
        if (build != 0x293d53 || pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 186);
        break;
    case 14:
        if (!color_visible(renderer, 0xa4e4b7) || !title(renderer, 0x4b657d, &x, &y)) { return; }
        puts("PASS AS3 Build log showed success with the corrected live dependency");
        click(25, 94);
        break;
    case 15:
        if (build != 0x293d53 || pixel(renderer, 85, 219) != 0x30445b) { return; }
        click(110, 218);
        break;
    case 16:
        if (!color_visible(renderer, 0x24b892)) { return; }
        puts("PASS AS3 Run used the corrected unsaved dependency");
        click(774, 81);
        break;
    case 17:
        if (color_visible(renderer, 0x24b892) || !title(renderer, 0x4b657d, &x, &y)) { return; }
        click(25, 61);
        break;
    case 18:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 187);
        break;
    case 19:
        if (pixel(renderer, 870, 52) != 0x293d53) { return; }
        click(630, 119);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Create an AS3 program from the shelf and run it without writing a file.
 * RU: Создать программу AS3 с полки и запустить без записи файла. */
static void advance_new_application(SDL_Renderer *renderer)
{
    int x, y;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 947, 54) != 0x30445b)
        {
            return;
        }
        click(962, 61);
        break;
    case 1:
        if (pixel(renderer, 668, 50) != 0x293d53)
        {
            return;
        }
        click(796, 226);
        break;
    case 2:
        if (pixel(renderer, 668, 50) != 0x293d53 || pixel(renderer, 668, 220) == 0x293d53)
        {
            return;
        }
        click(796, 98);
        break;
    case 3:
        if (!title(renderer, 0x4b657d, &x, &y))
        {
            return;
        }
        click(962, 125);
        break;
    case 4:
        if (pixel(renderer, 668, 114) != 0x293d53)
        {
            return;
        }
        click(796, 194);
        break;
    case 5:
        if (!color_visible(renderer, 0x24b892))
        {
            return;
        }
        puts("PASS right shelf created and ran an unsaved AS3 application");
        click(774, 81);
        break;
    case 6:
        if (color_visible(renderer, 0x24b892) || !title(renderer, 0x4b657d, &x, &y))
        {
            return;
        }
        click(962, 255);
        break;
    case 7:
        click(962, 255);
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
        present_real = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        if (!present_real)
        {
            exit(2);
        }
    }
    if (getenv("FVM_PAIRED_TEST_NEW_APPLICATION"))
    {
        advance_new_application(renderer);
    }
    else
    {
        advance(renderer);
    }
    present_real(renderer);
}
