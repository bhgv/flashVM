/* Copyright (c) 2026 bhgv
 * EN: Use native SDL input to name and move an actual SVG object.
 * RU: Назначить имя и перенести объект SVG нативным вводом SDL.
 */

static unsigned object_id_phase; /* Waits for the initial shape, ID button, field and move. */


/* EN: Open the prepared drawing via the live Open dialog.
 * RU: Открыть подготовленный рисунок через штатный диалог Open. */
static void start_object_id(void)
{
    object_id_phase = 1;
    open_vector();
}


/* EN: Advance only after the pane has painted the expected state.
 * RU: Продолжить только после показа ожидаемого состояния панели. */
static void inspect_object_id(SDL_Renderer *renderer)
{
    if (object_id_phase == 1 && ink_pixel(renderer, 200, 462) == 0xe04444)
    {
        object_id_phase = 2;
        key(SDL_KEYDOWN, SDLK_v, KMOD_NONE);
        click(200, 462);
    }
    else if (object_id_phase == 2 && ink_pixel(renderer, 455, 550) == 0xe0e8e4)
    {
        object_id_phase = 3;
        click(438, 550); /* ID below the right-hand swatches. */
    }
    else if (object_id_phase == 3 && ink_pixel(renderer, 300, 414) == 0xe0e8e4)
    {
        object_id_phase = 4;
        text("hero.sprite");
        key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
    }
    else if (object_id_phase == 4 && ink_pixel(renderer, 300, 414) == 0xffffff)
    {
        object_id_phase = 5;
        drag(200, 462, 220, 475);
    }
    else if (object_id_phase == 5 && ink_pixel(renderer, 226, 479) == 0xe04444)
    {
        SDL_Event quit;
        object_id_phase = 0;
        shortcut(SDLK_s);
        memset(&quit, 0, sizeof(quit));
        quit.type = SDL_QUIT;
        post(&quit);
        puts("PASS named SVG object moved with SDL and requested Save");
    }
}
