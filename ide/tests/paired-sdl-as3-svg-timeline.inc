/* Copyright (c) 2026 bhgv
 * EN: Step through held SVG exposures and compare the unchanged saved scene.
 * RU: Перелистывать удерживаемые экспозиции SVG и сверять неизменную сцену.
 */


/* EN: Find the disabled previous and enabled next cells on the scene strip.
 * RU: Найти неактивную предыдущую и активную следующую кнопки полосы сцены. */
static int timeline_buttons(SDL_Renderer *renderer, SDL_Point *buttons)
{
    enum { Width = 260, Height = 110, Stride = Width * 3 };
    const SDL_Rect region = {81, 65, Width, Height};
    unsigned char pixels[Height * Stride];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Stride) != 0)
    {
        return 0;
    }
    for (int y = 0; y + 6 < Height; ++y)
    {
        for (int x = 0; x + 48 < Width; ++x)
        {
            const unsigned char *left = pixels + y * Stride + x * 3;
            const unsigned char *right = left + 26 * 3;
            const unsigned char *bottom = left + 6 * Stride;
            if (left[0] == 0x26 && left[1] == 0x37 && left[2] == 0x4a &&
                right[0] == 0x32 && right[1] == 0x4b && right[2] == 0x61 &&
                memcmp(left, bottom, 3) == 0)
            {
                buttons->x = region.x + x + 3;
                buttons->y = region.y + y + 3;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Advance the retained scene cursor across a held exposure and one new key.
 * RU: Перевести удерживаемый курсор сцены через повтор экспозиции и новый ключ. */
static void advance_timeline(SDL_Renderer *renderer)
{
    static SDL_Point buttons; /* Previous and next hit cells. */
    switch (step)
    {
    case 0:
        if (!timeline_buttons(renderer, &buttons) ||
            !has_fill(renderer, 0x245ac4) || !has_fill(renderer, 0xe04444) || has_fill(renderer, 0x9933bb))
        {
            return;
        }
        click(buttons.x + 26, buttons.y);
        break;
    case 1:
        if (pixel(renderer, buttons.x, buttons.y) != 0x324b61 ||
            !has_fill(renderer, 0x245ac4) || !has_fill(renderer, 0xe04444))
        {
            return;
        }
        click(buttons.x + 26, buttons.y);
        break;
    case 2:
        if (!has_fill(renderer, 0x229955) || !has_fill(renderer, 0x245ac4) ||
            has_fill(renderer, 0xe04444) || has_fill(renderer, 0x9933bb))
        {
            return;
        }
        swatch_chord(buttons.x, buttons.y, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 3:
        if (pixel(renderer, buttons.x, buttons.y) != 0x26374a || !has_fill(renderer, 0xe04444))
        {
            return;
        }
        swatch_chord(buttons.x + 26, buttons.y, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 4:
        if (pixel(renderer, buttons.x + 26, buttons.y) != 0x26374a || !has_fill(renderer, 0x229955))
        {
            return;
        }
        swatch_chord(buttons.x, buttons.y, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 5:
        if (!has_fill(renderer, 0xe04444) || !has_fill(renderer, 0x245ac4) ||
            has_fill(renderer, 0x229955) || has_fill(renderer, 0x9933bb))
        {
            return;
        }
        puts("PASS AS3 scrubbed held SVG exposures across two visible layers and a hidden layer");
        click(buttons.x + 52, buttons.y);
        break;
    case 6:
        if (!has_fill(renderer, 0x229955) ||
            pixel(renderer, buttons.x + 26, buttons.y) != 0x26374a)
        {
            return;
        }
        puts("PASS AS3 played the held SVG exposures and stopped at the last frame");
        click(buttons.x + 52, buttons.y);
        break;
    case 7:
        if (!has_fill(renderer, 0xe04444) ||
            pixel(renderer, buttons.x + 52, buttons.y) != 0x366e74)
        {
            return;
        }
        click(buttons.x + 52, buttons.y);
        break;
    case 8:
        if (!has_fill(renderer, 0xe04444) ||
            pixel(renderer, buttons.x + 52, buttons.y) != 0x324b61)
        {
            return;
        }
        puts("PASS AS3 restarted and paused the held SVG exposures");
        click(25, 61);
        break;
    case 9:
        if (pixel(renderer, 85, 125) != 0x30445b)
        {
            return;
        }
        click(110, 125);
        break;
    case 10:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Сцена.svg", 1);
        break;
    case 11:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Сцена.svg", F_OK) != 0)
        {
            return;
        }
        click(25, 61);
        break;
    case 12:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
