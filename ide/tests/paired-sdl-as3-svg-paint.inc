/* Copyright (c) 2026 bhgv
 * EN: Verify composited SVG fill and stroke paint before saving the native document.
 * RU: Сверить композицию заливки и штриха SVG до сохранения штатного документа.
 */


/* EN: Count the two blended colors in the same captured SDL viewport.
 * RU: Подсчитать два смешанных цвета в одном снимке области SDL. */
static int transparent_paint(SDL_Renderer *renderer, int fill_alpha, int stroke_alpha, SDL_Point *center)
{
    enum { Width = 850, Height = 490, Channels = 3 };
    const SDL_Rect region = {81, 66, Width, Height};
    static unsigned char pixels[Width * Height * Channels]; /* Private readback on the renderer owner. */
    const int fill_dark = 255 - 223 * fill_alpha / 100;
    const int fill_light = 255 - 31 * fill_alpha / 100;
    const int stroke_dark = 255 - 223 * stroke_alpha / 100;
    const int stroke_light = 255 - 31 * stroke_alpha / 100;
    int fill = 0;
    int stroke = 0;
    int start_band = 0;
    int end_band = 0;
    int first_x = Width;
    int last_x = 0;
    int first_y = Height;
    int last_y = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * Channels) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += Channels)
    {
        const int red = pixels[byte];
        const int green = pixels[byte + 1];
        const int blue = pixels[byte + 2];
        if (abs(red - fill_light) <= 4 && abs(green - fill_dark) <= 4 && abs(blue - fill_dark) <= 4)
        {
            ++fill;
            if (center)
            {
                const int x = (int)(byte / Channels % Width);
                const int y = (int)(byte / (Channels * Width));
                first_x = x < first_x ? x : first_x;
                last_x = x > last_x ? x : last_x;
                first_y = y < first_y ? y : first_y;
                last_y = y > last_y ? y : last_y;
            }
        }
        if (abs(red - stroke_dark) <= 4 && abs(green - stroke_light) <= 4 && abs(blue - stroke_dark) <= 4)
        {
            ++stroke;
        }
        if (abs(green - 48) <= 3 && blue >= 208 && blue <= 224)
        {
            if (red >= 70 && red <= 100)
            {
                ++start_band;
            }
            if (red >= 152 && red <= 188)
            {
                ++end_band;
            }
        }
    }
    if (center && fill > 200)
    {
        center->x = region.x + (first_x + last_x) / 2;
        center->y = region.y + (first_y + last_y) / 2;
    }
    return fill > 200 && stroke > 50 && start_band > 50 && end_band > 50;
}


/* EN: Verify visible shape paint and select the normal SVG Save As operation.
 * RU: Проверить видимое оформление фигуры и выбрать штатную команду Save As. */
static void advance_paint(SDL_Renderer *renderer)
{
    const char *reopen = getenv("FVM_PAIRED_TEST_AS3_REOPEN_PAINT");
    const int edited = reopen && strcmp(reopen, "edited") == 0;
    switch (step)
    {
    case 0:
        if (!transparent_paint(renderer, edited ? 40 : 50, edited ? 60 : 50, NULL))
        {
            return;
        }
        if (reopen)
        {
            puts("PASS AS3 reopened the saved translucent and gradient paths");
            step = 3;
        }
        else
        {
            puts("PASS AS3 rendered independent SVG alpha and a linear gradient");
        }
        click(967, 20);
        break;
    case 1:
        if (pixel(renderer, 787, 76) != 0x30445b)
        {
            return;
        }
        click(817, 84);
        break;
    case 2:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Краска.svg", 1);
        break;
    case 3:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Краска.svg", F_OK) != 0)
        {
            return;
        }
        click(967, 20);
        break;
    case 4:
        if (pixel(renderer, 787, 138) != 0x30445b)
        {
            return;
        }
        click(817, 145);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Edit the two opacity channels independently and verify Undo and Redo before Save As.
 * RU: Изменить прозрачность заливки и штриха раздельно, проверить Undo и Redo до Save As. */
static void advance_opacity(SDL_Renderer *renderer)
{
    static int tools_x, tools_y; /* Right-hand toolbar before selecting a shape. */
    static SDL_Point shape; /* Interior of the original painted figure. */
    static int saving; /* The remaining steps use the ordinary paint Save As replay. */
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    switch (step)
    {
    case 0:
        if (!transparent_paint(renderer, 50, 50, &shape) ||
            !figure_tool(renderer, 0x324b61, 0x324b61, &tools_x, &tools_y))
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
        click(tools_x - 13, tools_y + 175);
        break;
    case 3:
        if (!transparent_paint(renderer, 40, 50, NULL))
        {
            return;
        }
        click(tools_x, tools_y + 213);
        break;
    case 4:
        if (!transparent_paint(renderer, 40, 60, NULL))
        {
            return;
        }
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 5:
        if (!transparent_paint(renderer, 40, 50, NULL))
        {
            return;
        }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 6:
        if (!transparent_paint(renderer, 40, 60, NULL))
        {
            return;
        }
        puts("PASS AS3 changed fill and stroke opacity independently and verified Undo and Redo");
        chord(SDLK_x, SDL_SCANCODE_X, KMOD_CTRL);
        break;
    case 7:
        if (pixel(renderer, shape.x, shape.y) != 0xffffff)
        {
            return;
        }
        chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        break;
    case 8:
        if (!transparent_paint(renderer, 40, 60, NULL))
        {
            return;
        }
        puts("PASS AS3 cut and pasted the styled SVG path through the session clipboard");
        click(967, 20);
        saving = 1;
        step = 0;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
