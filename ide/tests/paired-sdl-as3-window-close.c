/* Copyright (c) 2026 bhgv
 * EN: Drive an OS close while a file field is open or an editor draft is dirty.
 * RU: Закрыть окно средствами ОС при открытом диалоге или несохранённой правке.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>

static int step; /* EN/RU: Last input transition / последний шаг ввода. */


/* EN: Confirm the startup editor has shown its first line and focused caret.
 * RU: Проверить, что начальный редактор показал первую строку и каретку. */
static int source_ready(SDL_Renderer *renderer)
{
    const SDL_Rect region = {296, 37, 76, 14};
    unsigned char rgb[76 * 14 * 3];
    if (pixel(renderer, 300, 20) != 0x6ba3be || pixel(renderer, 275, 43) != 0xfff3cf ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, rgb, region.w * 3))
    {
        return 0;
    }
    for (size_t sample = 0; sample < sizeof(rgb); sample += 3)
    {
        if (rgb[sample] < 100 && rgb[sample + 1] < 120 && rgb[sample + 2] < 120)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Copy the current line through the focused AS3 editor.
 * RU: Скопировать текущую строку через активный редактор AS3. */
static void copy_source(void)
{
    SDL_SetClipboardText("");
    click(335, 44);
    select_all();
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Match the edited source returned by the editor, including preserved whitespace.
 * RU: Сверить изменённый исходник, возвращённый редактором, включая пробелы. */
static int copied_draft(void)
{
    char *text = SDL_GetClipboardText();
    const int matched = text && !strcmp(text, "trace(999);");
    SDL_free(text);
    return matched;
}


/* EN: Open the ordinary file picker and ask the desktop to close while it owns input.
 * RU: Открыть штатный диалог файла и закрыть стол, пока диалог принимает ввод. */
static int file_dialog(SDL_Renderer *renderer)
{
    switch (step)
    {
    case 0:
        if (!source_ready(renderer)) { return 0; }
        chord(SDLK_o, SDL_SCANCODE_O, KMOD_CTRL);
        return 1;
    case 1:
        if (pixel(renderer, 660, 283) != 0x293d53) { return 0; }
        puts("PASS native close arrived while the file field was open");
        close_native_window(renderer);
        return 1;
    default:
        return 0;
    }
}


/* EN: Verify the exact dirty buffer before Quit and after Cancel, then discard it.
 * RU: Сверить черновик до выхода и после отмены, затем закрыть его без записи. */
static int dirty_source(SDL_Renderer *renderer)
{
    const int confirmation = pixel(renderer, 870, 52) == 0x293d53;
    switch (step)
    {
    case 0:
        if (!source_ready(renderer)) { return 0; }
        click(335, 44);
        select_all();
        type_text("trace(999);");
        SDL_SetClipboardText("");
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        return 1;
    case 1:
        if (!copied_draft()) { return 0; }
        close_native_window(renderer);
        return 1;
    case 2:
        if (!confirmation) { return 0; }
        click(775, 119);
        return 1;
    case 3:
        if (confirmation || !source_ready(renderer)) { return 0; }
        copy_source();
        return 1;
    case 4:
        if (!copied_draft()) { return 0; }
        close_native_window(renderer);
        return 1;
    case 5:
        if (!confirmation) { return 0; }
        puts("PASS native close preserved the dirty draft after Cancel and asked before discarding");
        click(630, 119);
        return 1;
    default:
        return 0;
    }
}


/* EN: Drive only acknowledged frames and log the next step for timeout diagnosis.
 * RU: Подавать ввод после видимого ответа и печатать шаг для разбора тайм-аута. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *);
    if (present_real == NULL)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (present_real == NULL) { exit(2); }
    }
    const int dirty = getenv("FVM_CLOSE_DIRTY_SOURCE") != NULL;
    if (dirty ? dirty_source(renderer) : file_dialog(renderer))
    {
        fprintf(stderr, "AS3 native close %s step %d\n", dirty ? "dirty" : "dialog", step);
        fflush(stdout);
        ++step;
    }
    present_real(renderer);
}
