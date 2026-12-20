/* Copyright (c) 2026 bhgv
 * EN: Edit flat SVG layer visibility, exercise history and reopen the saved scene.
 * RU: Изменить видимость слоёв SVG, проверить историю и открыть сохранённую сцену.
 */


/* EN: Capture the layer name beside the frame readout to wait for selection acknowledgement.
 * RU: Снять имя слоя рядом с номером кадра, чтобы дождаться подтверждения выбора. */
static int layercaption(SDL_Renderer *renderer, SDL_Point buttons, unsigned char *pixels)
{
    const SDL_Rect region = {buttons.x + 249, buttons.y - 2, 110, 17};
    return SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 330) == 0;
}


/* EN: Release Ctrl as a hardware modifier before the next simulated pointer click.
 * RU: Отпустить Ctrl как аппаратный модификатор до следующего нажатия указателем. */
static void release_layer_ctrl(void)
{
    SDL_Event release = {0};
    release.type = SDL_KEYUP;
    release.key.state = SDL_RELEASED;
    release.key.keysym.sym = SDLK_LCTRL;
    release.key.keysym.scancode = SDL_SCANCODE_LCTRL;
    release.key.keysym.mod = KMOD_NONE;
    post(&release);
}


/* EN: Send history input followed by the physical modifier release.
 * RU: Передать сочетание истории и физическое отпускание модификатора. */
static void layer_history(SDL_Keycode code, SDL_Scancode scan)
{
    chord(code, scan, KMOD_LCTRL);
    release_layer_ctrl();
}


/* EN: Hide the front layer, verify Undo/Redo, then show the initially hidden layer.
 * RU: Скрыть передний слой, проверить Undo и Redo, затем показать скрытый при открытии слой. */
static void advance_layers(SDL_Renderer *renderer)
{
    static SDL_Point buttons; /* Previous, next and layer control coordinates. */
    static unsigned char previous[110 * 17 * 3]; /* Name before switching the selected layer. */
    static int saving; /* Use the normal Save As replay once the edit is visible. */
    unsigned char current[sizeof(previous)];
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
    const int front = has_fill(renderer, 0xe04444);
    const int hidden = has_fill(renderer, 0x9933bb);
    switch (step)
    {
    case 0:
        if (!timeline_buttons(renderer, &buttons))
        {
            return;
        }
        if (getenv("FVM_PAIRED_TEST_REOPEN_LAYERS"))
        {
            if (front || !hidden || !has_fill(renderer, 0x245ac4))
            {
                return;
            }
            puts("PASS AS3 reopened the saved layer visibility");
            click(967, 20);
            saving = 1;
            step = 3;
            break;
        }
        if (!front || hidden || !layercaption(renderer, buttons, previous))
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
        click(buttons.x + 195, buttons.y);
        break;
    case 2:
        if (front || hidden || !has_fill(renderer, 0x245ac4))
        {
            return;
        }
        layer_history(SDLK_z, SDL_SCANCODE_Z);
        break;
    case 3:
        if (!front || hidden)
        {
            return;
        }
        layer_history(SDLK_y, SDL_SCANCODE_Y);
        break;
    case 4:
        if (front || hidden || !layercaption(renderer, buttons, previous))
        {
            return;
        }
        click(buttons.x + 145, buttons.y);
        break;
    case 5:
        if (!layercaption(renderer, buttons, current) || memcmp(current, previous, sizeof(current)) == 0)
        {
            return;
        }
        click(buttons.x + 195, buttons.y);
        break;
    case 6:
        if (front || !hidden || !has_fill(renderer, 0x245ac4))
        {
            return;
        }
        puts("PASS AS3 toggled layer visibility and verified Undo and Redo");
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
