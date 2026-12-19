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
            click(25, 61);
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
