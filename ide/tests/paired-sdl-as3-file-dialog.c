/* Copyright (c) 2027 bhgv
 * EN: Drive the production paired window with the same SDL input in both VMs.
 * RU: Управлять настоящим окном связки одинаковым вводом SDL в обеих VM.
 */
#include "paired-sdl-as3-input.h"
#include <unistd.h>


/* EN: The caller links this test object using --wrap=SDL_RenderPresent.
 * RU: Вызывающая сторона подключает тест через --wrap=SDL_RenderPresent. */
extern void SDLCALL __real_SDL_RenderPresent(SDL_Renderer *renderer);


/* EN: Wait for the acknowledged desktop, cancel, reopen and select the first
 * user file. Then Save As through the same controls and inspect the new file.
 * RU: Дождаться готовности, отменить, открыть первый файл, сохранить под
 * новым именем через тот же диалог и проверить наличие результата. */
static void editor(SDL_Renderer *renderer)
{
    static int step;
    const int dialog = prompt_visible(renderer);
    switch (step)
    {
    case 0:
        if (pixel(renderer, 342, 230) != 0x384862) { return; }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 1:
        if (!dialog) { return; }
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 2:
        if (dialog) { return; }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 3:
        if (!dialog || pixel(renderer, file_left + 22, file_top + 122) != 0x7155ba) { return; }
        click(file_left + 66, file_top + 125);
        click(file_left + 550, file_top + 411);
        break;
    case 4:
        if (dialog || pixel(renderer, 320, 80) != 0xf2f3f1) { return; }
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 5:
        if (!dialog) { return; }
        submit_path("/копия.as3", 1);
        break;
    case 6:
        if (dialog || access("копия.as3", F_OK) != 0) { return; }
        puts("PASS shared editor file dialog");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    ++step;
}


/* EN: Open Files > 3D viewer, select boat.obj through the shared table
 * and wait for a sail pixel before closing the live paired application.
 * RU: Открыть просмотрщик 3D, выбрать boat.obj через общую таблицу
 * и дождаться появления паруса перед закрытием приложения. */
static void viewer(SDL_Renderer *renderer)
{
    static int step;
    switch (step)
    {
    case 0:
        if (pixel(renderer, 342, 230) != 0x384862) { return; }
        click(969, 93);
        break;
    case 1:
        if (pixel(renderer, 950, 84) != 0xffd488) { return; }
        click(882, 93);
        break;
    case 2:
        if (pixel(renderer, 230, 141) != 0xf6f9fc) { return; }
        click(248, 142);
        break;
    case 3:
        if (pixel(renderer, 209, 119) != 0xeaf0f6 || pixel(renderer, 228, 384) != 0x147d84) { return; }
        click(270, 388);
        break;
    case 4:
        if (pixel(renderer, 240, 392) != 0xcbe4ff) { return; }
        click(740, 528);
        break;
    case 5:
        if (strcmp(getenv("FVM_TEST_MODEL_PICKER"), "glb") == 0)
        {
            unsigned int center = pixel(renderer, 514, 322);
            if ((center >> 16) < 44 || (center >> 16) > 85 ||
                (center & 255) < 106 || (center & 255) > 203 ||
                (center & 255) <= ((center >> 8) & 255))
            {
                return;
            }
            click(730,142);
            break;
        }
        if (pixel(renderer, 514, 281) != 0xd8a949) { return; }
        puts("PASS shared model file dialog");
        close_native_window(renderer);
        break;
    case 6:
        if ((pixel(renderer, 514, 322) >> 16) >= 44)
        {
            return;
        }
        click(730,142);
        break;
    case 7:
        if ((pixel(renderer, 514, 322) >> 16) < 44)
        {
            return;
        }
        puts("PASS shared glb file dialog");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    ++step;
}


/* EN: Observe a complete SDL frame on the display owner.
 * RU: Проверить готовый кадр SDL в потоке интерфейса. */
void SDLCALL __wrap_SDL_RenderPresent(SDL_Renderer *renderer)
{
    if (getenv("FVM_TEST_MODEL_PICKER"))
    {
        viewer(renderer);
    }
    else
    {
        editor(renderer);
    }
    __real_SDL_RenderPresent(renderer);
}
