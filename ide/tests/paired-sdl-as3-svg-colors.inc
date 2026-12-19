/* Copyright (c) 2026 bhgv
 * EN: Edit SVG fill, stroke and gradient colors through the stock palette.
 * RU: Менять цвета заливки, штриха и градиента через штатную палитру SVG.
 */


/* EN: Locate the two swatches at the top of the ink gutter before applying paint.
 * RU: Найти два верхних образца палитры до применения краски. */
static int ink_swatches(SDL_Renderer *renderer, SDL_Point *palette)
{
    enum { Width = 280, Height = 290, Stride = Width * 3 };
    const SDL_Rect region = {81, 65, Width, Height};
    unsigned char pixels[Height * Stride];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Stride) != 0)
    {
        return 0;
    }
    for (int y = 0; y + 3 < Height; ++y)
    {
        for (int x = 0; x + 17 < Width; ++x)
        {
            const unsigned char *blue = pixels + y * Stride + x * 3;
            const unsigned char *red = blue + 13 * 3;
            if (blue[0] == 0x24 && blue[1] == 0x5a && blue[2] == 0xc4 &&
                red[0] == 0xe0 && red[1] == 0x44 && red[2] == 0x44)
            {
                palette->x = region.x + x + 2;
                palette->y = region.y + y + 2;
                return 1;
            }
        }
    }
    return 0;
}


/* EN: Send a physical modifier around the swatch click, as SDL does for a held key.
 * RU: Послать нажатие и отпускание модификатора вокруг щелчка по образцу. */
static void swatch_chord(int x, int y, SDL_Keycode key, SDL_Scancode scan, Uint16 modifiers)
{
    SDL_Event event = {0};
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = key;
    event.key.keysym.scancode = scan;
    event.key.keysym.mod = modifiers;
    event.key.state = SDL_PRESSED;
    post(&event);
    click(x, y);
    event.type = SDL_KEYUP;
    event.key.keysym.mod = KMOD_NONE;
    event.key.state = SDL_RELEASED;
    post(&event);
}


/* EN: Match an antialiased pixel to the expected blend within a small rounding tolerance.
 * RU: Сопоставить сглаженный пиксель с ожидаемой смесью с учётом округления. */
static int swatch_rgb(unsigned int rgb, int r, int g, int b)
{
    return abs((int)(rgb >> 16) - r) <= 5 && abs((int)((rgb >> 8) & 255) - g) <= 5 &&
        abs((int)(rgb & 255) - b) <= 5;
}


/* EN: Look for the changed gold outline next to the retained interior sample.
 * RU: Найти изменившийся золотой контур рядом с сохранённой точкой внутри фигуры. */
static int gold_stroke(SDL_Renderer *renderer, SDL_Point center)
{
    for (int y = center.y; y >= 65; --y)
    {
        if (swatch_rgb(pixel(renderer, center.x, y), 248, 217, 145))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Drive each color channel, remove and reapply the gradient, then Save As.
 * RU: Изменить каждый цвет, убрать и вернуть градиент, выполнить Save As. */
static void advance_colors(SDL_Renderer *renderer)
{
    static int tools_x, tools_y; /* Coordinates of the right-hand figure gutter. */
    static SDL_Point shape; /* Interior of the original painted figure. */
    static SDL_Point swatch; /* First color cell in the stock ink palette. */
    static int saving; /* Ordinary Save As replay is active. */
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    const int blue = swatch_rgb(pixel(renderer, shape.x, shape.y), 146, 173, 226);
    switch (step)
    {
    case 0:
        if (!transparent_paint(renderer, 50, 50, &shape) ||
            !figure_tool(renderer, 0x324b61, 0x324b61, &tools_x, &tools_y) ||
            !ink_swatches(renderer, &swatch))
        {
            return;
        }
        click(tools_x - 13, tools_y + 96);
        break;
    case 1:
        if (pixel(renderer, tools_x - 13, tools_y + 96) != 0x366e74)
        {
            return;
        }
        click(shape.x, shape.y);
        break;
    case 2:
        if (pixel(renderer, tools_x, tools_y + 175) != 0x324b61)
        {
            return;
        }
        click(swatch.x, swatch.y);
        break;
    case 3:
        if (!blue)
        {
            return;
        }
        swatch_chord(swatch.x + 13, swatch.y + 12, SDLK_LSHIFT, SDL_SCANCODE_LSHIFT, KMOD_LSHIFT);
        break;
    case 4:
        if (!gold_stroke(renderer, shape))
        {
            return;
        }
        swatch_chord(swatch.x + 13, swatch.y + 24, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 5:
        if (!swatch_rgb(pixel(renderer, shape.x, shape.y), 175, 163, 224))
        {
            return;
        }
        swatch_chord(swatch.x + 13, swatch.y + 24, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 6:
        if (!blue)
        {
            return;
        }
        swatch_chord(swatch.x + 13, swatch.y + 24, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 7:
        if (!swatch_rgb(pixel(renderer, shape.x, shape.y), 175, 163, 224) || !gold_stroke(renderer, shape))
        {
            return;
        }
        puts("PASS AS3 edited fill, stroke and gradient swatches on the selected shape");
        click(25, 61);
        saving = 1;
        step = 0;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
