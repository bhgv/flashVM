/* Copyright (c) 2026 bhgv
 * EN: Edit flat SVG layer order, insertion and lock through the AS3 desktop.
 * RU: Менять порядок, вставку и блокировку слоёв SVG через рабочий стол AS3.
 */


/* EN: Move a foreground layer across its backdrop, then add and lock a new layer.
 * RU: Переставить передний слой относительно фона, затем добавить и заблокировать слой. */
static void advance_layerstructure(SDL_Renderer *renderer)
{
    static SDL_Point buttons; /* Previous, next and layer control coordinates. */
    static unsigned char previous[110 * 17 * 3]; /* Name before changing the selected layer. */
    static int saving; /* Use the normal Save As replay once the edit is visible. */
    unsigned char current[sizeof(previous)];
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    const int front = has_fill(renderer, 0xe04444);
    const int back = has_fill(renderer, 0x245ac4);
    if (!back)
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
        if (getenv("FVM_PAIRED_TEST_REOPEN_STRUCTURE"))
        {
            if (front)
            {
                return;
            }
            puts("PASS AS3 reopened the reordered scene");
            click(25, 61);
            saving = 1;
            step = 3;
            break;
        }
        if (!front || !layercaption(renderer, buttons, previous))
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
        click(buttons.x + 319, buttons.y + 22);
        break;
    case 2:
        if (front)
        {
            return;
        }
        click(buttons.x + 285, buttons.y + 22);
        break;
    case 3:
        if (!front)
        {
            return;
        }
        layer_history(SDLK_z, SDL_SCANCODE_Z);
        break;
    case 4:
        if (front)
        {
            return;
        }
        layer_history(SDLK_y, SDL_SCANCODE_Y);
        break;
    case 5:
        if (!front)
        {
            return;
        }
        click(buttons.x + 319, buttons.y + 22);
        break;
    case 6:
        if (front || !layercaption(renderer, buttons, previous))
        {
            return;
        }
        click(buttons.x + 232, buttons.y + 22);
        break;
    case 7:
        if (!layercaption(renderer, buttons, current) || memcmp(current, previous, sizeof(current)) == 0)
        {
            return;
        }
        click(buttons.x + 177, buttons.y + 22);
        break;
    case 8:
        if (front || pixel(renderer, buttons.x + 70, buttons.y + 22) != 0x26374a)
        {
            return;
        }
        puts("PASS AS3 reordered, inserted and locked layers with history");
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
