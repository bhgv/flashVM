/* Copyright (c) 2026 bhgv
 * EN: Drive the bound brush canvas scenarios with the native SDL input probe.
 * RU: Проигрывать сценарии кисти с привязанным кодом через штатный ввод SDL.
 */


/* EN: Select the normal bound Save or a worker-gated history replay.
 * RU: Выбрать обычное сохранение кода или сценарий истории с задержкой потоков. */
typedef enum
{
    BrushReplayPlain, /* Save a single bound brush / сохранить один мазок со скриптом. */
    BrushReplayUndo,  /* Save after Undo / сохранить после отмены. */
    BrushReplayRedo   /* Save after Undo and Redo / сохранить после отмены и повтора. */
} BrushReplayHistory;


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


/* EN: Ask SDL for a frame while waiting for the focus or file receipt.
 * RU: Запросить кадр SDL в ожидании фокуса или подтверждения сохранения. */
static Uint32 SDLCALL brush_wake(Uint32 delay, void *unused)
{
    (void)delay;
    (void)unused;
    hover(326, 221);
    return 0;
}


/* EN: Detect the two earlier strokes and the expected source state in the saved file.
 * Python checks the full SVG afterward. Restored selects the save after Redo.
 * RU: Обнаружить два ранних мазка и нужное состояние кода в сохранённом файле.
 * Затем Python проверит весь SVG. Restored означает сохранение после повтора. */
static int saved_brush_pair(int restored)
{
    char svg[32768];
    const char prefix[] = "P|~|0|2382532|0|1|";
    const char *first;
    FILE *file = fopen("Scene.svg", "r");
    if (file == NULL)
    {
        return 0;
    }
    const size_t size = fread(svg, 1, sizeof(svg) - 1, file);
    fclose(file);
    svg[size] = '\0';
    first = strstr(svg, prefix);
    return first != NULL && strstr(first + sizeof(prefix) - 1, prefix) != NULL &&
           (strstr(svg, "74726163652822667265736820627275736822293b") != NULL) == restored;
}


/* EN: Drive one canvas phase using the current frame and the requested history variant.
 * Return the next phase. Only the replay's display thread changes the phase.
 * RU: Выполнить этап холста по кадру renderer и варианту history. Вернуть
 * следующий этап. Состояние меняет только поток показа сценария. */
static int replay_object_canvas(SDL_Renderer *renderer, int phase, BrushReplayHistory history)
{
    static Uint32 switch_at; /* EN/RU: Retry focus or Save after a receipt / повторить фокус или запись после ответа. */
    const SDL_Rect contour = {207, 123, 48, 46};
    const SDL_Rect last_brush = {278, 207, 32, 19};
    if (phase == 31 && pixel(renderer, 300, 392) != 0x6ba3be)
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
        if (history != BrushReplayPlain)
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
        if (history != BrushReplayPlain)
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
            phase = history == BrushReplayPlain ? 46 : 49;
            puts("PASS the fresh brush opened an editable bound script from its context menu");
            if (history != BrushReplayPlain)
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
    else if (phase == 50 && !marked(renderer, last_brush, 0x245ac4, NULL) &&
             marked(renderer, (SDL_Rect){278, 177, 32, 19}, 0x245ac4, NULL) &&
             marked(renderer, (SDL_Rect){278, 157, 32, 19}, 0x245ac4, NULL))
    {
        phase = 51;
        puts("PASS Undo removed the last brush and preserved the two earlier strokes");
        fflush(stdout);
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        SDL_AddTimer(1250, brush_wake, NULL);
    }
    else if (phase == 51 && saved_brush_pair(0) && !marked(renderer, last_brush, 0x245ac4, NULL))
    {
        puts("PASS Save wrote the surviving brush strokes");
        fflush(stdout);
        if (history == BrushReplayRedo)
        {
            phase = 52;
            chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        }
        else
        {
            phase = 17;
            close_native_window(renderer);
        }
    }
    else if (phase == 52 && marked(renderer, last_brush, 0x245ac4, NULL))
    {
        phase = 53;
        puts("PASS Redo restored the cancelled brush after the earlier Save");
        fflush(stdout);
        switch_at = SDL_GetTicks() + 1200;
        chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        SDL_AddTimer(1250, brush_wake, NULL);
    }
    else if (phase == 53 && saved_brush_pair(1) && marked(renderer, last_brush, 0x245ac4, NULL))
    {
        phase = 17;
        puts("PASS Save wrote the restored brush and its script");
        fflush(stdout);
        close_native_window(renderer);
    }
    else if (phase == 53 && SDL_GetTicks() >= switch_at)
    {
        switch_at = SDL_GetTicks() + 1200;
        if (pixel(renderer, 200, 10) == 0x2546d4)
        {
            chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
        }
        else
        {
            click(33, 48);
        }
        SDL_AddTimer(1250, brush_wake, NULL);
    }
    return phase;
}


/* EN: Open the restored brush's AS2 editor and run Test Movie in a fresh session.
 * Renderer supplies the scene, editor and Output pixels. Return the next phase.
 * RU: Открыть редактор AS2 восстановленного мазка и запустить Test Movie в новом сеансе.
 * Renderer даёт пиксели сцены, редактора и Output. Вернуть следующий этап. */
static int replay_reopened_brush(SDL_Renderer *renderer, int phase)
{
    const SDL_Rect brush = {278, 207, 32, 19};
    if (phase == -2 && marked(renderer, brush, 0x245ac4, NULL))
    {
        phase = 1;
        puts("PASS the saved brush appeared in a fresh desktop session");
        fflush(stdout);
        secondary(291, 216);
    }
    else if (phase == 1 && pixel(renderer, 293, 217) == 0x293d53)
    {
        phase = 2;
        click(314, 266);
    }
    else if (phase == 2 && pixel(renderer, 300, 392) == 0x6ba3be &&
             pixel(renderer, 265, 420) == 0xfff3cf)
    {
        phase = 3;
        SDL_SetClipboardText("");
        click(340, 419);
        chord(SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    else if (phase == 3)
    {
        char *text = SDL_GetClipboardText();
        const int matched = text && !strcmp(text, "trace(\"fresh brush\");");
        SDL_free(text);
        if (matched)
        {
            phase = 4;
            puts("PASS the reopened brush editor contained the exact saved AS2 script");
            fflush(stdout);
            click(968, 346);
        }
    }
    else if (phase == 4 && pixel(renderer, 970, 356) == 0xffca6d &&
             pixel(renderer, 915, 339) == 0x4e5355)
    {
        phase = 5;
        SDL_SetClipboardText("");
        click(894, 346);
    }
    else if (phase == 5)
    {
        static Uint32 copied_at;
        const Uint32 now = SDL_GetTicks();
        char *output = SDL_GetClipboardText();
        const int matched = output && !strcmp(output, "fresh brush\n");
        SDL_free(output);
        if (matched)
        {
            phase = 17;
            puts("PASS Test Movie ran the restored brush's saved AS2 script");
            fflush(stdout);
            close_native_window(renderer);
        }
        else if (now - copied_at >= 180 && copy_movie_output(renderer))
        {
            copied_at = now;
        }
    }
    return phase;
}
