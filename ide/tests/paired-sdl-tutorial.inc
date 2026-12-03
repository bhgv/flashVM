/* Copyright (c) 2026 bhgv
 * EN: Open and page real tutorials from the right shelf under SDL.
 * RU: Открыть и листать настоящие уроки с правой полки через SDL.
 */
static unsigned tutorial_phase; /* Menu, list, chart, language and shutdown. */
static unsigned tutorial_pixel; /* Background before opening a native menu. */
static unsigned tutorial_title; /* Glyph coverage in the initial viewer title. */


/* EN: Hash the Help title to observe the language switch in the presented pixels.
 * RU: Сравнить пиксели заголовка справки после смены языка. */
static unsigned help_title_pixels(SDL_Renderer *renderer)
{
    unsigned hash = 0;
    for (int y = 365; y < 381; ++y)
    {
        for (int x = 101; x < 198; x += 2)
        {
            hash = hash * 31 + ink_pixel(renderer, x, y);
        }
    }
    return hash;
}


/* EN: Detect the distinctive vector diagram strip, independently of glyph coverage.
 * RU: Определить полосу векторной схемы независимо от пикселей шрифта. */
static int help_chart(SDL_Renderer *renderer)
{
    for (int y = 426; y < 560; ++y)
    {
        if (ink_pixel(renderer, 116, y) == 0x1b3159 && ink_pixel(renderer, 310, y) == 0x1b3159)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Select the first lesson, then switch its language with Dis suspended.
 * RU: Открыть первый урок, затем сменить его язык при остановленном Dis. */
static void inspect_tutorials(SDL_Renderer *renderer)
{
    if (!desktop_ready || !getenv("FVM_PAIRED_TEST_TUTORIALS"))
    {
        return;
    }
    switch (tutorial_phase)
    {
    case 0:
        tutorial_phase = 1;
        tutorial_pixel = ink_pixel(renderer, 790, 231);
        click(927, 228);
        break;
    case 1:
        if (ink_pixel(renderer, 790, 231) != tutorial_pixel)
        {
            tutorial_phase = 2;
            click(826, 260);
        }
        break;
    case 2:
        if (ink_pixel(renderer, 300, 570) == 0xf7faff)
        {
            tutorial_phase = 3;
            click(226, 426);
        }
        break;
    case 3:
        if (help_chart(renderer))
        {
            tutorial_phase = 4;
            tutorial_title = help_title_pixels(renderer);
            puts("PASS Help submenu opened a Markdown lesson with vector SVG artwork");
            ink_dis = fixture_dis_pid();
            atexit(resume_ink_dis);
            suspend_ink_dis();
            click(403, 400);
        }
        break;
    case 4:
        if (help_chart(renderer) && help_title_pixels(renderer) != tutorial_title)
        {
            tutorial_phase = 5;
            puts("PASS Help switched to Russian while Dis was suspended");
            key(SDL_KEYDOWN, SDLK_PAGEDOWN, KMOD_NONE);
        }
        break;
    case 5:
        if (!help_chart(renderer))
        {
            SDL_Event event;
            tutorial_phase = 6;
            puts("PASS Help paged to the lesson steps while Dis was suspended");
            resume_ink_dis();
            memset(&event, 0, sizeof(event));
            event.type = SDL_QUIT;
            post(&event);
        }
        break;
    }
}
