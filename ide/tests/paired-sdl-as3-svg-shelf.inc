/* Copyright (c) 2026 bhgv
 * EN: Probe the live and docked SVG shelf raster from the SDL replay.
 * RU: Проверить эскизы открытых и свёрнутых окон SVG в сценарии SDL.
 */


/* EN: Find the horizontal dock glyph in the active SVG title band.
 * RU: Найти горизонтальный значок сворачивания в заголовке активного SVG. */
static int dock(SDL_Renderer *renderer)
{
    int title_x, title_y;
    if (!title(renderer, 0x4b657d, &title_x, &title_y))
    {
        return 0;
    }
    enum { Width = 860, Height = 24 };
    const SDL_Rect region = {80, title_y - 10, Width, Height};
    unsigned char pixels[Width * Height * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    for (int row = 1; row < Height - 1; ++row)
    {
        for (int col = title_x - region.x; col < Width - 29; ++col)
        {
            const unsigned char *glyph = pixels + (row * Width + col) * 3;
            const unsigned char *square = glyph + 21 * 3;
            if (glyph[-3] == 0x4b && glyph[0] == 0xc8 && glyph[1] == 0xd7 && glyph[2] == 0xe5 &&
                glyph[7 * 3] == 0xc8 && glyph[9 * 3] == 0x4b && square[0] == 0xc8 && square[1] == 0xd7 &&
                square[2] == 0xe5)
            {
                click(region.x + col + 4, region.y + row);
                return 1;
            }
        }
    }
    return 0;
}


enum { ShelfWidth = 23, ShelfHeight = 20, ShelfBytes = ShelfWidth * ShelfHeight * 3 };


/* EN: Copy the image of the first shelf slot in stage pixels.
 * RU: Скопировать эскиз первого слота полки в пикселях сцены. */
static int read_shelf(SDL_Renderer *renderer, unsigned char *pixels)
{
    const SDL_Rect region = {15, 156, ShelfWidth, ShelfHeight};
    return SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, ShelfWidth * 3) == 0;
}


/* EN: Compare the SVG content of two previews below the caption, whose dirty marker survives Undo.
 * RU: Сравнить содержимое двух эскизов ниже заголовка, где после Undo остаётся отметка правки. */
static int preview_equals(SDL_Renderer *renderer, const unsigned char *expected)
{
    const size_t content = ShelfWidth * 3 * 4;
    unsigned char pixels[ShelfBytes];
    return read_shelf(renderer, pixels) &&
        memcmp(pixels + content, expected + content, sizeof(pixels) - content) == 0;
}


/* EN: Check the copied content of the one shelf card independently of the canvas.
 * RU: Проверить копию содержимого карточки отдельно от холста. */
static int shelf_color(SDL_Renderer *renderer, unsigned int color)
{
    unsigned char pixels[ShelfBytes];
    if (!read_shelf(renderer, pixels))
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        const unsigned int rgb = ((unsigned int)pixels[byte] << 16) |
            ((unsigned int)pixels[byte + 1] << 8) | pixels[byte + 2];
        if (rgb == color)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Distinguish the desktop zoom pair from the scene's full-width Frame button.
 * RU: Отличить пару кнопок масштаба стола от широкой кнопки «Кадр» в сцене. */
static int desktop_zoom_pair(SDL_Renderer *renderer)
{
    return pixel(renderer, 957, 294) == 0x252b2e && pixel(renderer, 981, 294) == 0x252b2e &&
           pixel(renderer, 969, 294) != 0x252b2e;
}
