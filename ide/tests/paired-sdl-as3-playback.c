/* Copyright (c) 2026 bhgv
 * EN: Run a native AS3 build and inspect the isolated Test Movie frame and trace.
 * RU: Запустить нативную сборку AS3 и проверить кадр и trace отдельного Test Movie.
 */
#define _GNU_SOURCE /* Resolve the following SDL renderer. */
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <stdint.h>

#include "paired-sdl-as3-watch.inc"
#include "paired-sdl-as3-watch-step.inc"

static int step;                  /* Number of admitted replay transitions. */
static unsigned int debug_phase;  /* Stop and step checks before testing the guest raster. */
static uint32_t first_stop;       /* Copy of the debugger title raster at entry. */
static unsigned int inspect_phase; /* Nested breakpoint and copied frame checks. */
static uint32_t callee_locals;      /* Raster of the inner activation's local values. */


/* EN: Distinguish the guest's filled rectangle and text trace in the Test Movie view.
 * RU: Найти залитый прямоугольник гостя и текст trace в окне Test Movie. */
static int guest_frame(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 620, Height = 441 };
    static unsigned char pixels[Width * Height * 3]; /* Owner-thread raster sample. */
    const SDL_Rect region = {190, 103, Width, Height};
    int shape = 0, trace = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int y = 0; y < Height; ++y)
    {
        for (int x = 0; x < Width; ++x)
        {
            const unsigned char *sample = pixels + (y * Width + x) * 3;
            const unsigned int actual = ((unsigned int)sample[0] << 16) |
                ((unsigned int)sample[1] << 8) | sample[2];
            if (y < 338 && actual == color)
            {
                ++shape;
            }
            if (y >= 346 && sample[0] >= 128 && sample[1] > sample[0] &&
                sample[2] > sample[0] && sample[1] >= sample[2] - 3)
            {
                ++trace;
            }
        }
    }
    return shape > 100 && trace > 12;
}


/* EN: Fingerprint the visible status when the debug guest is stopped.
 * RU: Снять отпечаток строки состояния остановленного гостевого отладчика. */
static uint32_t movie_title(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 530, Height = 27 };
    const SDL_Rect region = {190, 68, Width, Height};
    unsigned char pixels[Width * Height * 3];
    uint32_t stamp = 0;
    if (pixel(renderer, 710, 80) != color ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        stamp = stamp * 31 + pixels[i];
    }
    return stamp;
}


/* EN: Sample the debugger title only while a retained stop is visible.
 * RU: Прочитать заголовок отладчика только при показанной остановке. */
static uint32_t stopped_title(SDL_Renderer *renderer)
{
    return movie_title(renderer, 0x395769);
}

#include "paired-sdl-as3-tasks.inc"


/* EN: Stop at entry, step once, then resume the same movie under its debugger.
 * RU: Остановиться на входе, сделать шаг и продолжить тот же ролик под отладчиком. */
static int resume_debug_movie(SDL_Renderer *renderer)
{
    if (debug_phase >= 3)
    {
        return 1;
    }
    if (debug_phase == 1 && getenv("FVM_REPLAY_MOVIE_APPLY") != NULL)
    {
        static int condition_attempt; /* Reject a syntax error before submitting the accepted expression. */
        if (pixel(renderer, 791, 424) == 0x395769)
        {
            type_text(condition_attempt == 0 ? "(" : "1 == 1");
            inspector_action(0, SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
            ++condition_attempt;
            debug_phase = condition_attempt == 1 ? 1 : 2;
            return 0;
        }
        if (condition_attempt == 1 && pixel(renderer, 795, 427) != 0x623b36)
        {
            return 0;
        }
        if (condition_attempt == 1)
        {
            puts("PASS AS3 guest rejected an invalid breakpoint condition");
        }
    }
    if (debug_phase == 2)
    {
        if (pixel(renderer, 795, 427) != 0x335144)
        {
            return 0;
        }
        puts("PASS AS3 installed a mapped SWF breakpoint");
        inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        fflush(stdout);
        ++debug_phase;
        return 0;
    }
    const uint32_t stop = stopped_title(renderer);
    if (!stop || stop == first_stop)
    {
        return 0;
    }
    if (debug_phase == 0)
    {
        first_stop = stop;
        puts("PASS AS3 Debug Movie stopped at entry");
        inspector_action(3, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
    }
    else
    {
        puts("PASS AS3 Debug Movie reached a new stop after the source step");
        const char *line = getenv("FVM_REPLAY_BREAK_LINE");
        if (!line)
        {
            fputs("Missing generated breakpoint line for Preview.as3\n", stderr);
            exit(2);
        }
        click(415, 422);
        select_all();
        type_text(line);
        if (getenv("FVM_REPLAY_MOVIE_APPLY") != NULL)
        {
            if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
            {
                click(907, 477);
            }
            else
            {
                chord(SDLK_F9, SDL_SCANCODE_F9, KMOD_CTRL);
            }
            return 0;
        }
        inspector_action(9, SDLK_F9, SDL_SCANCODE_F9, KMOD_NONE);
    }
    fflush(stdout);
    ++debug_phase;
    return 0;
}


/* EN: Hash the visible locals below the frame label; include only a populated panel.
 * RU: Снять отпечаток локальных значений под заголовком только при видимой панели. */
static uint32_t locals_snapshot(SDL_Renderer *renderer)
{
    enum { Width = 220, Height = 90 };
    const SDL_Rect region = {563, 150, Width, Height};
    unsigned char pixels[Width * Height * 3];
    unsigned int glyphs = 0;
    uint32_t stamp = 0;
    if (pixel(renderer, 791, 380) != 0x233d48 ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(pixels); i += 3)
    {
        glyphs += pixels[i] >= 100;
        stamp = stamp * 31 + pixels[i];
    }
    return glyphs > 10 ? stamp : 0;
}


/* EN: Paste the complete replacement fixture through the real desktop clipboard.
 * RU: Вставить полную копию исправленного исходника через штатный буфер обмена. */
static void paste_replacement(void)
{
    char draft[4096];
    FILE *source = fopen("rebuild.txt", "rb");
    size_t size = source ? fread(draft, 1, sizeof(draft) - 1, source) : 0;
    if (!source || !size || !feof(source))
    {
        fputs("Missing or incomplete rebuild fixture\n", stderr);
        exit(2);
    }
    fclose(source);
    draft[size] = '\0';
    if (SDL_SetClipboardText(draft) != 0)
    {
        fputs("Cannot populate the debugger test clipboard\n", stderr);
        exit(2);
    }
    inspector_action(6, SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
    inspector_action(4, SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
}


/* EN: Demand a refusal for the first draft and an entry stop for the reviewed replacement.
 * RU: Дождаться отказа для первой правки и остановки на входе у проверенной замены. */
static int apply_draft(SDL_Renderer *renderer)
{
    if (inspect_phase == 4)
    {
        if (pixel(renderer, 802, 116) != 0x623b36 || !stopped_title(renderer))
        {
            return 0;
        }
        puts("PASS AS3 rejected an invalid draft while the old guest remained stopped");
        paste_replacement();
        inspector_action(0, SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
    }
    else if (inspect_phase == 5)
    {
        if (pixel(renderer, 802, 116) == 0x395769 || !stopped_title(renderer) ||
            pixel(renderer, 802, 116) == 0x30445b || pixel(renderer, 802, 116) == 0x623b36)
        {
            return 0;
        }
        puts("PASS AS3 installed a rebuilt SWF at its entry stop");
        inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (inspect_phase == 6)
    {
        if (!guest_frame(renderer, 0x24b892))
        {
            return 0;
        }
        click(227, 140);
    }
    else
    {
        if (!stopped_title(renderer))
        {
            return 0;
        }
        puts("PASS AS3 restored the breakpoint in the rebuilt SWF");
        inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    fflush(stdout);
    ++inspect_phase;
    return 0;
}


/* EN: Verify that the pointer handler stops, switches frames and clears the point.
 * RU: Проверить остановку обработчика указателя, смену кадра и снятие точки. */
static int inspect_breakpoint(SDL_Renderer *renderer, int apply)
{
    if (inspect_phase >= (apply ? 8U : 6U))
    {
        return 1;
    }
    if (apply && inspect_phase >= 4)
    {
        return apply_draft(renderer);
    }
    const uint32_t locals = locals_snapshot(renderer);
    switch (inspect_phase)
    {
    case 0:
        if (!stopped_title(renderer) || !locals)
        {
            return 0;
        }
        callee_locals = locals;
        puts("PASS AS3 Debug Movie stopped inside the nested pointer handler");
        inspector_action(11, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        break;
    case 1:
        if (watch_phase == 0 && (!locals || locals == callee_locals))
        {
            return 0;
        }
        if (getenv("FVM_REPLAY_MOVIE_WATCH") != NULL && !check_watch(renderer))
        {
            return 0;
        }
        puts("PASS AS3 showed different locals after selecting the caller");
        inspector_action(6, SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        break;
    case 2:
        if (pixel(renderer, 802, 116) != 0x395769)
        {
            return 0;
        }
        inspector_action(2, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 3:
    {
        char *text = SDL_GetClipboardText();
        const int matched = text && !strcmp(text, "            brush.beginFill(shade); // цвет 🎨");
        SDL_free(text);
        if (!matched)
        {
            return 0;
        }
        puts("PASS AS3 selected the exact Unicode line from the compiled source");
        if (apply)
        {
            type_text(")");
            inspector_action(0, SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
        }
        else
        {
            inspector_action(1, SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
        }
        break;
    }
    case 4:
        if (pixel(renderer, 802, 116) == 0x395769)
        {
            return 0;
        }
        inspector_action(10, SDLK_F9, SDL_SCANCODE_F9, KMOD_SHIFT);
        break;
    case 5:
        if (pixel(renderer, 795, 427) != 0x395769)
        {
            return 0;
        }
        puts("PASS AS3 cleared the SWF breakpoint");
        inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        break;
    default:
        return 0;
    }
    fflush(stdout);
    ++inspect_phase;
    return 0;
}


/* EN: Step through source Open, Run, guest close and desktop quit.
 * RU: Выполнить открытие исходника, запуск, закрытие гостя и выход из IDE. */
static void advance(SDL_Renderer *renderer)
{
    int x, y;
    const int debug = getenv("FVM_REPLAY_MOVIE_DEBUG") != NULL;
    const int tasks = getenv("FVM_REPLAY_MOVIE_TASKS") != NULL;
    const int launch_y = debug ? 270 : 218;
    const int apply = getenv("FVM_REPLAY_MOVIE_APPLY") != NULL;
    const unsigned int changed_color = apply ? 0xa060d0 : 0xc85825;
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
        if (pixel(renderer, 660, 283) != 0x293d53) { return; }
        submit_path(tasks ? "/Tasks.as3" : "/Preview.as3", 0);
        break;
    case 3:
        if (!title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y)) { return; }
        click(25, 94);
        break;
    case 4:
        if (pixel(renderer, 85, launch_y + 1) != 0x30445b) { return; }
        click(110, launch_y);
        break;
    case 5:
        if (tasks)
        {
            if (!debug_phase)
            {
                if (!stopped_title(renderer)) { return; }
                inspector_action(1, SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
                ++debug_phase;
                return;
            }
            if (!check_tasks(renderer)) { return; }
            inspector_action(5, SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
            step = 8;
            break;
        }
        if ((debug && !resume_debug_movie(renderer)) ||
            !guest_frame(renderer, 0x24b892)) { return; }
        puts("PASS AS3 presented the compiled SWF and guest trace");
        click(227, 140);
        break;
    case 6:
        if (watch_closed_guest)
        {
            if (stopped_title(renderer) || !title(renderer, 0x4b657d, &x, &y) ||
                !source_visible(renderer, x, y))
            {
                return;
            }
            puts("PASS AS3 retired the guest and returned to the source during Watch");
            chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
            step = 7;
            break;
        }
        if ((debug && !inspect_breakpoint(renderer, apply)) || !guest_frame(renderer, changed_color))
        {
            return;
        }
        puts("PASS AS3 forwarded the pointer to the SWF guest");
        click(774, 81);
        break;
    case 7:
        if (guest_frame(renderer, changed_color) || !title(renderer, 0x4b657d, &x, &y) ||
            !source_visible(renderer, x, y)) { return; }
        puts("PASS AS3 closed the guest movie and returned to the source");
        if (debug)
        {
            chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        }
        else
        {
            click(25, 61);
            step = 9;
        }
        break;
    case 8:
        if (!stopped_title(renderer)) { return; }
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 9:
        if (stopped_title(renderer) || !title(renderer, 0x4b657d, &x, &y) ||
            !source_visible(renderer, x, y)) { return; }
        if (tasks)
        {
            puts("PASS AS3 closed a Debug Movie with a stopped worker");
        }
        puts("PASS AS3 closed a Debug Movie while the guest was stopped");
        click(25, 61);
        break;
    case 10:
        if (pixel(renderer, 85, 187) != 0x30445b) { return; }
        click(110, 187);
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
    if (getenv("FVM_REPLAY_MOVIE_WATCH_STEP") != NULL)
    {
        advance_watch_step(renderer);
    }
    else
    {
        advance(renderer);
    }
    present_real(renderer);
}
