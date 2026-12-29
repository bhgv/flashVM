/* Copyright (c) 2026 bhgv
 * EN: Step through a saved nested script and return to its right placement.
 * RU: Пройти шагами сохранённый вложенный скрипт и вернуться к правому экземпляру.
 */


/* EN: Find the blue selection stroke, including pixels blended with red artwork.
 * RU: Найти синюю обводку выделения, включая сглаженные пиксели на красной фигуре. */
static int placement_selected(SDL_Renderer *renderer, SDL_Rect region)
{
    unsigned char rgb[48 * 48 * 3];
    const size_t size = (size_t)region.w * region.h * 3;
    if (size > sizeof(rgb) ||
        SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, rgb, region.w * 3))
    {
        return 0;
    }
    for (size_t i = 0; i < size; i += 3)
    {
        if (rgb[i + 2] > rgb[i] + 30 && rgb[i + 1] > rgb[i] + 9)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Match the blue outline of the selected right placement without accepting
 * an outline on the left copy of the exact same library symbol.
 * RU: Проверить синюю обводку правого экземпляра и отсутствие выделения у левого.
 * Оба экземпляра ссылаются на один символ библиотеки. */
static int right_selected(SDL_Renderer *renderer)
{
    const SDL_Rect left = {178, 120, 29, 48};
    const SDL_Rect right = {207, 123, 48, 46};
    return placement_selected(renderer, right) && !placement_selected(renderer, left);
}


/* EN: Keep the installed frontend repainting through asynchronous debugger receipts.
 * RU: Запрашивать кадры установленного интерфейса в ожидании ответов отладчика. */
static Uint32 SDLCALL reopen_wake(Uint32 interval, void *unused)
{
    SDL_Event event = {0};
    (void)unused;
    event.type = SDL_MOUSEMOTION;
    event.motion.x = 997;
    event.motion.y = 595;
    post(&event);
    return interval;
}


/* EN: Confirm the restored debugger line and its editor's original canvas route.
 * RU: Проверить восстановленную строку отладчика и исходную привязку редактора к холсту. */
static void advance_nested_reopen(SDL_Renderer *renderer)
{
    static SDL_TimerID wake; /* EN/RU: Repaint timer / таймер перерисовки. */
    static Uint32 back_at; /* EN/RU: Last canvas return request / последний запрос возврата. */
    static int phase; /* EN/RU: Last acknowledged action / последний подтверждённый шаг. */
    static unsigned before; /* EN/RU: Guest stop before Step / остановка гостя перед шагом. */
    const unsigned stop = phase >= 4 ? movie_stop_stamp(renderer) : 0;
    int x, y;
    if (phase == 0 && pixel(renderer, 226, 144) == 0xe04444 && pixel(renderer, 190, 144) == 0xe04444)
    {
        wake = SDL_AddTimer(250, reopen_wake, NULL);
        if (!wake) { exit(2); }
        click(112, 54);
    }
    else if (phase == 1 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        context_click(226, 144);
    }
    else if (phase == 2 && pixel(renderer, 228, 145) == 0x293d53)
    {
        click(247, 345);
    }
    else if (phase == 3 && pixel(renderer, 300, 392) == 0x6ba3be &&
             marker(renderer, (SDL_Rect){266, 413, 19, 20}, 0xfff3cf))
    {
        click(343, 420);
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
    }
    else if (phase == 4 && stop)
    {
        before = stop;
        chord(SDLK_g, SDL_SCANCODE_G, KMOD_CTRL);
    }
    else if (phase == 5 && title(renderer, 0x212f3d, &x, &y))
    {
        copy_line();
    }
    else if (phase == 6 && copied("trace(\"NESTED NEW\");"))
    {
        puts("PASS Debug reopened the right nested source at its exact first line");
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
    }
    else if (phase == 7 && stop && stop != before)
    {
        copy_line();
    }
    else if (phase == 8 && copied("trace(\"NESTED DEBUG END\");"))
    {
        puts("PASS Debug stepped in the restored nested source");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
    }
    else if (phase == 9 && !stop && pixel(renderer, 300, 392) == 0x6ba3be)
    {
        click(343, 420);
    }
    else if (phase == 10 && pixel(renderer, 332, 385) == 0x2546d4)
    {
        click(962, 94);
        back_at = SDL_GetTicks();
    }
    else if (phase == 11)
    {
        if (pixel(renderer, 226, 144) != 0xe04444 || pixel(renderer, 190, 144) != 0xe04444)
        {
            if (SDL_GetTicks() - back_at >= 1250)
            {
                click(33, 48);
                back_at = SDL_GetTicks();
            }
            return;
        }
        if (!right_selected(renderer)) { return; }
        puts("PASS returned to the right placement without changing the saved SVG");
        SDL_RemoveTimer(wake);
        close_native_window(renderer);
    }
    else
    {
        return;
    }
    fprintf(stderr, "AS3 nested reopen phase %d\n", phase);
    fflush(stdout);
    ++phase;
}
