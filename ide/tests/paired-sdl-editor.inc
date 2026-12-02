/* Copyright (c) 2026 bhgv
 * EN: Observe a real numbered, colored buffer while DisVM cannot respond.
 * RU: Проверить настоящий буфер с номерами и цветами на остановленном DisVM.
 */
static unsigned editor_phase; /* Start, waiting for local paint, save, exit. */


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


/* EN: Type into the AS worker before resuming the exact fixture child.
 * RU: Ввести текст в поток AS до возобновления проверяемого процесса. */
static void inspect_local_editor(SDL_Renderer *renderer)
{
    if (!getenv("FVM_PAIRED_TEST_LOCAL_EDITOR") || !desktop_ready || editor_phase >= 3)
    {
        return;
    }
    const SDL_Rect source = {138, 105, 350, 50};
    const SDL_Rect gutter = {104, 105, 32, 50};
    const unsigned inks = editor_inks(renderer, source);
    if (editor_phase == 0 && (inks & 1) && (editor_inks(renderer, gutter) & 4))
    {
        FILE *pid = fopen("paired-ink-dis.pid", "r");
        if (!pid || fscanf(pid, "%d", &ink_dis) != 1 || ink_dis <= 1)
        {
            exit(2);
        }
        fclose(pid);
        atexit(resume_ink_dis);
        suspend_ink_dis();
        editor_phase = 1;
        shortcut(SDLK_END);
        text("# Я🙂");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        shortcut(SDLK_a);
        shortcut(SDLK_x);
        shortcut(SDLK_v);
    }
    else if (editor_phase == 1 && (inks & 2))
    {
        editor_phase = 2;
        puts("PASS AS editor changed its text while Dis was suspended");
        resume_ink_dis();
        shortcut(SDLK_h);
        text("value");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        text("code");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
        shortcut(SDLK_s);
        SDL_Event quit;
        memset(&quit, 0, sizeof(quit));
        quit.type = SDL_QUIT;
        post(&quit);
        editor_phase = 3;
    }
}
