/* Copyright (c) 2026 bhgv
 * EN: Click scene controls and verify an interactive movie on the actual SDL surface.
 * RU: Нажимать управление сцены и проверять интерактивный ролик на поверхности SDL.
 */

static int scene_top; /* EN/RU: Measured palette top / измеренный верх палитры. */

static int scene_visible; /* The palette and its controls have reached the native surface. */
static unsigned scene_drag_step; /* Number of companion/window input sequences started. */
static unsigned scene_timeline_step; /* Native ruler and layer-cell input checkpoint. */
static unsigned movie_step; /* Number of preview click transitions posted and observed. */


/* EN: Wait for the startup SVG's companion and its styled tabs at 960×640.
 * RU: Дождаться палитры стартового SVG и её оформленных вкладок при 960×640. */
static void inspect_scene_palette(SDL_Renderer *renderer)
{
    if (!scene_visible && getenv("FVM_PAIRED_TEST_SCENE_PALETTE"))
    {
        /* EN/RU: The header moves with the desktop layout / заголовок следует за раскладкой. */
        for (scene_top = 0; scene_top < 100; ++scene_top)
        {
            if (ink_pixel(renderer, 860, scene_top + 8) == 0x6ba3be)
            {
                break;
            }
        }
        if (scene_top == 100)
        {
            return;
        }
        const unsigned tab = ink_pixel(renderer, 855, scene_top + 37);
        if (tab != 0x252b2e && tab != 0xffca6d)
        {
            return;
        }
        scene_visible = 1;
        puts("PASS SDL observed the initially visible Scene palette");
        if (getenv("FVM_PAIRED_TEST_SCENE_PALETTE_DRAG"))
        {
            scene_drag_step = 1;
            drag(750, scene_top + 5, 444, 185);
        }
        if (getenv("FVM_PAIRED_TEST_SCENE_TIMELINE"))
        {
            scene_timeline_step = 1;
            click(630, scene_top + 34);
        }
        if (getenv("FVM_PAIRED_TEST_FRAME_DRAFT"))
        {
            key(SDL_KEYDOWN, SDLK_F9, 0);
            key(SDL_KEYUP, SDLK_F9, 0);
            text("// Черновик\n");
            text("_root.phase = ;\n");
            puts("PASS SDL opened frame actions and entered multiline source");
        }
    }
}


/* EN: Select the middle layer's fourth frame, scrub to nine and release below
 * the grid. Then open the ordinary action editor using the selected frame.
 * RU: Выбрать четвёртый кадр средней дорожки, провести до девятого и отпустить
 * ниже сетки. Затем открыть штатный редактор кода выбранного кадра. */
static void inspect_scene_timeline(SDL_Renderer *renderer)
{
    if (scene_timeline_step == 1 && ink_pixel(renderer, 660, scene_top + 39) == 0xffca6d &&
        ink_pixel(renderer, 682, scene_top + 63) == 0xb29cf4)
    {
        scene_timeline_step = 2;
        click(654, scene_top + 91);
    }
    else if (scene_timeline_step == 2 && ink_pixel(renderer, 645, scene_top + 87) == 0xffca6d &&
        ink_pixel(renderer, 645, scene_top + 107) == 0xb7d9e7)
    {
        scene_timeline_step = 3;
        puts("PASS SDL selected the layer and frame from one timeline cell");
        button(SDL_MOUSEBUTTONDOWN, 654, scene_top + 51);
        for (int x = 678; x <= 770; x += 23)
        {
            SDL_Event event;
            memset(&event, 0, sizeof(event));
            event.type = SDL_MOUSEMOTION;
            event.motion.state = SDL_BUTTON_LMASK;
            event.motion.x = x;
            event.motion.y = scene_top + 51 + (x - 678);
            post(&event);
        }
        button(SDL_MOUSEBUTTONUP, 770, 220);
    }
    else if (scene_timeline_step == 3 && ink_pixel(renderer, 761, scene_top + 87) == 0xffca6d)
    {
        scene_timeline_step = 4;
        key(SDL_KEYDOWN, SDLK_F9, 0);
        key(SDL_KEYUP, SDLK_F9, 0);
        puts("PASS SDL scrubbed the ruler and kept the selected layer");
    }
}


/* EN: Move the companion over the artwork, click Timeline there and then
 * move the document by its own header. The AS observer checks both placements.
 * RU: Перенести палитру на лист, нажать Timeline и затем перенести окно
 * документа за его заголовок. Наблюдатель AS проверяет оба положения. */
static void inspect_scene_drag(SDL_Renderer *renderer)
{
    if (scene_drag_step == 1 && ink_pixel(renderer, 440, 194) == 0x6ba3be &&
        ink_pixel(renderer, 860, scene_top + 10) != 0x6ba3be)
    {
        scene_drag_step = 2;
        click(312, 215);
        puts("PASS SDL moved the Scene palette over its SVG window");
    }
    else if (scene_drag_step == 2 && ink_pixel(renderer, 355, 221) == 0xffca6d)
    {
        scene_drag_step = 3;
        drag(180, 21, 240, 55);
        puts("PASS SDL clicked Timeline above the drawing area");
    }
}


/* EN: Confirm the test movie moved the red clip along its scripted positions,
 * driving each transition with a primary click in the separate test window.
 * RU: Проверить положения красного клипа на сцене, вызывая каждый переход
 * основным щелчком в отдельном окне проверки. */
static void inspect_scene_movie(SDL_Renderer *renderer)
{
    const int first_x = 218; /* Stage x=30 at the first pose's registration point. */
    const int last_x = 285;  /* Stage x=150 at the second pose's registration point. */
    const int y = 167;       /* Stage y=135 at both poses. */
    if (!scene_visible || movie_step == 2 || !getenv("FVM_PAIRED_TEST_MOVIE_POINTER"))
    {
        return;
    }
    const unsigned first = ink_pixel(renderer, first_x, y);
    const unsigned last = ink_pixel(renderer, last_x, y);
    if (movie_step == 0 && first == 0xe04444 && last == 0xffffff)
    {
        movie_step = 1;
        click(first_x, y);
    }
    else if (movie_step == 1 && first == 0xffffff && last == 0xe04444)
    {
        movie_step = 2;
        click(last_x, y);
        puts("PASS SDL clicked both scripted poses in Movie Test");
    }
}
