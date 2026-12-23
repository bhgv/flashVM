/* Copyright (c) 2026 bhgv
 * EN: Drive scrolled Watch cards and typed dictionary entries through native SDL events.
 * RU: Проверить прокрученные карточки Watch и типизированные записи словаря через события SDL.
 */


/* EN: Fingerprint the visible rows independently of the card title and pager.
 * RU: Снять отпечаток видимых строк отдельно от заголовка и кнопок страниц. */
static unsigned watch_array_stamp(SDL_Renderer *renderer)
{
    const SDL_Rect region = {696, 253, 135, 62};
    unsigned char data[135 * 62 * 3];
    unsigned stamp = 0;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, data, 135 * 3) != 0)
    {
        return 0;
    }
    for (size_t i = 0; i < sizeof(data); ++i)
    {
        stamp = stamp * 31 + data[i];
    }
    return stamp;
}


/* EN: Paste once and wait for the formula card to resolve its paged operands.
 * RU: Вставить один раз и дождаться операндов карточки из страниц. */
static int check_formula_before(SDL_Renderer *renderer, int *submitted)
{
    if (!*submitted)
    {
        *submitted = 1;
        SDL_SetClipboardText("samples[2].count + samples[47]");
        chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        return 0;
    }
    if (pixel(renderer, 702, 369) != 0x315773)
    {
        return 0;
    }
    if (!copied_watch("[= samples[2].count + samples[47]]\n= 1089"))
    {
        copy_watch_graph();
        return 0;
    }
    return 1;
}


/* EN: Wait for the new and previous results and check the visible changed-value highlight.
 * RU: Дождаться двух результатов и проверить подсветку изменившегося значения. */
static int check_formula_after(SDL_Renderer *renderer)
{
    if (!copied_watch("[= samples[2].count + samples[47]]\n= 1120\nPrevious 1089"))
    {
        copy_watch_graph();
        return 0;
    }
    return pixel(renderer, 693, 435) == 0xffe7d2;
}


/* EN: Copy the prior formula result from the actual card menu, then remove the expression.
 * RU: Скопировать прежний результат из меню карточки и убрать выражение. */
static const char *advance_formula_menu(SDL_Renderer *renderer, int phase)
{
    switch (phase)
    {
    case 48:
        if (pixel(renderer, 721, 374) == 0x293d53)
        {
            SDL_SetClipboardText("");
            click(750, 405);
            return "copy the previous expression result";
        }
        break;
    case 49:
        if (copied_scalar("1089"))
        {
            context_click(720, 373);
            return "reopen the expression menu";
        }
        break;
    case 50:
        if (pixel(renderer, 721, 374) == 0x293d53)
        {
            click(750, 425);
            copy_watch_graph();
            return "remove the expression card";
        }
        break;
    case 51:
        if (copied_watch("[samples[2]]") && !copied_watch("[= samples[2].count + samples[47]]"))
        {
            puts("PASS AS3 Watch displayed a paged expression, highlighted its changed result and copied the previous result");
            context_click(514, 273);
            return "open the menu to pin the nested field";
        }
        break;
    }
    return NULL;
}


/* EN: Find a copied row and the extent of the first card before computing an SDL hit.
 * RU: Найти скопированную строку и высоту первой карточки для координат SDL. */
static int first_card_row(const char *field, int *length)
{
    char *text = SDL_GetClipboardText();
    const char *card = text ? strstr(text, "\n[samples[2]]\n") : NULL;
    const char *end = card ? strstr(card, "\n[samples]\n") : NULL;
    const char *row = card ? strstr(card + 1, field) : NULL;
    int position = -1;
    *length = 0;
    if (card && end && row && row < end)
    {
        position = 0;
        for (const char *cursor = strchr(card + 1, '\n'); cursor < end; ++cursor)
        {
            if (*cursor == '\n')
            {
                *length += 1;
                if (cursor < row)
                {
                    position += 1;
                }
            }
        }
    }
    SDL_free(text);
    return position;
}


/* EN: Click a named row, paging the first card as necessary. The caller waits for a new frame.
 * RU: Щёлкнуть по именованной строке, при необходимости перелистнув карточку и дождавшись кадра. */
static int select_first_card_row(const char *field, int *first)
{
    int length;
    int row = first_card_row(field, &length);
    if (row < 0)
    {
        return 0;
    }
    if (row >= *first + 5)
    {
        *first = *first + 4 < length - 5 ? *first + 4 : length - 5;
        click(640, 331);
        copy_watch_graph();
        return 0;
    }
    if (row < *first)
    {
        *first = *first > 4 ? *first - 4 : 0;
        click(502, 331);
        copy_watch_graph();
        return 0;
    }
    click(520, 257 + (row - *first) * 15);
    copy_watch_graph();
    return 1;
}


/* EN: Advance the container checks only after the preceding raster or clipboard receipt.
 * RU: Продолжить проверку контейнеров после подтверждения растером или буфером обмена. */
static const char *advance_watch_containers(SDL_Renderer *renderer, int phase, unsigned stop)
{
    static unsigned array_stamp;  /* EN/RU: Scrolled card raster / растр прокрученной карточки. */
    static unsigned before_step;  /* EN/RU: Stop before the container assignment / остановка до записи контейнера. */
    static int first_card_top;    /* EN/RU: First visible row in the dictionary card / первая видимая строка карточки. */
    const char *next = NULL;
    switch (phase)
    {
    case 35:
        if (!copied_watch("[3] = 1003"))
        {
            return NULL;
        }
        array_stamp = watch_array_stamp(renderer);
        click(843, 331);
        next = "scroll the array card past its initial rows";
        break;
    case 36:
        if (watch_array_stamp(renderer) == array_stamp)
        {
            return NULL;
        }
        array_stamp = watch_array_stamp(renderer);
        before_step = stop;
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_SHIFT);
        next = "step with the array card scrolled and a Dictionary about to be populated";
        break;
    case 37:
        if (!stop || before_step == stop || watch_array_stamp(renderer) != array_stamp)
        {
            return NULL;
        }
        puts("PASS AS3 Watch kept the scrolled card viewport after Step Over");
        copy_watch_graph();
        next = "locate the Dictionary field in the still-open object card";
        break;
    case 38:
        if (!select_first_card_row("\ndictionary #", &first_card_top))
        {
            return NULL;
        }
        next = "expand the Dictionary field";
        break;
    case 39:
        if (!copied_watch("[\"1\"] #") || !copied_watch("[Object #") ||
            !select_first_card_row("\n[1] #", &first_card_top))
        {
            return NULL;
        }
        next = "open the numeric pair with a positional array value";
        break;
    case 40:
        if (!copied_watch("key = 1") || !select_first_card_row("\nvalue #", &first_card_top))
        {
            return NULL;
        }
        next = "expand the positional tuple nested in the dictionary";
        break;
    case 41:
        if (!copied_watch("[1] = 17"))
        {
            return NULL;
        }
        puts("PASS AS3 Watch expanded typed Dictionary keys and their copied values");
        puts("PASS AS3 Watch expanded the positional tuple nested in a Dictionary");
        before_step = stop;
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_SHIFT);
        next = "step over delete state.count";
        break;
    case 42:
        if (!stop || before_step == stop)
        {
            return NULL;
        }
        copy_watch_graph();
        next = "read the removed field in the refreshed card";
        break;
    case 43:
        if (!copied_watch("[removed] count = 0x49"))
        {
            return NULL;
        }
        if (pixel(renderer, 490, 320) != 0xffe7d2)
        {
            click(640, 331);
            return NULL;
        }
        context_click(514, 317);
        next = "open the removed row's context menu";
        break;
    case 44:
        if (pixel(renderer, 515, 318) != 0x293d53)
        {
            return NULL;
        }
        SDL_SetClipboardText("");
        click(548, 326);
        next = "copy the removed field's formatted previous value";
        break;
    case 45:
        if (!copied_scalar("0x49"))
        {
            return NULL;
        }
        puts("PASS AS3 Watch marked a deleted field and copied its previous value");
        before_step = stop;
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_SHIFT);
        next = "step again with the field already deleted";
        break;
    case 46:
        if (!stop || before_step == stop)
        {
            return NULL;
        }
        copy_watch_graph();
        next = "read the card after the next step";
        break;
    case 47:
        if (!copied_watch("[samples[2]]") || copied_watch("[removed] count"))
        {
            return NULL;
        }
        puts("PASS AS3 Watch cleared the removed row at the following stop");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
        next = "continue the movie after stepping";
        break;
    }
    return next;
}
