/* Copyright (c) 2026 bhgv
 * EN: Submit exact path paint, reject an invalid edit and check history.
 * RU: Ввести точное оформление, отклонить неверную правку и проверить историю.
 */


/* EN: Capture the prompt note independently of selection highlights in its field.
 * RU: Снять строку подсказки независимо от выделения в поле ввода. */
static int appearance_note(SDL_Renderer *renderer, unsigned char *pixels)
{
    const SDL_Rect region = {263, 214, 200, 21};
    return SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 600) == 0;
}


/* EN: Replace the exact paint fields with two SDL text packets and confirm.
 * RU: Заменить точные поля оформления двумя событиями SDL и подтвердить. */
static void submit_appearance(void)
{
    click(310, 194);
    select_all();
    type_text("#123456,#aabbcc,17,75,25,");
    type_text("#89abcd");
    click(285, 266);
}


/* EN: Drive the stock prompt and test a rejected edit before retrying and saving.
 * RU: Проверить штатный диалог, ошибочный ввод, повтор и сохранение. */
static void advance_appearance(SDL_Renderer *renderer)
{
    static int tools_x, tools_y; /* Coordinates of the right-hand figure gutter. */
    static SDL_Point shape; /* Interior of the original painted figure. */
    static SDL_Point swatch; /* First color cell in the stock ink palette. */
    static unsigned char first_note[200 * 21 * 3]; /* Hint before the rejected edit. */
    static int saving; /* Ordinary Save As replay is active. */
    unsigned char note[sizeof(first_note)];
    unsigned int modal = pixel(renderer, 660, 283);
    if (saving)
    {
        advance_paint(renderer);
        return;
    }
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
        click(swatch.x, swatch.y + 39);
        break;
    case 3:
        if (modal != 0x293d53 || !appearance_note(renderer, first_note))
        {
            return;
        }
        submit_path("#123456,-,17,75,25,-", 1);
        break;
    case 4:
        if (modal != 0x293d53 || !appearance_note(renderer, note) ||
            memcmp(first_note, note, sizeof(first_note)) == 0)
        {
            return;
        }
        puts("PASS AS3 refused inconsistent exact paint and kept the prompt open");
        submit_appearance();
        break;
    case 5:
        if (modal == 0x293d53 || transparent_paint(renderer, 50, 50, NULL))
        {
            return;
        }
        chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
        break;
    case 6:
        if (!transparent_paint(renderer, 50, 50, NULL))
        {
            return;
        }
        chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
        break;
    case 7:
        if (transparent_paint(renderer, 50, 50, NULL))
        {
            return;
        }
        puts("PASS AS3 applied all exact paint fields as one undoable edit");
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
