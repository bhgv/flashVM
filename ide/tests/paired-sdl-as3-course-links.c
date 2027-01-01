/* Copyright (c) 2026 bhgv
 * EN: Follow a lesson's real SDL link and open the read-only example as an independent editor draft.
 * RU: Перейти по ссылке урока через SDL и открыть исходник из поставки отдельным черновиком.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>


/* EN: Locate the last authored link from its underline in the scrolled lesson.
 * RU: Найти последнюю ссылку по её подчёркиванию в прокрученном уроке. */
static int last_link(SDL_Renderer *renderer, int *x, int *y)
{
    enum { Width = 560, Height = 166, Left = 188, Top = 316, Row = Width * 3 };
    const SDL_Rect region = {Left, Top, Width, Height};
    static unsigned char pixels[Height * Row]; /* EN/RU: Last text area / последняя область текста. */
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Row))
    {
        return 0;
    }
    for (int line = Height - 1; line >= 4; --line)
    {
        int right = -1;
        int count = 0;
        for (int col = Width - 1; col >= 0; --col)
        {
            const unsigned char *color = pixels + line * Row + col * 3;
            if (color[2] >= 120 && color[2] - color[0] >= 60 && color[1] - color[0] >= 32)
            {
                if (!count)
                {
                    right = col;
                }
                ++count;
            }
            else if (count >= 8)
            {
                *x = Left + right - count / 2;
                *y = Top + line - 4;
                return 1;
            }
            else
            {
                count = 0;
            }
        }
    }
    return 0;
}


/* EN: Record the current clipboard only once it contains the actual Steps source.
 * RU: Записать содержимое буфера, когда в нём появился исходник Steps. */
static int record_source(const char *name)
{
    char *text = SDL_GetClipboardText();
    const int steps = text && strstr(text, "class Steps extends MovieClip") &&
        strstr(text, "return Number(done) / Number(total);");
    if (steps)
    {
        FILE *file = fopen(name, "wb");
        if (!file || fputs(text, file) == EOF || fclose(file))
        {
            exit(2);
        }
    }
    SDL_free(text);
    return steps;
}


enum
{
    Stop = 0xffcd55,  /* EN/RU: Highlighted gutter / строка остановки. */
    Red = 0xc92e42,   /* EN/RU: Breakpoint / точка останова. */
    Paper = 0xfff3cf  /* EN/RU: Unmarked gutter / фон колонки. */
};


/* EN: Wait for Movie Watch on top of the editor before bringing the script forward.
 * RU: Дождаться окна Movie Watch над исходником, затем поднять редактор. */
static int watching(SDL_Renderer *renderer)
{
    return pixel(renderer, 815, 171) == 0x6ba3be && pixel(renderer, 477, 220) == 0x192331;
}


/* EN: Queue lines 16 and 19 in a maximized disk source before F5. Check
 * the interior of the dot after acknowledgement, then stop on both lines.
 * RU: Поставить точки 16 и 19 в развёрнутом файле до F5. Проверить заливку
 * точки после подтверждения, затем остановиться на обеих строках. */
static void saved_script(SDL_Renderer *renderer)
{
    static int phase;
    if (phase == 0 && pixel(renderer, 251, 112) == 0xf6f8fc && pixel(renderer, 271, 38) == Paper)
    {
        click(452, 20);
    }
    else if (phase == 1 && pixel(renderer, 310, 291) == Paper)
    {
        click(321, 291);
        click(471, 341);
        chord(SDLK_F9, SDL_SCANCODE_F9, KMOD_NONE);
    }
    else if (phase == 2 && pixel(renderer, 322, 285) == Red && pixel(renderer, 322, 336) == Red)
    {
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 3 && watching(renderer))
    {
        click(342, 12);
    }
    else if (phase == 4 && pixel(renderer, 310, 215) == Stop && pixel(renderer, 322, 339) == Red)
    {
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 5 && pixel(renderer, 310, 284) == Stop)
    {
        click(323, 291);
    }
    else if (phase == 6 && pixel(renderer, 322, 285) != Red)
    {
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 7 && pixel(renderer, 310, 335) == Stop)
    {
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
    }
    else if (phase == 8 && pixel(renderer, 310, 335) == Paper)
    {
        puts("PASS AS3 Steps prelaunch click and F9 stopped on 16 and 19");
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    ++phase;
    fprintf(stderr, "AS3 saved script phase %d\n", phase);
    fflush(stdout);
}


/* EN: Follow the lesson, then debug the unsaved example in its ordinary editor.
 * RU: Открыть урок, затем отладить несохранённый пример в обычном редакторе. */
static void lesson(SDL_Renderer *renderer)
{
    static int phase, reported;
    int x, y;
    if (phase == 0 && pixel(renderer, 251, 112) == 0xf6f8fc)
    {
        ++phase;
        click(970, 378);
    }
    else if (phase == 1 && pixel(renderer, 950, 378) == 0xffd488)
    {
        ++phase;
        click_tutorials();
    }
    else if (phase == 2 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        click(265, 194);
    }
    else if (phase == 3 && pixel(renderer, 183, 125) == 0xffffff)
    {
        ++phase;
        click(265, 266);
    }
    else if (phase == 4 && pixel(renderer, 183, 125) == 0xffffff && pixel(renderer, 199, 205) == 0x1f4059)
    {
        ++phase;
        click(747, 505);
    }
    else if (phase == 5 && last_link(renderer, &x, &y))
    {
        ++phase;
        click(x, y);
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 6 && record_source("CourseReader.txt"))
    {
        ++phase;
        click(320, 503);
    }
    /* EN: Wait for the source editor's Tags tab, after the temporary preview.
     * RU: Дождаться вкладки «Теги» редактора исходников после предпросмотра. */
    else if (phase == 7 && pixel(renderer, 100, 385) == 0x2546d4 && pixel(renderer, 105, 425) == 0xaed4f2)
    {
        ++phase;
        SDL_SetClipboardText("");
        click(360, 435);
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 8 && record_source("CourseEditor.txt"))
    {
        ++phase;
        puts("PASS AS3 followed Steps.as3 in the course and opened the installed source as an editor draft");
        fflush(stdout);
        chord(SDLK_HOME, SDL_SCANCODE_HOME, KMOD_CTRL);
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 9 && watching(renderer))
    {
        ++phase;
        click(122, 398);
    }
    /* EN: Automatic reveal has moved the first visible line from 1 to 7.
     * RU: Автопрокрутка сдвинула первую видимую строку с 1 на 7. */
    else if (phase == 10 && pixel(renderer, 270, 496) == Stop)
    {
        ++phase;
        click(281, 572);
    }
    else if (phase == 11 && pixel(renderer, 281, 568) == Red)
    {
        ++phase;
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
    }
    else if (phase >= 12 && phase < 15 && pixel(renderer, 270, 496 + 17 * (phase - 11)) == Stop)
    {
        ++phase;
        if (phase < 15)
        {
            chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        }
        else
        {
            chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        }
    }
    else if (phase == 15 && pixel(renderer, 270, 564) == Stop)
    {
        ++phase;
        click(281, 572);
    }
    else if (phase == 16 && pixel(renderer, 281, 568) != Red)
    {
        ++phase;
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
    }
    else if (phase == 17 && pixel(renderer, 270, 564) == Paper && !watching(renderer))
    {
        ++phase;
        puts("PASS AS3 Steps draft followed 12 13 14 15 and stopped on 16");
        fflush(stdout);
        close_native_window(renderer);
    }
    else if (phase == 18 && pixel(renderer, 870, 52) == 0x293d53)
    {
        ++phase;
        click(630, 119);
    }
    if (phase != reported)
    {
        reported = phase;
        fprintf(stderr, "AS3 course link replay step %d\n", phase);
    }
}


/* EN: Support a system SDL interposer and the bundled static SDL test build.
 * RU: Поддержать перехват системного SDL и тест с комплектным статическим SDL. */
#ifdef FVM_SDL_WRAP
extern void SDLCALL __real_SDL_RenderPresent(SDL_Renderer *renderer);
void SDLCALL __wrap_SDL_RenderPresent(SDL_Renderer *renderer)
#else
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
#endif
{
#ifndef FVM_SDL_WRAP
    static void (SDLCALL *present)(SDL_Renderer *);
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
#endif
    if (getenv("FVM_TEST_SAVED_SCRIPT"))
    {
        saved_script(renderer);
    }
    else
    {
        lesson(renderer);
    }
#ifdef FVM_SDL_WRAP
    __real_SDL_RenderPresent(renderer);
#else
    present(renderer);
#endif
}
