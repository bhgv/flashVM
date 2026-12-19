/* Copyright (c) 2026 bhgv
 * EN: Drive and verify a local background drag through a real AS3 desktop.
 * RU: Выполнить и проверить локальный жест над фоном рабочего стола AS3.
 */


/* EN: Move the background while keeping the left button held for a pixel observation.
 * RU: Сдвинуть фон и оставить левую кнопку нажатой для проверки пикселей. */
static void table_motion(int x, int y, int end_x, int end_y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = end_x;
    event.motion.y = end_y;
    post(&event);
}


/* EN: End a held drag after observing its separate preview.
 * RU: Завершить удерживаемый жест после проверки отдельного предпросмотра. */
static void release_table(int x, int y)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = x;
    event.button.y = y;
    post(&event);
}


/* EN: Assert local background motion, Escape rollback and committed motion in both directions.
 * RU: Проверить локальный сдвиг фона, отмену Escape и подтверждённое движение в обе стороны. */
static int table_roundtrip(SDL_Renderer *renderer, int title_x, int title_y)
{
    enum { X = 906, Y = 552, DX = -48, DY = -64 };
    static int phase; /* Number of observed camera transitions. */
    static int menu_requested; /* One menu press per receipt. */
    const unsigned int title_color = 0x4b657d;
    const unsigned int menu_color = pixel(renderer, 225, 58);
    switch (phase)
    {
    case 0:
        if (pixel(renderer, X, Y) != 0x192331 || pixel(renderer, title_x, title_y) != title_color)
        {
            return 0;
        }
        table_motion(X, Y, X + DX, Y + DY);
        break;
    case 1:
    case 3:
        if (pixel(renderer, title_x + DX, title_y + DY) != title_color ||
            pixel(renderer, title_x, title_y) == title_color || pixel(renderer, 79, 525) != 0x405368)
        {
            return 0;
        }
        if (phase == 1)
        {
            chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        }
        else
        {
            release_table(X + DX, Y + DY);
        }
        break;
    case 2:
        if (pixel(renderer, title_x, title_y) != title_color)
        {
            return 0;
        }
        release_table(X + DX, Y + DY);
        table_motion(X, Y, X + DX, Y + DY);
        break;
    case 4:
        if (!menu_requested)
        {
            click(25, 61);
            menu_requested = 1;
            return 0;
        }
        if (menu_color != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b)
        {
            return 0;
        }
        click(25, 61);
        menu_requested = 0;
        break;
    case 5:
        if (menu_color == 0x293d53 || pixel(renderer, X + DX, Y + DY) != 0x192331 ||
            pixel(renderer, title_x + DX, title_y + DY) != title_color)
        {
            return 0;
        }
        drag(X + DX, Y + DY, -DX, -DY);
        break;
    case 6:
        if (!menu_requested)
        {
            click(25, 61);
            menu_requested = 1;
            return 0;
        }
        if (menu_color != 0x293d53 || pixel(renderer, 85, 61) != 0x30445b)
        {
            return 0;
        }
        click(25, 61);
        break;
    default:
        if (menu_color == 0x293d53 || pixel(renderer, title_x, title_y) != title_color)
        {
            return 0;
        }
        puts("PASS AS3 previewed, cancelled and committed a drag of the empty table");
        return 1;
    }
    ++phase;
    return 0;
}
