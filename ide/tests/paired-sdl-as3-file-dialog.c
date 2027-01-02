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
    const int dialog = file_dialog_visible(renderer);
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


/* EN: Open an icon grid and wait for both colors of a 2 by 1 PNG.
 * RU: Открыть сетку значков и дождаться двух цветов PNG размером 2 на 1. */
static void image_grid(SDL_Renderer *renderer)
{
    static int step;
    const int dialog = file_dialog_visible(renderer);
    switch (step)
    {
    case 0:
        if (pixel(renderer, 342, 230) != 0x384862)
        {
            return;
        }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 1:
        if (!dialog || pixel(renderer, file_left + 22, file_top + 122) != 0x258456)
        {
            return;
        }
        click(file_left + 563, file_top + 60);
        break;
    case 2:
        if (pixel(renderer, file_left + 49, file_top + 139) != 0xff0000 ||
            pixel(renderer, file_left + 91, file_top + 139) != 0x00ff00)
        {
            return;
        }
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 3:
        if (dialog)
        {
            return;
        }
        puts("PASS shared image file dialog");
        close_native_window(renderer);
        break;
    default:
        return;
    }
    ++step;
}


/* EN: Zoom out to the clamp, reverse twice, then rotate the quad almost
 * edge-on in a separate burst. Neither gesture may lose its final state.
 * RU: Уменьшить до упора, вернуть два шага и отдельной серией повернуть
 * грань почти ребром. Оба жеста должны сохранить конечное положение. */
static void camera_burst(int rotate)
{
    SDL_Event event = {0};
    int i;
    if (!rotate)
    {
        event.type = SDL_MOUSEWHEEL;
#if SDL_VERSION_ATLEAST(2, 26, 0)
        event.wheel.mouseX = 512;
        event.wheel.mouseY = 322;
#endif
        for (i = 0; i < 10; ++i)
        {
            event.wheel.y = i < 8 ? -1 : 1;
#if SDL_VERSION_ATLEAST(2, 0, 18)
            event.wheel.preciseY = (float)event.wheel.y;
#endif
            post(&event);
        }
        return;
    }
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = 512;
    event.button.y = 322;
    post(&event);
    for (i = 1; i <= 12; ++i)
    {
        SDL_Event move = {0};
        move.type = SDL_MOUSEMOTION;
        move.motion.x = 512 + 15*i;
        move.motion.y = 322;
        move.motion.state = SDL_BUTTON_LMASK;
        post(&move);
    }
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    event.button.x = 692;
    post(&event);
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
        if (strcmp(getenv("FVM_TEST_MODEL_PICKER"), "glb") == 0 ||
            strcmp(getenv("FVM_TEST_MODEL_PICKER"), "stl") == 0 ||
            strcmp(getenv("FVM_TEST_MODEL_PICKER"), "ply") == 0)
        {
            click(757, 179);
            step = 9;
            return;
        }
        /* EN: Queue a recursive search and enter a cached empty folder in the
         * same input burst. Cancel during another query, reopen and return home.
         * RU: Запросить рекурсивный поиск и сразу войти в видимую пустую папку.
         * При новом запросе закрыть диалог, открыть снова и вернуться в корень. */
        click(540, 179);
        click(270, 243);
        click(270, 243);
        step = 13;
        return;
    case 13:
        if (pixel(renderer, 228, 243) != 0xffffff || pixel(renderer, 228, 384) != 0xffffff) { return; }
        click(540, 179);
        click(646, 528);
        break;
    case 14:
        if (pixel(renderer, 230, 141) != 0xf6f9fc) { return; }
        click(248, 142);
        break;
    case 15:
        if (pixel(renderer, 209, 119) != 0xeaf0f6) { return; }
        click(374, 141);
        break;
    case 16:
        if (pixel(renderer, 228, 384) != 0x147d84) { return; }
        puts("PASS folder during search, cancel, reopen and root");
        click(270, 388);
        step = 4;
        return;
    case 4:
        if (pixel(renderer, 240, 392) != 0xcbe4ff) { return; }
        click(740, 528);
        break;
    case 5:
        if (strcmp(getenv("FVM_TEST_MODEL_PICKER"), "glb") == 0)
        {
            unsigned int center = pixel(renderer, 514, 322);
            /* EN/RU: Distinct copper and gold rings / Медное и золотое кольца. */
            unsigned int copper = pixel(renderer, 390, 322);
            unsigned int gold = pixel(renderer, 410, 322);
            if ((copper >> 16) < 190 || (gold >> 16) < 190 ||
                ((copper >> 8) & 255) > 125 || ((gold >> 8) & 255) < 140 ||
                (gold & 255) > 100 || (copper & 255) > 80 ||
                (center >> 16) < 44 || (center >> 16) > 85 ||
                (center & 255) < 106 || (center & 255) > 203 ||
                (center & 255) <= ((center >> 8) & 255))
            {
                return;
            }
            click(730,142);
            break;
        }
        if (strcmp(getenv("FVM_TEST_MODEL_PICKER"), "ply") == 0)
        {
            unsigned int center = pixel(renderer, 514, 322);
            if ((center >> 16) < 120 || (center & 65535) ||
                pixel(renderer, 490, 319) != center || pixel(renderer, 541, 323) != center)
            {
                return;
            }
            if (getenv("FVM_TEST_CAMERA_BURST"))
            {
                camera_burst(0);
                step = 11;
                return;
            }
            puts("PASS shared ply file dialog");
            close_native_window(renderer);
            break;
        }
        if (strcmp(getenv("FVM_TEST_MODEL_PICKER"), "stl") == 0)
        {
            unsigned int center = pixel(renderer, 514, 322);
            if ((center >> 16) < 44 || (center >> 16) > (getenv("FVM_TEST_ASCII_STL") ? 125U : 85U) ||
                (center & 255) <= ((center >> 8) & 255) || (center & 255) < 106 ||
                pixel(renderer, 490, 319) != center || pixel(renderer, 541, 323) != center)
            {
                return;
            }
            puts("PASS shared stl file dialog");
            close_native_window(renderer);
            break;
        }
        if (pixel(renderer, 514, 281) != 0xd8a949) { return; }
        puts("PASS shared model file dialog");
        close_native_window(renderer);
        break;
    case 11:
        if ((pixel(renderer, 536, 322) >> 16) < 120 || (pixel(renderer, 565, 322) >> 16) >= 120)
        {
            return;
        }
        camera_burst(1);
        break;
    case 12:
        if ((pixel(renderer, 536, 322) >> 16) >= 120 || (pixel(renderer, 490, 322) >> 16) >= 120)
        {
            return;
        }
        puts("PASS camera zoom and orbit bursts");
        puts("PASS shared ply file dialog");
        close_native_window(renderer);
        break;
    case 9:
        if (strcmp(getenv("FVM_TEST_MODEL_PICKER"), "ply") == 0)
        {
            unsigned int center = pixel(renderer, 390, 338);
            if ((center >> 16) < 120 || (center & 65535))
            {
                return;
            }
            click(390,338);
            break;
        }
        /* EN: A large text STL keeps its type icon. Its final cyan grid
         * must still cover the same area as the small binary quad.
         * RU: Большой текстовый STL сохраняет значок типа. Бирюзовая сетка
         * затем покрывает ту же область, что и малая двоичная модель. */
        if (getenv("FVM_TEST_ASCII_STL"))
        {
            if (pixel(renderer, 379, 330) != 0x147d84) { return; }
            click(390,338);
            break;
        }
        /* EN/RU: Lit sphere in the second icon row / шар во втором ряду. */
        if ((strcmp(getenv("FVM_TEST_MODEL_PICKER"), "glb") == 0 &&
            ((pixel(renderer, 370, 338) >> 16) < 190 || (pixel(renderer, 370, 338) & 255) > 80)) ||
            (pixel(renderer, 390, 338) >> 16) < 44 || (pixel(renderer, 390, 338) >> 16) > 85)
        {
            return;
        }
        click(390,338);
        break;
    case 10:
        if (pixel(renderer, 341, 317) != 0xcbe4ff)
        {
            return;
        }
        click(740,528);
        step = 5;
        return;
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
    if (getenv("FVM_TEST_IMAGE_PICKER"))
    {
        image_grid(renderer);
    }
    else if (getenv("FVM_TEST_MODEL_PICKER"))
    {
        viewer(renderer);
    }
    else
    {
        editor(renderer);
    }
    __real_SDL_RenderPresent(renderer);
}
