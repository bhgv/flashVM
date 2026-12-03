/* Copyright (c) 2026 bhgv
 * EN: Click scene controls and verify an interactive movie on the actual SDL surface.
 * RU: Нажимать управление сцены и проверять интерактивный ролик на поверхности SDL.
 */

static int scene_visible; /* The palette and its controls have reached the native surface. */
static unsigned scene_drag_step; /* Number of companion/window input sequences started. */
static unsigned scene_timeline_step; /* Native ruler and layer-cell input checkpoint. */
static unsigned movie_step; /* Number of preview click transitions posted and observed. */


/* EN: Wait for the startup SVG's companion and its styled tabs at 960×640.
 * RU: Дождаться палитры стартового SVG и её оформленных вкладок при 960×640. */
static void inspect_scene_palette(SDL_Renderer *renderer)
{
    if (!scene_visible && getenv("FVM_PAIRED_TEST_SCENE_PALETTE") &&
        ink_pixel(renderer, 860, 87) == 0x6ba3be)
    {
        const unsigned tab = ink_pixel(renderer, 850, 109);
        if (tab != 0x252b2e && tab != 0xffca6d)
        {
            return;
        }
        scene_visible = 1;
        puts("PASS SDL observed the initially visible Scene palette");
        if (getenv("FVM_PAIRED_TEST_SCENE_PALETTE_DRAG"))
        {
            scene_drag_step = 1;
            drag(750, 85, 444, 193);
        }
        if (getenv("FVM_PAIRED_TEST_SCENE_TIMELINE"))
        {
            scene_timeline_step = 1;
            click(630, 109);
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
    if (scene_timeline_step == 1 && ink_pixel(renderer, 660, 114) == 0xffca6d &&
        ink_pixel(renderer, 682, 135) == 0xb29cf4)
    {
        scene_timeline_step = 2;
        click(654, 166);
    }
    else if (scene_timeline_step == 2 && ink_pixel(renderer, 645, 162) == 0xffca6d &&
        ink_pixel(renderer, 645, 182) == 0xb7d9e7)
    {
        scene_timeline_step = 3;
        puts("PASS SDL selected the layer and frame from one timeline cell");
        button(SDL_MOUSEBUTTONDOWN, 654, 126);
        for (int x = 678; x <= 770; x += 23)
        {
            SDL_Event event;
            memset(&event, 0, sizeof(event));
            event.type = SDL_MOUSEMOTION;
            event.motion.state = SDL_BUTTON_LMASK;
            event.motion.x = x;
            event.motion.y = 126 + (x - 678);
            post(&event);
        }
        button(SDL_MOUSEBUTTONUP, 770, 220);
    }
    else if (scene_timeline_step == 3 && ink_pixel(renderer, 761, 162) == 0xffca6d)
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
        ink_pixel(renderer, 860, 87) != 0x6ba3be)
    {
        scene_drag_step = 2;
        click(312, 215);
        puts("PASS SDL moved the Scene palette over its SVG window");
    }
    else if (scene_drag_step == 2 && ink_pixel(renderer, 355, 221) == 0xffca6d)
    {
        scene_drag_step = 3;
        drag(180, 85, 240, 119);
        puts("PASS SDL clicked Timeline above the drawing area");
    }
}


/* EN: Confirm the test movie moved the red clip along its scripted positions,
 * driving each transition with a primary click in the default SVG pane.
 * RU: Проверить положения красного клипа на сцене, вызывая каждый переход
 * основным щелчком по листу стандартной панели SVG. */
static void inspect_scene_movie(SDL_Renderer *renderer)
{
    const int first_x = 191; /* Inside the first scripted pose, outside the source path. */
    const int last_x = 219;  /* Inside the second scripted pose. */
    const int y = 141;       /* Both authored poses cover this output row. */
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
