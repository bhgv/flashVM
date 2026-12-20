/* Copyright (c) 2026 bhgv
 * EN: Drive attach, stop, step and detach through the paired AS3 desktop.
 * RU: Проверить подключение, остановку, шаг и отключение через парный рабочий стол AS3.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>
#include "paired-sdl-as3-inspector.inc"

static int stage;           /* Number of admitted replay transitions. */
static uint32_t first_stop; /* Visible location of the first external breakpoint. */
static uint32_t watch_stop; /* Visible retained stop for Watch pages. */
static unsigned int page_probes; /* Page requests bounded by the fixture's field count. */


/* EN: Confirm the copied source from the platform clipboard, including the final newline.
 * RU: Сверить исходник в системном буфере обмена, включая завершающий перевод строки. */
static int copied(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int matches = text && strcmp(text, expected) == 0;
    SDL_free(text);
    return matches;
}


/* EN: Match one value in the text of the copied inspector before sending the next key.
 * RU: Сверить значение в скопированном тексте инспектора перед отправкой следующей клавиши. */
static int watch_has(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int matches = text && strstr(text, expected) != NULL;
    SDL_free(text);
    return matches;
}


/* EN: Return a raster fingerprint only while the external debugger is stopped.
 * RU: Прочитать отпечаток растера только при остановке внешнего отладчика. */
static uint32_t status_stamp(SDL_Renderer *renderer, unsigned int background)
{
    enum { Width = 324, Height = 25 };
    const SDL_Rect region = {660, 7, Width, Height};
    unsigned char pixels[Width * Height * 3];
    uint32_t stamp = 0;
    if (pixel(renderer, 978, 15) != background ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); ++byte)
    {
        stamp = 31 * stamp + pixels[byte];
    }
    return stamp;
}


/* EN: Fingerprint the visible retained-stop header.
 * RU: Снять отпечаток видимого заголовка удерживаемой остановки. */
static uint32_t stopped(SDL_Renderer *renderer)
{
    return status_stamp(renderer, 0x395769);
}

#include "paired-sdl-as3-attach-tasks.inc"


/* EN: Advance the fixture only after the previous debugger action is visibly acknowledged.
 * RU: Продолжить только после отрисовки подтверждения предыдущей команды отладчика. */
static void advance(SDL_Renderer *renderer)
{
    if (getenv("FVM_REPLAY_ATTACHED_TASKS") != NULL)
    {
        advance_tasks(renderer);
        return;
    }
    uint32_t location;
    switch (stage)
    {
    case 0:
        if (pixel(renderer, 13, 94) != 0x30445b)
        {
            return;
        }
        click(25, 94);
        break;
    case 1:
        if (pixel(renderer, 85, 302) != 0x30445b)
        {
            return;
        }
        click(110, 302);
        break;
    case 2:
        if (pixel(renderer, 978, 15) != 0x335144)
        {
            return;
        }
        puts("PASS AS3 attached to the separately mounted FlashVM");
        inspector_action(6, SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 3:
        if (pixel(renderer, 797, 79) != 0x395769)
        {
            return;
        }
        inspector_action(1, SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_CTRL);
        break;
    case 4:
        if (pixel(renderer, 797, 79) != 0x395769)
        {
            return;
        }
        inspector_action(3, SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
        inspector_action(4, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 5:
        if (!copied("trace(42);"))
        {
            return;
        }
        puts("PASS AS3 copied the unexecuted embedded source before Start");
        inspector_action(0, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        stage = 20;
        break;
    case 21:
        if (pixel(renderer, 797, 79) == 0x395769)
        {
            return;
        }
        stage = 5;
        inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        break;
    case 6:
        first_stop = stopped(renderer);
        if (!first_stop)
        {
            return;
        }
        puts("PASS AS3 continued the attached FlashVM to its source breakpoint");
        inspector_action(6, SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 7:
        if (pixel(renderer, 797, 79) != 0x395769)
        {
            return;
        }
        inspector_action(4, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 8:
        if (!copied("profileProbe(node);"))
        {
            return;
        }
        puts("PASS AS3 selected the exact attached breakpoint line");
        inspector_action(6, SDLK_F9, SDL_SCANCODE_F9, KMOD_SHIFT);
        break;
    case 9:
        if (pixel(renderer, 797, 79) != 0x335144) { return; }
        puts("PASS AS3 cleared the attached breakpoint from embedded source");
        inspector_action(0, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        stage = 21;
        break;
    case 22:
        if (pixel(renderer, 797, 79) == 0x335144)
        {
            return;
        }
        stage = 9;
        inspector_action(3, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 10:
        location = stopped(renderer);
        if (!location || location == first_stop)
        {
            return;
        }
        puts("PASS AS3 stepped the attached FlashVM to another source location");
        inspector_action(0, SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    case 11:
        if (pixel(renderer, 797, 79) != 0x506178)
        {
            return;
        }
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 12:
        if (!watch_has("value  [+]"))
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        inspector_action(2, SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 13:
        if (!watch_has("field00  1000") || watch_has("field30  1030"))
        {
            return;
        }
        watch_stop = stopped(renderer);
        puts("PASS AS3 browsed a copied object in attached FlashVM Watch");
        if (getenv("FVM_REPLAY_WATCH_FORMULA"))
        {
            SDL_SetClipboardText("value.field30 + 1");
            chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
            break;
        }
        inspector_action(4, SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        if (getenv("FVM_CLOSE_ATTACHED_WATCH") != NULL)
        {
            close_native_window(renderer);
            puts("PASS native close queued with an attached Watch page request");
            stage = 18;
            break;
        }
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 14:
        if (getenv("FVM_REPLAY_WATCH_FORMULA") && !watch_has("= value.field30 + 1 = 1031"))
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        if (!watch_has("field30  1030") || stopped(renderer) != watch_stop)
        {
            if (page_probes < 6 && watch_has("Page Down reads more"))
            {
                ++page_probes;
                SDL_SetClipboardText("");
                inspector_action(4, SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
            }
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return;
        }
        puts("PASS AS3 read another page from the same attached stop");
        for (int row = 0; row < 3; ++row)
        {
            inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        }
        if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
        {
            click(907, 317);
            click(670, 415);
            click(907, 317);
            click(670, 447);
        }
        else
        {
            chord(SDLK_3, SDL_SCANCODE_3, KMOD_CTRL);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        }
        stage = 22;
        break;
    case 23:
        if (!copied("0b1111101000") || stopped(renderer) != watch_stop)
        {
            return;
        }
        puts("PASS AS3 copied a binary value from the attached Watch");
        stage = 14;
        inspector_action(9, SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 15:
        if (pixel(renderer, 797, 79) != 0x395769) { return; }
        if (getenv("FVM_CLOSE_ATTACHED_POINT") == NULL)
        {
            inspector_action(8, SDLK_F9, SDL_SCANCODE_F9, KMOD_CTRL);
            stage = 24;
            return;
        }
        else
        {
            inspector_action(5, SDLK_F9, SDL_SCANCODE_F9, KMOD_NONE);
            close_native_window(renderer);
            puts("PASS native close queued with an attached breakpoint change");
            stage = 18;
        }
        break;
    case 24:
        if (pixel(renderer, 730, 295) != 0x32465b)
        {
            return;
        }
        type_text("(");
        inspector_action(0, SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        break;
    case 25:
        if (pixel(renderer, 797, 79) != 0x623b36)
        {
            return;
        }
        puts("PASS AS3 received the attached breakpoint condition refusal");
        inspector_action(8, SDLK_F9, SDL_SCANCODE_F9, KMOD_CTRL);
        break;
    case 26:
        if (pixel(renderer, 730, 295) != 0x32465b)
        {
            return;
        }
        type_text("1 == 1");
        inspector_action(0, SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        stage = 16;
        return;
    case 16:
        if (pixel(renderer, 797, 79) != 0x335144)
        {
            return;
        }
        puts("PASS AS3 set a breakpoint from the selected embedded source line");
        inspector_action(7, SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 17:
        if (stopped(renderer) || pixel(renderer, 978, 15) == 0x335144)
        {
            return;
        }
        puts("PASS AS3 detached the FlashVM and returned to the desktop");
        click(25, 61);
        break;
    case 18:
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
    ++stage;
}


/* EN: Replay on the same thread that owns the actual renderer.
 * RU: Выполнить сценарий в потоке владельца штатного растеризатора. */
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
