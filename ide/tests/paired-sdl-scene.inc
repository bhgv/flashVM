/* Copyright (c) 2026 bhgv
 * EN: Click scene controls and verify an interactive movie on the actual SDL surface.
 * RU: Нажимать управление сцены и проверять интерактивный ролик на поверхности SDL.
 */

static int scene_clicked; /* Retains one posted click for this test session. */
static unsigned movie_step; /* Number of preview click transitions posted and observed. */


/* EN: Inspect the startup SVG's rendered header in the 960×640 test window.
 * RU: Проверить отрисованный заголовок стартового SVG в тестовом окне 960×640. */
static void inspect_scene_toggle(SDL_Renderer *renderer)
{
    if (!scene_clicked && getenv("FVM_PAIRED_TEST_SCENE_TOGGLE") &&
        ink_pixel(renderer, 386, 81) == 0xe0e8e4)
    {
        scene_clicked = 1;
        click(365, 83);
        puts("PASS SDL clicked the visible Scene button");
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


/* EN: Confirm the test movie moved the red clip along its scripted positions,
 * driving each transition with a primary click in the default SVG pane.
 * RU: Проверить положения красного клипа на сцене, вызывая каждый переход
 * основным щелчком по листу стандартной панели SVG. */
static void inspect_scene_movie(SDL_Renderer *renderer)
{
    const int first_x = 212; /* Inside the first scripted pose, outside the source path. */
    const int last_x = 227;  /* Inside the second scripted pose. */
    const int y = 132;       /* Both authored poses cover this output row. */
    if (!scene_clicked || movie_step == 2 || !getenv("FVM_PAIRED_TEST_MOVIE_POINTER"))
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
