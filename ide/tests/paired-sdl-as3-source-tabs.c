/* Copyright (c) 2026 bhgv
 * EN: Check movie source tabs, preserved drafts and scene navigation through SDL.
 * RU: Проверить вкладки ролика, черновики и навигацию сцены через SDL.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <time.h>


/* EN: Find a stable flat color in the current client area or a smaller region.
 * RU: Найти устойчивый ровный цвет внутри клиентской области или прямоугольника. */
static int patch(SDL_Renderer *renderer, SDL_Rect area, unsigned int color, SDL_Point *hit)
{
    static unsigned char pixels[850 * 575 * 3];
    if (area.w * area.h * 3 > (int)sizeof(pixels) ||
        SDL_RenderReadPixels(renderer, &area, SDL_PIXELFORMAT_RGB24, pixels, area.w * 3))
    {
        return 0;
    }
    for (int y = 0; y + 4 < area.h; y += 2)
    {
        for (int x = 0; x + 4 < area.w; x += 2)
        {
            const unsigned char *a = pixels + 3 * (y * area.w + x);
            const unsigned char *b = a + 3 * (4 * area.w + 4);
            if ((((unsigned)a[0] << 16) | ((unsigned)a[1] << 8) | a[2]) == color &&
                a[0] == b[0] && a[1] == b[1] && a[2] == b[2])
            {
                if (hit)
                {
                    hit->x = area.x + x + 2;
                    hit->y = area.y + y + 2;
                }
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Adopt and verify the exact clipboard text from the active tab.
 * RU: Проверить точную строку буфера обмена из активной вкладки. */
static int copied(const char *source)
{
    char *text = SDL_GetClipboardText();
    int matches = text && !strcmp(text, source);
    SDL_free(text);
    return matches;
}


/* EN: Copy the current buffer, requiring a fresh response from the editor.
 * RU: Скопировать текущий текст и потребовать свежий ответ редактора. */
static void copy_editor(void)
{
    SDL_SetClipboardText("");
    select_all();
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Drive two distinct bound editors, then switch the actual projected tabs.
 * RU: Открыть два привязанных редактора и переключить показанные вкладки. */
static void advance(SDL_Renderer *renderer)
{
    static int phase;
    static SDL_Point tab;
    const SDL_Rect table = {85, 24, 850, 575};
    const char *object = "trace(111);";
    const char *frame = "trace(222);";
    switch (phase)
    {
    case 0:
        if (pixel(renderer, 226, 144) != 0xe04444)
        {
            return;
        }
        click(112, 54);
        break;
    case 1:
        if (pixel(renderer, 102, 48) != 0xaed4f2)
        {
            return;
        }
        context_click(226, 144);
        break;
    case 2:
        if (pixel(renderer, 228, 145) != 0x293d53)
        {
            return;
        }
        click(247, 190);
        break;
    case 3:
        if (pixel(renderer, 300, 392) != 0x6ba3be || pixel(renderer, 289, 418) != 0xf2f3f1)
        {
            return;
        }
        click(337, 418);
        type_text(object);
        copy_editor();
        break;
    case 4:
        if (!copied(object))
        {
            return;
        }
        click(36, 36);
        break;
    case 5:
        if (pixel(renderer, 226, 144) != 0xe04444)
        {
            return;
        }
        click(620, 43);
        break;
    case 6:
        if (pixel(renderer, 650, 51) != 0xffcb71 || pixel(renderer, 523, 59) != 0x324b61)
        {
            return;
        }
        click(523, 132);
        break;
    case 7:
        if (pixel(renderer, 324, 144) != 0x202020)
        {
            return;
        }
        click(965, 285);
        break;
    case 8:
        if (pixel(renderer, 938, 285) != 0x252b2e)
        {
            return;
        }
        click(870, 317);
        break;
    case 9:
        if (!patch(renderer, table, 0x53616b, NULL))
        {
            return;
        }
        type_text(frame);
        copy_editor();
        break;
    case 10:
        if (!copied(frame) || !patch(renderer, table, 0x53616b, &tab))
        {
            return;
        }
        click(tab.x, tab.y);
        break;
    case 11:
        if (pixel(renderer, tab.x, tab.y) != 0xb7d9e7)
        {
            return;
        }
        copy_editor();
        break;
    case 12:
        /* EN/RU: The live Vector shelf thumbnail shows the new frame even offscreen.
         * Живая миниатюра рисунка показывает новый кадр и для окна вне экрана. */
        if (!copied(object) || pixel(renderer, 29, 49) != 0xe04444 ||
            !patch(renderer, table, 0x53616b, &tab))
        {
            return;
        }
        puts("PASS switched between independent drafts in the same source window");
        puts("PASS object tab returned to the frame containing its figure");
        click(tab.x, tab.y);
        break;
    case 13:
        if (pixel(renderer, tab.x, tab.y) != 0xb7d9e7)
        {
            return;
        }
        copy_editor();
        break;
    case 14:
        if (!copied(frame) || pixel(renderer, 44, 49) != 0x202020)
        {
            return;
        }
        puts("PASS frame tab returned to its authored frame");
        close_native_window(renderer);
        break;
    case 15:
        if (pixel(renderer, 870, 52) != 0x293d53)
        {
            return;
        }
        click(630, 119);
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 movie source tabs phase %d\n", phase++);
}


/* EN: Wait for the disk save in this test workspace before creating a new draft.
 * RU: Дождаться сохранения на диске тестового проекта, затем создать новый черновик. */
static int saved_source(const char *text)
{
    FILE *file = fopen("tools/scale.as3", "rb");
    char bytes[256];
    if (!file)
    {
        return 0;
    }
    const size_t size = fread(bytes, 1, sizeof(bytes), file);
    fclose(file);
    return size == strlen(text) && memcmp(bytes, text, size) == 0;
}


#include "paired-sdl-as3-project-switch.inc"
/* EN: Build a standalone SWF, then verify both source files in its tabs.
 * RU: Собрать отдельный SWF и проверить оба исходника на его вкладках. */
static void project(SDL_Renderer *renderer)
{
    static int phase;
    static int result_focus;

    const int dialog = pixel(renderer, 660, 283) == 0x293d53;
    const char *fixture = getenv("FVM_REPLAY_PROJECT_LONG_ENTRY");
    const char *entry = fixture ? fixture : "package { import flash.display.Sprite; import tools.scale; public class Entry "
                        "extends Sprite { public function Entry() { super(); trace(scale(21)); } } }";
    const char *scale = "package tools { public function scale(x:Number):Number { return x * 2; } }";
    const char *saved = "package tools { public function scale(x:Number):Number { return x * 2; } }\n// edited";
    const int confirmation = pixel(renderer, 870, 52) == 0x293d53;
    const unsigned row_color = pixel(renderer, 923, 161);
    switch (phase)
    {
    case 0:
        if (!source_visible(renderer, 172, 12))
        {
            return;
        }
        chord(SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
        break;
    case 1:
        if (pixel(renderer, 129, 302) != 0x15642d)
        {
            return;
        }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        break;
    case 2:
        if (!dialog)
        {
            return;
        }
        submit_path("/tools/scale.as3", 1);
        break;
    case 3:
        if (dialog || pixel(renderer, 211, 44) != 0x53616b)
        {
            return;
        }
        click(211, 44);
        break;
    case 4:
        if (pixel(renderer, 211, 44) != 0xb7d9e7)
        {
            return;
        }
        click(365, 113);
        copy_editor();
        break;
    case 5:
        if (!copied(entry))
        {
            return;
        }
        puts("PASS standalone SWF grouped its imported source");
        click(896, 59);
        break;
    case 6:
        if (pixel(renderer, 705, 114) != 0xdce5ee || pixel(renderer, 923, 153) != 0xf6f9fc)
        {
            return;
        }
        click(790, 92);
        break;
    case 7:
        if (!project_switch(renderer))
        {
            return;
        }
        puts("PASS AS3 project shelf listed the two compiler-selected files");
        click(846, 92);
        break;
    case 8:
        if (pixel(renderer, 920, 121) != 0xffffff)
        {
            return;
        }
        click(744, 121);
        type_text("return x");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 9:
        if ((result_focus == 0 || result_focus == 2) && row_color == 0xf6f9fc)
        {
            ++result_focus;
            chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
            return;
        }
        if (result_focus == 1 && row_color == 0xcfe8fb)
        {
            ++result_focus;
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
            return;
        }
        if (result_focus != 3 || row_color != 0xcfe8fb)
        {
            return;
        }
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 10:
        if (pixel(renderer, 432, 50) != 0xb7d9e7 || !source_visible(renderer, 300, 65))
        {
            return;
        }
        click(365, 113);
        copy_editor();
        break;
    case 11:
        if (!copied(scale))
        {
            copy_editor();
            return;
        }
        puts("PASS AS3 opened a project search result with Down and Enter");
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        type_text("\n// edited");
        click(905, 93);
        break;
    case 12:
        if (pixel(renderer, 923, 153) != 0xf6f9fc)
        {
            return;
        }
        click(794, 153);
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_SHIFT);
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 13:
        if (!copied("// edited"))
        {
            return;
        }
        puts("PASS AS3 project edits opened the changed line");
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        break;
    case 14:
        if (pixel(renderer, 274, 122) != 0x3278cf || !saved_source(saved))
        {
            return;
        }
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
        type_text("\n// discard");
        break;
    case 15:
        if (!project_row(renderer, 181))
        {
            return;
        }
        click(450, 21);
        break;
    case 16:
        if (!confirmation)
        {
            return;
        }
        click(630, 119);
        break;
    case 17:
        if (confirmation || pixel(renderer, 250, 50) != 0xb7d9e7 ||
            project_row(renderer, 181) || !project_row(renderer, 153))
        {
            return;
        }
        puts("PASS AS3 discarded project draft disappeared and saved edit remained");
        click(465, 51);
        break;
    case 18:
        if (pixel(renderer, 466, 107) != 0xf6f9fc)
        {
            return;
        }
        click(400, 107);
        break;
    case 19:
        if (pixel(renderer, 250, 50) != 0x53616b || pixel(renderer, 432, 50) != 0xb7d9e7 ||
            pixel(renderer, 274, 122) != 0x3278cf)
        {
            return;
        }
        click(365, 113);
        copy_editor();
        break;
    case 20:
        if (!copied(saved))
        {
            click(365, 113);
            copy_editor();
            return;
        }
        puts("PASS AS3 recent source menu reopened a closed tab with the exact disk text");
        click(450, 21);
        break;
    case 21:
        if (confirmation || pixel(renderer, 250, 50) != 0xb7d9e7 || !project_row(renderer, 153))
        {
            return;
        }
        click(794, 153);
        break;
    case 22:
        if (pixel(renderer, 250, 50) != 0x53616b || pixel(renderer, 432, 50) != 0xb7d9e7 ||
            pixel(renderer, 274, 122) != 0x3278cf)
        {
            return;
        }
        SDL_SetClipboardText("");
        chord(SDLK_END, SDL_SCANCODE_END, KMOD_SHIFT);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 23:
        if (!copied("// edited"))
        {
            return;
        }
        puts("PASS AS3 project edit reopened the saved file at its changed line");
        click(465, 51);
        break;
    case 24:
        if (pixel(renderer, 466, 107) != 0xf6f9fc)
        {
            return;
        }
        click(400, 107);
        break;
    case 25:
        if (pixel(renderer, 250, 50) != 0xb7d9e7)
        {
            return;
        }
        project_close_after_copy(renderer, entry);
        click(365, 113);
        copy_editor();
        break;
    default:
        return;
    }
    fprintf(stderr, "AS3 project source tabs phase %d\n", phase++);
}


/* EN: Read renderer-owner CPU milliseconds when the host exposes that clock.
 * RU: Считать миллисекунды CPU потока рендера, если хост даёт такие часы. */
static double display_cpu_ms(void)
{
#ifdef CLOCK_THREAD_CPUTIME_ID
    struct timespec value;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &value) == 0)
    {
        return value.tv_sec * 1000.0 + value.tv_nsec / 1000000.0;
    }
#endif
    return -1;
}


/* EN: Drive admitted transitions on the renderer owner before presenting.
 * RU: Воспроизвести принятые переходы на потоке владельца перед показом. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (getenv("FVM_REPLAY_PROJECT_SOURCE_TABS"))
    {
        const int timing = getenv("FVM_REPLAY_PROJECT_SOURCE_TIMING") != NULL;
        const Uint64 start = timing ? SDL_GetPerformanceCounter() : 0;
        const double cpu_start = timing ? display_cpu_ms() : -1;
        project_present_marker();
        project(renderer);
        const Uint64 sampled = timing ? SDL_GetPerformanceCounter() : 0;
        const double cpu_sampled = timing ? display_cpu_ms() : -1;
        present(renderer);
        if (timing)
        {
            const Uint64 shown = SDL_GetPerformanceCounter();
            const double cpu_shown = display_cpu_ms();
            const double ms = 1000.0 / SDL_GetPerformanceFrequency();
            fprintf(stderr, "FVM_PROJECT_PRESENT_COST probe=%.3f probe_cpu=%.3f flip=%.3f flip_cpu=%.3f\n",
                (sampled - start) * ms, cpu_start < 0 || cpu_sampled < 0 ? -1 : cpu_sampled - cpu_start,
                (shown - sampled) * ms, cpu_sampled < 0 || cpu_shown < 0 ? -1 : cpu_shown - cpu_sampled);
        }
        return;
    }
    else
    {
        advance(renderer);
    }
    present(renderer);
}
