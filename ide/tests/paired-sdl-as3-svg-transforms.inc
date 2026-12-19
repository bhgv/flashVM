/* Copyright (c) 2026 bhgv
 * EN: Observe affine vector edit previews before release and verify local cancellation.
 * RU: Сверить предпросмотр преобразований вектора до отпускания и проверить локальную отмену.
 */


/* EN: Grab the rectangle's resize and rotation handles without committing either test gesture.
 * RU: Захватить ручки размера и поворота прямоугольника без сохранения пробных преобразований. */
static int preview_transforms(SDL_Renderer *renderer, int x, int y)
{
    static int phase; /* Number of observed native preview changes. */
    switch (phase)
    {
    case 0:
        if (!overlay_visible(renderer, x + 130, y + 86))
        {
            return 0;
        }
        figure_hover_drag(x + 130, y + 86, 18, 15);
        break;
    case 1:
        if (!edit_preview_visible(renderer, x + 148, y + 101))
        {
            return 0;
        }
        puts("PASS AS3 previewed resizing about the opposite selection corner");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 2:
        if (edit_preview_visible(renderer, x + 148, y + 101) ||
            !overlay_visible(renderer, x + 130, y + 86))
        {
            return 0;
        }
        figure_release(x + 148, y + 101);
        figure_hover_drag(x + 75, y + 29, 18, -8);
        break;
    case 3:
        if (!edit_preview_visible(renderer, x + 136, y + 60))
        {
            return 0;
        }
        puts("PASS AS3 previewed rotation around the selected outline center");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    default:
        if (edit_preview_visible(renderer, x + 136, y + 60) ||
            !overlay_visible(renderer, x + 130, y + 86))
        {
            return 0;
        }
        figure_release(x + 93, y + 21);
        puts("PASS AS3 cancelled both provisional transforms before the SVG save");
        return 1;
    }
    fflush(stdout);
    ++phase;
    return 0;
}
