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


/* EN: Find enough pixels tinted with the given adjacent-frame color.
 * RU: Найти достаточное число пикселей с заданным оттенком соседнего кадра. */
static int onion_visible(SDL_Renderer *renderer, int red, int green, int blue)
{
    enum { Width = 840, Height = 470 };
    const SDL_Rect region = {81, 65, Width, Height};
    static unsigned char pixels[Height * Width * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Width * 3) != 0)
    {
        return 0;
    }
    int matches = 0;
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        unsigned int rgb = ((unsigned int)pixels[byte] << 16) |
            ((unsigned int)pixels[byte + 1] << 8) | pixels[byte + 2];
        if (swatch_rgb(rgb, red, green, blue))
        {
            ++matches;
        }
        if (matches >= 120)
        {
            return 1;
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
        click(buttons.x + 98, buttons.y);
        break;
    case 2:
        if (!onion_visible(renderer, 196, 226, 234) || !has_fill(renderer, 0xe04444) ||
            pixel(renderer, buttons.x + 98, buttons.y) != 0x366e74)
        {
            return;
        }
        click(buttons.x + 98, buttons.y);
        break;
    case 3:
        if (onion_visible(renderer, 196, 226, 234) || pixel(renderer, buttons.x + 98, buttons.y) != 0x324b61)
        {
            return;
        }
        click(buttons.x + 26, buttons.y);
        break;
    case 4:
        if (!has_fill(renderer, 0x229955) || !has_fill(renderer, 0x245ac4) ||
            has_fill(renderer, 0xe04444) || has_fill(renderer, 0x9933bb))
        {
            return;
        }
        click(buttons.x + 98, buttons.y);
        break;
    case 5:
        if (!onion_visible(renderer, 228, 213, 238) || !has_fill(renderer, 0x229955))
        {
            return;
        }
        click(buttons.x + 98, buttons.y);
        break;
    case 6:
        if (onion_visible(renderer, 228, 213, 238) ||
            pixel(renderer, buttons.x + 98, buttons.y) != 0x324b61)
        {
            return;
        }
        puts("PASS AS3 showed and removed the adjacent key overlays");
        swatch_chord(buttons.x, buttons.y, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 7:
        if (pixel(renderer, buttons.x, buttons.y) != 0x26374a || !has_fill(renderer, 0xe04444))
        {
            return;
        }
        swatch_chord(buttons.x + 26, buttons.y, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 8:
        if (pixel(renderer, buttons.x + 26, buttons.y) != 0x26374a || !has_fill(renderer, 0x229955))
        {
            return;
        }
        swatch_chord(buttons.x, buttons.y, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 9:
        if (!has_fill(renderer, 0xe04444) || !has_fill(renderer, 0x245ac4) ||
            has_fill(renderer, 0x229955) || has_fill(renderer, 0x9933bb))
        {
            return;
        }
        puts("PASS AS3 scrubbed held SVG exposures across two visible layers and a hidden layer");
        click(buttons.x + 52, buttons.y);
        break;
    case 10:
        if (!has_fill(renderer, 0x229955) ||
            pixel(renderer, buttons.x + 26, buttons.y) != 0x26374a)
        {
            return;
        }
        puts("PASS AS3 played the held SVG exposures and stopped at the last frame");
        click(buttons.x + 52, buttons.y);
        break;
    case 11:
        if (!has_fill(renderer, 0xe04444) ||
            pixel(renderer, buttons.x + 52, buttons.y) != 0x366e74)
        {
            return;
        }
        click(buttons.x + 52, buttons.y);
        break;
    case 12:
        if (!has_fill(renderer, 0xe04444) ||
            pixel(renderer, buttons.x + 52, buttons.y) != 0x324b61)
        {
            return;
        }
        puts("PASS AS3 restarted and paused the held SVG exposures");
        click(25, 61);
        break;
    case 13:
        if (pixel(renderer, 85, 125) != 0x30445b)
        {
            return;
        }
        click(110, 125);
        break;
    case 14:
        if (pixel(renderer, 660, 283) != 0x293d53)
        {
            return;
        }
        submit_path("/Сцена.svg", 1);
        break;
    case 15:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Сцена.svg", F_OK) != 0)
        {
            return;
        }
        click(25, 61);
        break;
    case 16:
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


/* EN: Refuse an occupied path, retry with a new SWF destination and quit.
 * RU: Отклонить занятый путь, повторить экспорт в новый SWF и выйти. */
static void advance_scene_export(SDL_Renderer *renderer)
{
    static unsigned char hint[200 * 21 * 3]; /* Prompt text before refusing an overwrite. */
    static int quitting; /* Await ordinary quit after observing the file. */
    if (quitting)
    {
        advance_paint(renderer);
        return;
    }
    switch (step)
    {
    case 6:
        if (pixel(renderer, 660, 283) != 0x293d53 || !appearance_note(renderer, hint))
        {
            return;
        }
        submit_path("/Taken.swf", 1);
        break;
    case 7:
    {
        unsigned char note[sizeof(hint)];
        if (pixel(renderer, 660, 283) != 0x293d53 || !appearance_note(renderer, note) ||
            memcmp(hint, note, sizeof(note)) == 0)
        {
            return;
        }
        submit_path("/Экспорт.swf", 1);
        break;
    }
    case 8:
        if (pixel(renderer, 660, 283) == 0x293d53 || access("Экспорт.swf", F_OK) != 0)
        {
            return;
        }
        puts("PASS AS3 exported a new SWF after refusing to overwrite the previous file");
        click(25, 61);
        quitting = 1;
        step = 3;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Scrub an independently timed vector clip through a one-frame parent symbol.
 * RU: Перелистать независимый векторный клип внутри однокадрового родителя. */
static void advance_nested(SDL_Renderer *renderer)
{
    static SDL_Point buttons; /* Previous, next and playback cells. */
    static int exporting; /* Export owns the replay from the destination prompt. */
    static int saving; /* Use ordinary Save As after the clip replay. */
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    if (exporting)
    {
        advance_scene_export(renderer);
        return;
    }
    const int red = has_fill(renderer, 0xe04444);
    const int green = has_fill(renderer, 0x229955);
    if (!has_fill(renderer, 0x245ac4))
    {
        return;
    }
    switch (step)
    {
    case 0:
        if (!timeline_buttons(renderer, &buttons) || !red || green)
        {
            return;
        }
        click(buttons.x + 26, buttons.y);
        break;
    case 1:
        if (red || !green)
        {
            return;
        }
        click(buttons.x + 26, buttons.y);
        break;
    case 2:
        if (red || green)
        {
            return;
        }
        click(buttons.x + 26, buttons.y);
        break;
    case 3:
        if (!red || green || pixel(renderer, buttons.x + 26, buttons.y) != 0x26374a)
        {
            return;
        }
        puts("PASS AS3 scrubbed red, shared green, blank and looped frames of a nested MovieClip");
        click(buttons.x + 52, buttons.y);
        break;
    case 4:
        if (red || !green || pixel(renderer, buttons.x + 52, buttons.y) != 0x366e74)
        {
            return;
        }
        break;
    case 5:
        if (!red || green || pixel(renderer, buttons.x + 26, buttons.y) != 0x26374a ||
            pixel(renderer, buttons.x + 52, buttons.y) != 0x324b61)
        {
            return;
        }
        puts("PASS AS3 playback used the nested MovieClip clock");
        if (getenv("FVM_PAIRED_TEST_SCENE_EXPORT"))
        {
            click(buttons.x + 212, buttons.y + 44);
            exporting = 1;
        }
        else
        {
            click(25, 61);
            saving = 1;
            step = 0;
        }
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Find a horizontal center from all exact fill pixels in the viewport.
 * RU: Найти горизонтальный центр по пикселям точной заливки в области просмотра. */
static int tween_center(SDL_Renderer *renderer, unsigned int color)
{
    enum { Width = 830, Height = 470, Stride = Width * 3 };
    const SDL_Rect region = {81, 85, Width, Height};
    static unsigned char pixels[Height * Stride];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, Stride) != 0)
    {
        return 0;
    }
    unsigned int count = 0, sum = 0;
    for (int y = 0; y < Height; ++y)
    {
        for (int x = 0; x < Width; ++x)
        {
            const unsigned char *p = pixels + y * Stride + x * 3;
            const unsigned int rgb = ((unsigned int)p[0] << 16) | ((unsigned int)p[1] << 8) | p[2];
            if (rgb == color)
            {
                ++count;
                sum += x;
            }
        }
    }
    return count < 120 ? 0 : region.x + (int)(sum / count);
}


/* EN: Sample both authored spans and compare their exact midpoint to the rendered endpoints.
 * RU: Вычислить оба интервала и сверить середины с отрисованными концами. */
static void advance_tweens(SDL_Renderer *renderer)
{
    static SDL_Point buttons; /* Previous and next frame controls. */
    static int start[2], midpoint[2]; /* Independent motion and contour centers. */
    static int saving; /* Use the ordinary Save As replay. */
    static int exporting; /* Export owns the replay from its destination prompt. */
    if (exporting)
    {
        advance_scene_export(renderer);
        return;
    }
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    const int motion = tween_center(renderer, 0x229955);
    const int shape = tween_center(renderer, 0xe04444);
    if (!motion || !shape)
    {
        return;
    }
    switch (step)
    {
    case 0:
        if (!timeline_buttons(renderer, &buttons))
        {
            return;
        }
        start[0] = motion;
        start[1] = shape;
        click(buttons.x + 26, buttons.y);
        break;
    case 1:
        if (motion < start[0] + 30 || shape < start[1] + 30)
        {
            return;
        }
        midpoint[0] = motion;
        midpoint[1] = shape;
        click(buttons.x + 26, buttons.y);
        break;
    case 2:
        if (motion < midpoint[0] + 30 || shape < midpoint[1] + 30 ||
            abs(start[0] + motion - 2 * midpoint[0]) > 4 ||
            abs(start[1] + shape - 2 * midpoint[1]) > 4)
        {
            return;
        }
        puts("PASS AS3 rendered the motion and shape tween midpoints");
        if (getenv("FVM_PAIRED_TEST_SCENE_EXPORT"))
        {
            click(buttons.x + 212, buttons.y + 44);
            exporting = 1;
            step = 5;
        }
        else
        {
            click(25, 61);
            saving = 1;
            step = 0;
        }
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}


/* EN: Launch the linked mixed artwork in Test SWF, retire it, then export.
 * RU: Запустить смешанное оформление в Test SWF, закрыть просмотр и экспортировать. */
static void advance_mixed(SDL_Renderer *renderer)
{
    static int exporting; /* Export owns all prompt and quit states. */
    if (exporting)
    {
        advance_scene_export(renderer);
        return;
    }
    const int bitmap = has_fill(renderer, 0x0d92da);
    const int vector = has_fill(renderer, 0xe04444);
    const int as3 = getenv("FVM_PAIRED_TEST_OBJECT_AS3") != NULL;
    switch (step)
    {
    case 0:
        if (!vector || bitmap || pixel(renderer, 442, 120) != 0x324b61)
        {
            return;
        }
        click(410, as3 ? 142 : 120);
        break;
    case 1:
        if (!bitmap || !vector || (as3 && !has_fill(renderer, 0x35cc46)))
        {
            return;
        }
        puts(as3 ? "PASS Test AS3 rendered the placed MovieClip script" :
                   "PASS AS3 played the linked bitmap and vector group in Test SWF");
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        break;
    case 2:
        if (bitmap || !vector || pixel(renderer, 442, 120) != 0x324b61)
        {
            return;
        }
        click(313, 120);
        exporting = 1;
        step = 5;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
