/* Copyright (c) 2026 bhgv
 * EN: Drive and verify native clipboard and search against live AS3 documents.
 * RU: Проверять системный буфер обмена и поиск с открытыми документами AS3.
 */


/* EN: Compare the clipboard on the SDL owner, then release the returned text.
 * RU: Сверить содержимое буфера у владельца SDL и освободить полученный текст. */
static int clipboard_matches(const char *expected)
{
    char *text = SDL_GetClipboardText();
    int matches = text && strcmp(text, expected) == 0;
    SDL_free(text);
    return matches;
}


/* EN: Seed clipboard text as another client would. Abort on a broken fixture.
 * RU: Поместить текст в буфер как внешний клиент. Остановить тест при ошибке SDL. */
static void clipboard_seed(const char *text)
{
    if (SDL_SetClipboardText(text) != 0)
    {
        fprintf(stderr, "AS3 SDL clipboard fixture: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Send provisional IME text, or send an empty reading to cancel it.
 * RU: Отправить предварительный текст IME либо пустую строку для отмены. */
static void compose(const char *text)
{
    SDL_Event event = {0};
    event.type = SDL_TEXTEDITING;
    if (strlen(text) >= sizeof(event.edit.text))
    {
        fputs("AS3 desktop IME fixture exceeds one SDL text event\n", stderr);
        exit(2);
    }
    snprintf(event.edit.text, sizeof(event.edit.text), "%s", text);
    post(&event);
}


/* EN: Cancel an IME reading without changing the source, then commit a composed line.
 * Return one only after cancellation has been checked against the original exact text.
 * RU: Отменить предварительный ввод без изменений исходника и подтвердить новую строку.
 * Вернуть единицу после сверки исходного текста при отмене. */
static int edit_composition(int x, int y)
{
    static int phase; /* Native IME replay state. */
    if (phase == 0)
    {
        clipboard_seed("outside before composition");
        click(x + 24, y + 23);
        select_all();
        compose("仮入力");
        compose("");
        phase = 1;
        return 0;
    }
    if (phase == 1)
    {
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        phase = 2;
        return 0;
    }
    if (!clipboard_matches("trace(\"Second\");\n"))
    {
        return 0;
    }
    compose("未確定");
    type_text("trace(\"Второй\");\n");
    puts("PASS AS3 cancelled an IME reading and committed only the final text");
    return 1;
}


/* EN: Sample the dialog heading to distinguish the two replacement prompts.
 * RU: Снять пиксели заголовка диалога, чтобы различить два запроса при замене. */
static unsigned int search_caption(SDL_Renderer *renderer)
{
    const SDL_Rect region = {262, 154, 200, 21};
    unsigned char pixels[200 * 21 * 3];
    unsigned int hash = 2166136261U;
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 200 * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); ++byte)
    {
        hash = (hash ^ pixels[byte]) * 16777619U;
    }
    return hash;
}


/* EN: Advance the clipboard scenario and return a ready title point for the next desktop gesture.
 * RU: Продвинуть сценарий буфера обмена и вернуть точку заголовка для следующего жеста. */
static int check_clipboard(SDL_Renderer *renderer, unsigned int modal, int *held_x, int *held_y)
{
    static int clip_step; /* Last admitted exchange. */
    const char *expected_clipboard = "trace(\"Я 🚀\");\n";

    if (clip_step == 0)
    {
        if (modal == 0x293d53 || !title(renderer, 0x4b657d, held_x, held_y) ||
            !source_visible(renderer, *held_x, *held_y))
        {
            return 0;
        }
        puts("PASS AS3 received and painted source text through the workspace channel");
        puts("PASS AS3 Open displayed the requested workspace document");
        clipboard_seed("trace(\"Я 🚀\");\r\n");
        click(*held_x + 24, *held_y + 23);
        select_all();
        chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        select_all();
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        clip_step++;
        return 0;
    }
    if (!clipboard_matches(expected_clipboard))
    {
        return 0;
    }
    if (clip_step == 1)
    {
        clipboard_seed("");
        chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        clip_step++;
        return 0;
    }
    if (clip_step == 2)
    {
        clipboard_seed("external text before cut");
        chord(SDLK_x, SDL_SCANCODE_X, KMOD_CTRL);
        clip_step++;
        return 0;
    }
    /* Collapse any stale selection before pasting. A failed cut would leave duplicate bytes. */
    chord(SDLK_END, SDL_SCANCODE_END, KMOD_CTRL);
    chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
    puts("PASS AS3 exchanged Unicode with the SDL clipboard and ignored empty paste");
    return 1;
}


/* EN: Verify that Find and Replace reach the active Limbo document after detaching it.
 * RU: Проверить Find и Replace в активном документе Limbo после отделения вкладки. */
static int check_search(SDL_Renderer *renderer, unsigned int modal)
{
    static int search_step; /* Search and replace replay state. */
    static int copy_tries; /* Bounds retry while the source field attaches. */
    static unsigned int needle_caption; /* Heading before the second replacement prompt. */
    int x, y;

    if (search_step == 0)
    {
        if (tab_point(renderer, 0x344c61, &x, &y) ||
            !title(renderer, 0x4b657d, &x, &y) || !source_visible(renderer, x, y))
        {
            return 0;
        }
        puts("PASS AS3 detached the focused MDI tab into an ordinary editor");
        click(x + 24, y + 23);
        select_all();
        type_text("Я 🚀 Я 🚀");
        clipboard_seed("outside");
        chord(SDLK_f, SDL_SCANCODE_F, KMOD_CTRL);
        search_step++;
        return 0;
    }
    if (search_step == 1 || search_step == 3 || search_step == 4)
    {
        unsigned int caption = search_caption(renderer);
        if (modal != 0x293d53 || !caption || (search_step == 4 && caption == needle_caption))
        {
            return 0;
        }
        if (search_step == 3)
        {
            needle_caption = caption;
        }
        type_text(search_step == 4 ? "Б" : "Я 🚀");
        chord(SDLK_RETURN, SDL_SCANCODE_RETURN, KMOD_NONE);
        search_step++;
        return 0;
    }
    if (modal == 0x293d53)
    {
        return 0;
    }
    if (!clipboard_matches(search_step == 2 ? "Я 🚀" : "Б Б"))
    {
        if (copy_tries < 16)
        {
            ++copy_tries;
            if (search_step == 5)
            {
                select_all();
            }
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        }
        return 0;
    }
    if (search_step == 2)
    {
        puts("PASS AS3 Find selected the Unicode match in the live Limbo document");
        copy_tries = 0;
        chord(SDLK_h, SDL_SCANCODE_H, KMOD_CTRL);
        search_step++;
        return 0;
    }
    puts("PASS AS3 Replace applied both Unicode matches in the live Limbo document");
    return 1;
}
