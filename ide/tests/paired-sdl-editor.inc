/* Copyright (c) 2026 bhgv
 * EN: Observe a real numbered, colored buffer while DisVM cannot respond.
 * RU: Проверить настоящий буфер с номерами и цветами на остановленном DisVM.
 */
static unsigned editor_phase; /* Normal pane, maximized pane, input, dialog, exit. */
static unsigned editor_dialog; /* Pixels before the expected field transition. */
static Uint64 editor_typed; /* Monotonic time of the real SDL text event. */


/* EN: Classify drawn source and gutter inks from the real SDL raster.
 * RU: Выделить цвета исходника и номеров в настоящем растре SDL. */
static unsigned editor_inks(SDL_Renderer *renderer, SDL_Rect rect)
{
    unsigned char pixels[3 * 380 * 120];
    if (SDL_RenderReadPixels(renderer, &rect, SDL_PIXELFORMAT_RGB24, pixels, rect.w * 3) != 0)
    {
        exit(2);
    }
    unsigned found = 0;
    for (int i = 0; i < rect.w * rect.h * 3; i += 3)
    {
        const int r = pixels[i], g = pixels[i + 1], b = pixels[i + 2];
        if (b - r > 45 && b - g > 45)
        {
            found |= 1;
        }
        if (g - r > 18 && g - b > 10)
        {
            found |= 2;
        }
        if (r > 85 && r < 160 && g > r && b > g && b - r < 40)
        {
            found |= 4;
        }
    }
    return found;
}


/* EN: Observe a changed workspace field without reading a remote snapshot.
 * RU: Обнаружить изменение поля без чтения удалённого снимка. */
static unsigned editor_field_pixels(SDL_Renderer *renderer)
{
    unsigned hash = 0;
    for (int y = 244; y < 267; y += 2)
    {
        for (int x = 549; x < 640; x += 2)
        {
            hash = hash * 31 + ink_pixel(renderer, x, y);
        }
    }
    return hash;
}


/* EN: Observe SDL text in the committed maximized pane and in a modal editor
 * while the paired Dis process cannot answer.
 * RU: Увидеть текст SDL в развёрнутом окне и в диалоге, пока Dis не отвечает. */
static void inspect_local_editor(SDL_Renderer *renderer)
{
    if (!getenv("FVM_PAIRED_TEST_LOCAL_EDITOR") || !desktop_ready || editor_phase >= 5)
    {
        return;
    }
    const SDL_Rect source = {128, editor_phase ? 76 : 105, 350, 62};
    const SDL_Rect gutter = {211, 105, 32, 50};
    const unsigned inks = editor_inks(renderer, source);
    if (editor_phase == 0 && (inks & 1) && (editor_inks(renderer, gutter) & 4))
    {
        const Uint32 tick = SDL_GetTicks();
        editor_phase = 1;
        timed_pointer(tick, SDL_MOUSEBUTTONDOWN, 0, 195, 79);
        timed_pointer(tick, SDL_MOUSEBUTTONUP, 15, 195, 79);
        timed_pointer(tick, SDL_MOUSEBUTTONDOWN, 130, 195, 79);
        timed_pointer(tick, SDL_MOUSEBUTTONUP, 145, 195, 79);
    }
    else if (editor_phase == 1 && test_title_at(renderer, 750, 62) && !test_title_at(renderer, 750, 84))
    {
        FILE *pid = fopen("paired-ink-dis.pid", "r");
        if (!pid || fscanf(pid, "%d", &ink_dis) != 1 || ink_dis <= 1)
        {
            exit(2);
        }
        fclose(pid);
        atexit(resume_ink_dis);
        suspend_ink_dis();
        editor_phase = 2;
        shortcut(SDLK_END);
        editor_typed = SDL_GetPerformanceCounter();
        text("# Я🙂");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        shortcut(SDLK_a);
        shortcut(SDLK_x);
        shortcut(SDLK_v);
    }
    else if (editor_phase == 2 && (inks & 2))
    {
        editor_phase = 3;
        printf("Maximized text event to raster: %.2f ms\n",
            1000.0 * (SDL_GetPerformanceCounter() - editor_typed) / SDL_GetPerformanceFrequency());
        puts("PASS AS editor changed its text while Dis was suspended");
        resume_ink_dis();
        editor_dialog = editor_field_pixels(renderer);
        shortcut(SDLK_h);
    }
    else if (editor_phase == 3 && editor_field_pixels(renderer) != editor_dialog)
    {
        editor_phase = 4;
        editor_dialog = editor_field_pixels(renderer);
        suspend_ink_dis();
        text("value");
    }
    else if (editor_phase == 4 && editor_field_pixels(renderer) != editor_dialog)
    {
        editor_phase = 5;
        puts("PASS workspace field changed while Dis was suspended");
        resume_ink_dis();
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        text("code");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        shortcut(SDLK_s);
        SDL_Event quit;
        memset(&quit, 0, sizeof(quit));
        quit.type = SDL_QUIT;
        post(&quit);
    }
}
