/* Copyright (c) 2026 bhgv
 * EN: Open the authored scene panel with a physical SDL click.
 * RU: Открыть панель сцены физическим щелчком SDL.
 */

static int scene_clicked; /* Retains one posted click for this test session. */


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
    }
}
