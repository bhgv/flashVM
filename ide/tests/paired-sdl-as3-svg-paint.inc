/* Copyright (c) 2026 bhgv
 * EN: Verify composited SVG fill and stroke paint before saving the native document.
 * RU: Сверить композицию заливки и штриха SVG до сохранения штатного документа.
 */


/* EN: Count the two blended colors in the same captured SDL viewport.
 * RU: Подсчитать два смешанных цвета в одном снимке области SDL. */
static int transparent_paint(SDL_Renderer *renderer)
{
    enum { Width = 850, Height = 490, Channels = 3 };
    const SDL_Rect region = {81, 66, Width, Height};
    static unsigned char pixels[Width * Height * Channels]; /* Private readback on the renderer owner. */
    int fill = 0;
    int stroke = 0;
    int start_band = 0;
    int end_band = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * Channels) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += Channels)
    {
        const int red = pixels[byte];
        const int green = pixels[byte + 1];
        const int blue = pixels[byte + 2];
        if (abs(red - 239) <= 4 && abs(green - 143) <= 4 && abs(blue - 143) <= 4)
        {
            ++fill;
        }
        if (abs(red - 143) <= 4 && abs(green - 239) <= 4 && abs(blue - 143) <= 4)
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
    return fill > 200 && stroke > 50 && start_band > 50 && end_band > 50;
}


/* EN: Verify visible shape paint and select the normal SVG Save As operation.
 * RU: Проверить видимое оформление фигуры и выбрать штатную команду Save As. */
static void advance_paint(SDL_Renderer *renderer)
{
    switch (step)
    {
    case 0:
        if (!transparent_paint(renderer))
        {
            return;
        }
        if (getenv("FVM_PAIRED_TEST_AS3_REOPEN_PAINT"))
        {
            puts("PASS AS3 reopened the saved translucent and gradient paths");
            step = 3;
        }
        else
        {
            puts("PASS AS3 rendered independent SVG alpha and a linear gradient");
        }
        click(25, 61);
        break;
    case 1:
        if (pixel(renderer, 85, 125) != 0x30445b)
        {
            return;
        }
        click(110, 125);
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
        click(25, 61);
        break;
    case 4:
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
