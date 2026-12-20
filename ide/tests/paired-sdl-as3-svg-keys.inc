/* Copyright (c) 2026 bhgv
 * EN: Drive AS3 key commands through pixels and verify the saved exposure.
 * RU: Выполнить команды ключей AS3 по пикселям и сверить сохранённую экспозицию.
 */


/* EN: Replay held-key insertion, blank replacement and reversible deletion.
 * RU: Проверить вставку удерживаемого ключа, очистку и обратимое удаление. */
static void advance_keys(SDL_Renderer *renderer)
{
    static SDL_Point buttons; /* Previous, next and key control coordinates. */
    static unsigned char previous[110 * 17 * 3]; /* Name before switching to Front. */
    static int saving; /* Use the normal Save As replay once the edit is visible. */
    unsigned char current[sizeof(previous)];
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    const int red = has_fill(renderer, 0xe04444);
    const int green = has_fill(renderer, 0x229955);
    const int blue = has_fill(renderer, 0x245ac4);
    if (!blue)
    {
        return;
    }
    switch (step)
    {
    case 0:
        if (!timeline_buttons(renderer, &buttons) || !red ||
            pixel(renderer, buttons.x + 70, buttons.y + 22) != 0x26374a ||
            !layercaption(renderer, buttons, previous))
        {
            return;
        }
        click(buttons.x + 145, buttons.y);
        break;
    case 1:
        if (!layercaption(renderer, buttons, current) || memcmp(current, previous, sizeof(current)) == 0)
        {
            return;
        }
        swatch_chord(buttons.x + 26, buttons.y, SDLK_LCTRL, SDL_SCANCODE_LCTRL, KMOD_LCTRL);
        break;
    case 2:
        if (pixel(renderer, buttons.x + 26, buttons.y) != 0x26374a)
        {
            return;
        }
        if (getenv("FVM_PAIRED_TEST_REOPEN_KEYS"))
        {
            if (red || green)
            {
                return;
            }
            puts("PASS AS3 reopened the saved blank exposure");
            click(967, 20);
            saving = 1;
            step = 3;
            break;
        }
        if (!green || pixel(renderer, buttons.x + 15, buttons.y + 22) != 0x324b61)
        {
            return;
        }
        click(buttons.x + 15, buttons.y + 22);
        break;
    case 3:
        if (!green || pixel(renderer, buttons.x + 125, buttons.y + 22) != 0x324b61)
        {
            return;
        }
        click(buttons.x + 70, buttons.y + 22);
        break;
    case 4:
        if (green || red || pixel(renderer, buttons.x + 125, buttons.y + 22) != 0x324b61)
        {
            return;
        }
        click(buttons.x + 125, buttons.y + 22);
        break;
    case 5:
        if (!green || pixel(renderer, buttons.x + 15, buttons.y + 22) != 0x324b61)
        {
            return;
        }
        layer_history(SDLK_z, SDL_SCANCODE_Z);
        break;
    case 6:
        if (green || red || pixel(renderer, buttons.x + 125, buttons.y + 22) != 0x324b61)
        {
            return;
        }
        layer_history(SDLK_y, SDL_SCANCODE_Y);
        break;
    case 7:
        if (!green || pixel(renderer, buttons.x + 15, buttons.y + 22) != 0x324b61)
        {
            return;
        }
        click(buttons.x + 70, buttons.y + 22);
        break;
    case 8:
        if (red || green || pixel(renderer, buttons.x + 125, buttons.y + 22) != 0x324b61)
        {
            return;
        }
        puts("PASS AS3 inserted, cleared, removed and restored a scene key");
        click(buttons.x, buttons.y);
        break;
    case 9:
        if (!green || !layercaption(renderer, buttons, previous))
        {
            return;
        }
        swatch_chord(buttons.x, buttons.y, SDLK_LSHIFT, SDL_SCANCODE_LSHIFT, KMOD_LSHIFT);
        break;
    case 10:
        if (!green || !layercaption(renderer, buttons, current) ||
            memcmp(current, previous, sizeof(current)) == 0)
        {
            return;
        }
        swatch_chord(buttons.x + 26, buttons.y, SDLK_LSHIFT, SDL_SCANCODE_LSHIFT, KMOD_LSHIFT);
        break;
    case 11:
        if (!green || !layercaption(renderer, buttons, current) ||
            memcmp(current, previous, sizeof(current)) != 0)
        {
            return;
        }
        swatch_chord(buttons.x, buttons.y, SDLK_LSHIFT, SDL_SCANCODE_LSHIFT, KMOD_LSHIFT);
        break;
    case 12:
        if (!green || !layercaption(renderer, buttons, current) ||
            memcmp(current, previous, sizeof(current)) == 0)
        {
            return;
        }
        swatch_chord(buttons.x + 26, buttons.y, SDLK_LSHIFT, SDL_SCANCODE_LSHIFT, KMOD_LSHIFT | KMOD_LCTRL);
        break;
    case 13:
        if (!green || pixel(renderer, buttons.x + 125, buttons.y + 22) != 0x324b61 ||
            !layercaption(renderer, buttons, current) || memcmp(current, previous, sizeof(current)) != 0)
        {
            return;
        }
        puts("PASS AS3 moved and duplicated a key while its frame label stayed at frame three");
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


/* EN: Post an edge or motion to cell 1..12 or the page arrows at offsets 16 and 17.
 * RU: Направить нажатие или движение на ячейку 1..12 либо на стрелки со смещениями 16 и 17. */
static void grid_pointer(Uint32 type, SDL_Point buttons, int frame)
{
    SDL_Event event = {0};
    const int x = buttons.x + (frame == 16 ? 316 : frame == 17 ? 344 : (frame - 1) * 20 + 10);
    const int y = buttons.y + 66;
    event.type = type;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = y;
    }
    else
    {
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = y;
    }
    post(&event);
}


/* EN: Replay a refused drop, Escape, a long move, history and a long Ctrl-copy.
 * RU: Проверить занятое назначение, Escape, дальний перенос, историю и Ctrl-копию. */
static void advance_key_drag(SDL_Renderer *renderer)
{
    static SDL_Point buttons; /* Previous, next and frame grid coordinates. */
    static unsigned char previous[110 * 17 * 3]; /* Back caption before selecting Front. */
    static int saving; /* Use the normal Save As replay once the edit is visible. */
    unsigned char current[sizeof(previous)];
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    const int red = has_fill(renderer, 0xe04444);
    const int green = has_fill(renderer, 0x229955);
    const int grid_y = buttons.y + 66;
    switch (step)
    {
    case 0:
        if (!timeline_buttons(renderer, &buttons) || !red || !layercaption(renderer, buttons, previous))
        {
            return;
        }
        click(buttons.x + 145, buttons.y);
        break;
    case 1:
        if (!layercaption(renderer, buttons, current) || memcmp(current, previous, sizeof(current)) == 0)
        {
            return;
        }
        if (getenv("FVM_PAIRED_TEST_REOPEN_KEY_DRAG"))
        {
            click(buttons.x + 50, grid_y);
            step = 22;
            break;
        }
        grid_pointer(SDL_MOUSEBUTTONDOWN, buttons, 3);
        grid_pointer(SDL_MOUSEMOTION, buttons, 1);
        break;
    case 2:
        if (!red || green || pixel(renderer, buttons.x + 10, grid_y) != 0x904d4d)
        {
            return;
        }
        grid_pointer(SDL_MOUSEMOTION, buttons, 6);
        break;
    case 3:
        if (!red || green || pixel(renderer, buttons.x + 110, grid_y) != 0x527b5f)
        {
            return;
        }
        chord(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, KMOD_NONE);
        grid_pointer(SDL_MOUSEBUTTONUP, buttons, 6);
        break;
    case 4:
        if (!red || green || pixel(renderer, buttons.x + 110, grid_y) != 0x26374a)
        {
            return;
        }
        puts("PASS AS3 key preview refused an occupied frame and cancelled with Escape");
        grid_pointer(SDL_MOUSEBUTTONDOWN, buttons, 3);
        grid_pointer(SDL_MOUSEMOTION, buttons, 6);
        grid_pointer(SDL_MOUSEBUTTONUP, buttons, 6);
        break;
    case 5:
        if (red || !green || pixel(renderer, buttons.x + 110, grid_y) != 0x366e74)
        {
            return;
        }
        click(buttons.x + 50, grid_y);
        break;
    case 6:
        if (!red || green || pixel(renderer, buttons.x + 50, grid_y) != 0x366e74)
        {
            return;
        }
        layer_history(SDLK_z, SDL_SCANCODE_Z);
        break;
    case 7:
        if (red || !green)
        {
            return;
        }
        layer_history(SDLK_y, SDL_SCANCODE_Y);
        break;
    case 8:
    {
        if (!red || green)
        {
            return;
        }
        SDL_Event control = {0};
        control.type = SDL_KEYDOWN;
        control.key.state = SDL_PRESSED;
        control.key.keysym.sym = SDLK_LCTRL;
        control.key.keysym.scancode = SDL_SCANCODE_LCTRL;
        control.key.keysym.mod = KMOD_LCTRL;
        post(&control);
        grid_pointer(SDL_MOUSEBUTTONDOWN, buttons, 6);
        grid_pointer(SDL_MOUSEMOTION, buttons, 2);
        grid_pointer(SDL_MOUSEBUTTONUP, buttons, 2);
        release_layer_ctrl();
        break;
    }
    case 9:
        if (red || !green || pixel(renderer, buttons.x + 30, grid_y) != 0x366e74)
        {
            return;
        }
        puts("PASS AS3 moved and copied the key by drag with Undo and Redo");
        click(buttons.x + 333, buttons.y + 22);
        break;
    case 10:
        if (pixel(renderer, buttons.x + 320, buttons.y + 22) != 0x527b5f)
        {
            return;
        }
        grid_pointer(SDL_MOUSEBUTTONDOWN, buttons, 1);
        grid_pointer(SDL_MOUSEMOTION, buttons, 17);
        grid_pointer(SDL_MOUSEMOTION, buttons, 17);
        break;
    case 11:
        /* EN/RU: Repeated motion on the arrow must not skip page two / не перескочить страницу. */
        if (pixel(renderer, buttons.x + 10, grid_y) != 0x26374a ||
            pixel(renderer, buttons.x + 110, grid_y) != 0x26374a)
        {
            return;
        }
        grid_pointer(SDL_MOUSEMOTION, buttons, 2);
        break;
    case 12:
        if (pixel(renderer, buttons.x + 30, grid_y) != 0x527b5f)
        {
            return;
        }
        grid_pointer(SDL_MOUSEBUTTONUP, buttons, 2);
        break;
    case 13:
        if (!red || green || pixel(renderer, buttons.x + 30, grid_y) != 0x366e74)
        {
            return;
        }
        grid_pointer(SDL_MOUSEBUTTONDOWN, buttons, 2);
        grid_pointer(SDL_MOUSEMOTION, buttons, 16);
        break;
    case 14:
        if (pixel(renderer, buttons.x + 10, grid_y) != 0x496a78 ||
            pixel(renderer, buttons.x + 110, grid_y) != 0x496a78)
        {
            return;
        }
        grid_pointer(SDL_MOUSEMOTION, buttons, 6);
        break;
    case 15:
        if (pixel(renderer, buttons.x + 110, grid_y) != 0x904d4d)
        {
            return;
        }
        grid_pointer(SDL_MOUSEMOTION, buttons, 8);
        grid_pointer(SDL_MOUSEBUTTONUP, buttons, 8);
        break;
    case 16:
        if (!red || green || pixel(renderer, buttons.x + 150, grid_y) != 0x366e74)
        {
            return;
        }
        puts("PASS AS3 copied frame one across pages and moved the copy back");
        click(buttons.x + 344, buttons.y + 44);
        break;
    case 17:
        if (pixel(renderer, buttons.x + 30, grid_y) != 0x366e74 ||
            pixel(renderer, buttons.x + 344, buttons.y + 44) != 0x26374a)
        {
            return;
        }
        click(buttons.x + 316, buttons.y + 44);
        break;
    case 18:
        if (pixel(renderer, buttons.x + 10, grid_y) != 0x366e74)
        {
            return;
        }
        puts("PASS AS3 last and first frame buttons");
        click(967, 20);
        saving = 1;
        step = 0;
        break;
    case 23:
        if (red || !green || pixel(renderer, buttons.x + 150, grid_y) != 0x496a78)
        {
            return;
        }
        puts("PASS AS3 reopened the dragged key exposures");
        click(967, 20);
        saving = 1;
        step = 3;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
