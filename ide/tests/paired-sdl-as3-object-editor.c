/* Copyright (c) 2026 bhgv
 * EN: Open, diagnose and run bound AS2 source on a contour of an existing timeline.
 * RU: Открыть, диагностировать и запустить код AS2 для контура готового таймлайна.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

/* EN: Post a secondary press/release at the canvas target.
 * RU: Отправить нажатие и отпускание ПКМ по цели на холсте. */
static void secondary(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_RIGHT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    post(&event);
}


/* EN: Match an exact overlay color within a bounded region of the recorded IDE.
 * RU: Найти точный цвет наложения внутри ограниченной области записываемой IDE. */
static int marked(SDL_Renderer *renderer, SDL_Rect region, unsigned color, SDL_Point *point)
{
    unsigned char pixels[191 * 170 * 3];
    const size_t size = (size_t)region.w * region.h * 3;
    if (size > sizeof(pixels) ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, region.w * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < size; i += 3)
    {
        const unsigned sample = ((unsigned)pixels[i] << 16) | ((unsigned)pixels[i + 1] << 8) | pixels[i + 2];
        if (sample == color || (color == 0x1687df &&
            pixels[i + 2] > pixels[i] + 35 && pixels[i + 1] > pixels[i] + 15))
        {
            if (point)
            {
                const size_t interior = i + (region.w * 5 + 5) * 3;
                if (i / 3 % region.w + 5 >= (size_t)region.w || interior >= size ||
                    pixels[interior] != pixels[i] || pixels[interior + 1] != pixels[i + 1] ||
                    pixels[interior + 2] != pixels[i + 2])
                {
                    continue;
                }
                point->x = region.x + (int)(interior / 3 % region.w);
                point->y = region.y + (int)(interior / 3 / region.w);
            }
            return 1;
        }
    }
    return 0;
}

/* EN: Observe either the balloon or the underline in the bound source viewport.
 * RU: Наблюдать балун или подчёркивание в поле привязанного исходника. */
static int diagnostic(SDL_Renderer *renderer, unsigned color)
{
    const SDL_Rect source = {264, 409, 191, 170};
    return marked(renderer, source, color, NULL);
}

/* EN: Move the native pointer without clicking or changing caret focus.
 * RU: Переместить нативный указатель без щелчка и смены фокуса каретки. */
static void hover(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEMOTION;
    event.motion.x = x;
    event.motion.y = y;
    post(&event);
}


/* EN: Confirm the launched movie executed member access in its MovieClip context.
 * RU: Сверить выполнение обращения к полю в контексте MovieClip запущенного ролика. */
static int rotation_traced(int from_console)
{
    char *text = SDL_GetClipboardText();
    int rotated = text && strstr(text, from_console ? "ROTATION:3" : "ROTATION:2");
    SDL_free(text);
    return rotated;
}


/* EN: Leave a fresh brush stroke at the supplied window row.
 * RU: Оставить новый мазок кисти на указанной строке окна. */
static void fresh_stroke(int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = 275;
    event.button.y = y;
    post(&event);
    for (int step = 1; step <= 8; ++step)
    {
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = 275 + step * 5;
        event.motion.y = y + step % 3;
        post(&event);
    }
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = 315;
    event.button.y = y + 2;
    post(&event);
}


/* EN: Type into the already visible source field and read back its local selection.
 * RU: Ввести текст в показанное поле исходника и прочитать его локальное выделение. */
static Uint32 SDLCALL type_fresh_source(Uint32 delay, void *unused)
{
    (void)delay;
    (void)unused;
    type_text("trace(\"fresh brush\");");
    chord(SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    return 0;
}


/* EN: Start a source Apply with Dis stopped, then type before it can reply.
 * RU: Запустить применение кода при остановленном Dis и набрать текст до его ответа. */
static Uint32 SDLCALL apply_before_typing(Uint32 delay, void *unused)
{
    (void)unused;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    if (!SDL_AddTimer(350, type_fresh_source, NULL))
    {
        exit(2);
    }
    return 0;
}


/* EN: Ask SDL for a frame after the test-only fit gate expires.
 * RU: Запросить кадр SDL после окончания тестовой задержки расчёта. */
static Uint32 SDLCALL brush_wake(Uint32 delay, void *unused)
{
    (void)delay;
    (void)unused;
    hover(326, 221);
    return 0;
}


/* EN: Follow the visible error and both commands through the shared Build menu.
 * RU: Проверить видимую ошибку и обе команды через общее меню сборки. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase = -2; /* EN/RU: Begin with the existing scene's selection / начать с выделения в готовой сцене. */
    static Uint32 opened;
    static Uint32 switch_at; /* EN/RU: Retry focus after a document receipt / повтор фокуса после ответа. */
    static Uint32 released; /* EN/RU: Brush drag start in ms / начало жеста кисти в мс. */
    static unsigned before_step; /* EN/RU: Guest stop before stepping / остановка гостя перед шагом. */
    static int from_console; /* EN/RU: Run with the Build console focused / запуск из активного журнала. */
    static int canvas_only; /* EN/RU: Cover panel close and immediate canvas input / проверить закрытие и ввод на холсте. */
    static int undo_brush; /* EN/RU: Use the installed test-only gated fit / расчёт с тестовой задержкой. */
    static int hovered; /* EN/RU: Pointer replay phase / этап проверки указателя. */
    static SDL_Point message; /* EN/RU: Interior sample of the balloon / точка внутри балуна. */
    static int source_x, source_y; /* EN/RU: Placed Movie Source body / положение тела Movie Source. */
    const SDL_Rect contour = {207, 123, 48, 46};
    const SDL_Rect source = {264, 409, 191, 170};
    const SDL_Rect shelf = {102, 409, 160, 170};
    const SDL_Rect source_title = {292, 376, 60, 16};
    const unsigned step_stop = phase == 131 ? movie_stop_stamp(renderer) : 0;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
        from_console = getenv("FVM_OBJECT_BUILD_FROM_CONSOLE") != NULL;
        canvas_only = getenv("FVM_OBJECT_CANVAS") != NULL;
        undo_brush = getenv("FVM_OBJECT_BRUSH_UNDO") != NULL;
    }
    if (phase == -2 && pixel(renderer, 226, 144) == 0xe04444)
    {
        ++phase;
        click(112, 54);
    }
    else if (phase == -1 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        ++phase;
        click(226, 144);
    }
    else if (phase == 0 && marked(renderer, contour, 0x1687df, NULL))
    {
        ++phase;
        puts("PASS AS3 selected artwork on an existing scene timeline");
        fflush(stdout);
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        secondary(226, 144);
    }
    else if (phase == 1 && pixel(renderer, 228, 145) == 0x293d53)
    {
        ++phase;
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        opened = SDL_GetTicks();
        click(247, 190);
    }
    else if (phase == 2 && pixel(renderer, 300, 392) == 0x6ba3be &&
             pixel(renderer, 288, 418) == 0 && pixel(renderer, 289, 418) == 0xf2f3f1)
    {
        fprintf(stderr, "AS3 object editor phase %d\n", phase);
        fprintf(stderr, "Object script opened in %u ms\n", SDL_GetTicks() - opened);
        if (canvas_only)
        {
            phase = 31;
            click(415, 395);
        }
        else
        {
            phase = 20;
            type_text("this");
        }
    }
    else if (phase == 31 && pixel(renderer, 300, 392) != 0x6ba3be)
    {
        phase = 32;
        puts("PASS the bound source closed using the title button");
        fflush(stdout);
        click(33, 48);
    }
    else if (phase == 32 && pixel(renderer, 226, 144) == 0xe04444)
    {
        phase = 33;
        secondary(226, 144);
    }
    else if (phase == 33 && pixel(renderer, 228, 145) == 0x293d53)
    {
        phase = 34;
        click(247, 190);
    }
    else if (phase == 34 && pixel(renderer, 300, 392) == 0x6ba3be)
    {
        phase = 39;
        click(33, 48);
    }
    else if (phase == 39 && pixel(renderer, 226, 144) == 0xe04444)
    {
        phase = 40;
        click(395, 232);
    }
    else if (phase == 40 && !marked(renderer, contour, 0x1687df, NULL))
    {
        phase = 41;
        click(226, 144);
    }
    else if (phase == 41 && marked(renderer, contour, 0x1687df, NULL))
    {
        phase = 42;
        puts("PASS the SVG arrow selected a figure while its source editor stayed open");
        fflush(stdout);
        click(112, 120);
    }
    else if (phase == 42 && pixel(renderer, 102, 120) == 0xaed4f2)
    {
        phase = 43;
        released = SDL_GetTicks();
        if (undo_brush)
        {
            fresh_stroke(185);
            fresh_stroke(165);
        }
        fresh_stroke(215);
        secondary(291, 216);
    }
    else if (phase == 43 && pixel(renderer, 293, 217) == 0x293d53)
    {
        phase = 44;
        click(314, 266);
    }
    else if (phase == 44 && pixel(renderer, 600, 392) == 0x6ba3be &&
             pixel(renderer, 675, 418) == 0xf2f3f1)
    {
        phase = 45;
        SDL_SetClipboardText("");
        if (undo_brush)
        {
            FILE *marker = fopen("table-ready", "w");
            if (!marker || fclose(marker) || !SDL_AddTimer(10, apply_before_typing, NULL))
            {
                exit(2);
            }
        }
        else
        {
            type_fresh_source(0, NULL);
        }
    }
    else if (phase == 45)
    {
        char *text = SDL_GetClipboardText();
        const int matched = text && !strcmp(text, "trace(\"fresh brush\");");
        SDL_free(text);
        if (matched)
        {
            phase = undo_brush ? 49 : 46;
            puts("PASS the fresh brush opened an editable bound script from its context menu");
            if (undo_brush && SDL_GetTicks() - released < 11000)
            {
                FILE *marker = fopen("table-shifted", "w");
                if (!marker || fclose(marker))
                {
                    exit(2);
                }
                puts("PASS source was editable while Dis and the fit were blocked");
            }
            fflush(stdout);
            /* EN/RU: Restore the SVG card / вернуть окно SVG его карточкой. */
            click(33, 48);
            switch_at = SDL_GetTicks() + 1000;
            SDL_AddTimer(1050, brush_wake, NULL);
        }
    }
    else if (phase == 46 && pixel(renderer, 200, 10) == 0x2546d4)
    {
        phase = 48;
        fputs("AS3 SVG focus confirmed, requesting Save\n", stderr);
        switch_at = SDL_GetTicks() + 1200;
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        SDL_AddTimer(1250, brush_wake, NULL);
    }
    else if (phase == 48)
    {
        char svg[32768];
        FILE *file = fopen("Scene.svg", "r");
        if (file != NULL)
        {
            const size_t size = fread(svg, 1, sizeof(svg) - 1, file);
            fclose(file);
            svg[size] = '\0';
            if (strstr(svg, "74726163652822667265736820627275736822293b") != NULL)
            {
                phase = 17;
                puts("PASS the fresh brush and its script were saved in the same SVG");
                fflush(stdout);
                close_native_window(renderer);
            }
        }
        if (phase == 48 && SDL_GetTicks() >= switch_at)
        {
            switch_at = SDL_GetTicks() + 1200;
            chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
            SDL_AddTimer(1250, brush_wake, NULL);
        }
    }
    else if (phase == 49 && pixel(renderer, 200, 10) == 0x2546d4)
    {
        phase = 50;
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
    }
    else if ((phase == 46 || phase == 49) && SDL_GetTicks() >= switch_at)
    {
        switch_at = SDL_GetTicks() + 1000;
        click(33, 48);
        SDL_AddTimer(1050, brush_wake, NULL);
    }
    else if (phase == 50 && !marked(renderer, (SDL_Rect){278, 207, 32, 19}, 0x245ac4, NULL))
    {
        phase = 51;
        const Uint32 elapsed = SDL_GetTicks() - released;
        if (elapsed < 11000)
        {
            puts("PASS the middle brush finished in parallel and Undo cancelled the last fit");
            fflush(stdout);
        }
        SDL_AddTimer(elapsed < 14000 ? 14000 - elapsed : 20, brush_wake, NULL);
    }
    else if (phase == 51 && SDL_GetTicks() - released >= 14000 &&
             marked(renderer, (SDL_Rect){278, 177, 32, 19}, 0x245ac4, NULL) &&
             marked(renderer, (SDL_Rect){278, 157, 32, 19}, 0x245ac4, NULL) &&
             !marked(renderer, (SDL_Rect){278, 207, 32, 19}, 0x245ac4, NULL))
    {
        phase = 17;
        puts("PASS the late fit never revived the cancelled brush stroke");
        fflush(stdout);
        close_native_window(renderer);
    }
    else if (phase == 20 && marked(renderer, source, 0xaed4f2, NULL))
    {
        phase = 21;
        puts("PASS the bound AS2 editor displayed its single this completion");
        fflush(stdout);
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        select_all();
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 21)
    {
        char *text = SDL_GetClipboardText();
        const int matched = text && !strcmp(text, "this");
        SDL_free(text);
        if (matched)
        {
            phase = 22;
            click(33, 48);
        }
    }
    else if (phase == 22 && pixel(renderer, 226, 144) == 0xe04444)
    {
        phase = 23;
        secondary(226, 144);
    }
    else if (phase == 23 && pixel(renderer, 228, 145) == 0x293d53)
    {
        phase = 24;
        opened = SDL_GetTicks();
        click(247, 190);
    }
    else if (phase == 24 && marked(renderer, source_title, 0x2546d4, NULL))
    {
        phase = 25;
        select_all();
        SDL_SetClipboardText("");
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 25)
    {
        char *text = SDL_GetClipboardText();
        const int matched = text && !strcmp(text, "this");
        SDL_free(text);
        if (!matched)
        {
            present(renderer);
            return;
        }
        fprintf(stderr, "Object script reopened with the same draft in %u ms\n", SDL_GetTicks() - opened);
        puts("PASS object code reopened the same unsaved draft with keyboard focus");
        fflush(stdout);
        phase = 3;
        type_text("// Ж 🚀");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("this._rotation += ;");
        chord(SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
    }
    else if (phase == 3 && !hovered && marked(renderer, source, 0xffeaf0, &message) &&
             marked(renderer, shelf, 0xffeaf0, NULL) && diagnostic(renderer, 0xbf391e))
    {
        hovered = 1;
        puts("PASS the bound compiler marked the source with a balloon that can span the shelf");
        fflush(stdout);
        hover(message.x, message.y);
    }
    else if (phase == 3 && hovered == 1 && pixel(renderer, message.x, message.y) != 0xffeaf0 &&
             diagnostic(renderer, 0xbf391e))
    {
        hovered = 2;
        puts("PASS the diagnostic balloon moved away from the mouse pointer");
        fflush(stdout);
        hover(920, 580);
    }
    else if (phase == 3 && hovered == 2 && diagnostic(renderer, 0xffeaf0))
    {
        ++phase;
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 4 && !diagnostic(renderer, 0xffeaf0) && diagnostic(renderer, 0xbf391e))
    {
        ++phase;
        chord(SDLK_F8, SDL_SCANCODE_F8, KMOD_NONE);
    }
    else if (phase == 5 && diagnostic(renderer, 0xffeaf0))
    {
        ++phase;
        puts("PASS Escape hid the message and F8 reopened it on the same error");
        fflush(stdout);
        click(343, 420);
        select_all();
        type_text(from_console ? "this._rotation +=3;" : "this._rotation += 2;");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("this.gotoAndPlay(1);");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        type_text("trace(\"ROTATION:\" + ");
        type_text("this._rotation);");
        chord(SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
    }
    else if (phase == 6 && pixel(renderer, 431, 8) == 0x28554a && !diagnostic(renderer, 0xffeaf0))
    {
        if (from_console)
        {
            phase = 61;
            click(150, 133);
        }
        else
        {
            ++phase;
            click(968, 346);
        }
    }
    else if (phase == 61 && pixel(renderer, 150, 121) == 0x2546d4)
    {
        phase = 7;
        click(968, 346);
    }
    else if (phase == 7 && pixel(renderer, 970, 356) == 0xffca6d &&
             pixel(renderer, 915, 339) == 0x4e5355)
    {
        ++phase;
        click(894, 346);
    }
    else if (phase == 8 && pixel(renderer, 800, 542) == 0xf2f3f1 &&
             pixel(renderer, 431, 8) == 0x28554a)
    {
        ++phase;
        SDL_SetClipboardText("");
        click(800, 542);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 9 && rotation_traced(from_console))
    {
        ++phase;
        puts(from_console ? "PASS Build Run from the console opened the bound AS2 rotation script" :
             "PASS Build Run opened a movie for the bound AS2 rotation script");
        fflush(stdout);
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 9)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 10 && from_console && pixel(renderer, 193, 73) != 0x26374a)
    {
        phase = 17;
        close_native_window(renderer);
    }
    else if (phase == 10 && !from_console && pixel(renderer, 300, 392) == 0x6ba3be)
    {
        ++phase;
        click(343, 420);
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 11 && pixel(renderer, 193, 73) == 0x395769)
    {
        ++phase;
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
    }
    else if (phase == 12 && title(renderer, 0x212f3d, &source_x, &source_y))
    {
        ++phase;
        SDL_SetClipboardText("");
        chord(SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 13)
    {
        char *text = SDL_GetClipboardText();
        const int matching = text && strstr(text, "this._rotation += 2;") && strstr(text, "this.gotoAndPlay(1);");
        SDL_free(text);
        if (matching)
        {
            phase = 131;
            puts("PASS Debug opened the exact bound AS2 source at a scene stop");
            fflush(stdout);
            before_step = movie_stop_stamp(renderer);
            SDL_SetClipboardText("");
            chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        }
    }
    else if (phase == 131 && step_stop && step_stop != before_step &&
             title(renderer, 0x212f3d, &source_x, &source_y))
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        phase = 132;
    }
    else if (phase == 132)
    {
        char *text = SDL_GetClipboardText();
        const int matched = text && !strcmp(text, "this.gotoAndPlay(1);");
        SDL_free(text);
        if (matched)
        {
            phase = 14;
            puts("PASS Debug Movie followed an AS2 object script step in the same source window");
            fflush(stdout);
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        }
    }
    else if (phase == 14 && pixel(renderer, source_x, source_y) != 0x212f3d)
    {
        ++phase;
        /* Escape returns the keyboard to the stopped movie. / Escape возвращает фокус ролику. */
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 15 && pixel(renderer, 193, 73) == 0x335144)
    {
        ++phase;
        SDL_SetClipboardText("");
        click(800, 542);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 16 && rotation_traced(from_console))
    {
        phase = 161;
        puts("PASS Debug continued the bound AS2 MovieClip and produced its trace");
        fflush(stdout);
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
    }
    else if (phase == 161 && pixel(renderer, 193, 73) != 0x335144 &&
             pixel(renderer, 193, 73) != 0x395769)
    {
        phase = 17;
        puts("PASS Debug closed the movie after continuation");
        close_native_window(renderer);
    }
    else if (phase == 16)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 17 && pixel(renderer, 870, 52) == 0x293d53)
    {
        ++phase;
        click(630, 119);
    }
    present(renderer);
}
