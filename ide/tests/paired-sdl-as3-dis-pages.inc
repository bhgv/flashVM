/* Copyright (c) 2026 bhgv
 * EN: Follow two consecutive native Dis array cursors from the real AS3 Watch.
 * RU: Пройти два последовательных нативных курсора массива Dis через AS3 Watch.
 */

/* EN: Request clipboard data without advancing until the exact copied row arrives.
 * RU: Запросить текст буфера обмена и дождаться нужной скопированной строки. */
static int await_watch_row(const char *entry)
{
    const int row = watch_row(entry);
    if (row < 0)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    return row;
}


/* EN: Expand the array through the normal Watch keyboard controls.
 * RU: Раскрыть массив штатными клавишами Watch. */
static int expand_watch_array(const char *caption)
{
    char *text = SDL_GetClipboardText();
    const int ready = text != NULL && strncmp(text, caption, strlen(caption)) == 0;
    SDL_free(text);
    if (!ready)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        return 0;
    }
    const int row = await_watch_row("items  array  [+]");
    if (row < 0)
    {
        return 0;
    }
    for (int move = 0; move < row; ++move)
    {
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
    }
    chord(SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
    return 1;
}


/* EN: Assert original, appended, and replayed rows against a real paused task.
 * RU: Сверить исходные, добавленные и восстановленные строки остановленной задачи. */
static void page_watch(SDL_Renderer *renderer)
{
    if (step < 5)
    {
        advance(renderer);
        return;
    }
    const uint32_t location = stopped_location(renderer);
    switch (step)
    {
    case 5:
        if (!location || location == first_stop)
            return;
        second_stop = location;
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 6:
        if (!location || location == second_stop)
            return;
        chord(SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    case 7:
        if (pixel(renderer, 805, 72) != 0x506178 || !expand_watch_array("Probe.init:8\n"))
            return;
        break;
    case 8:
        if (await_watch_row("[31]  word  ") < 0 || watch_row("[39]  word  ") >= 0)
            return;
        puts("PASS AS3 opened the first copied Dis array rows");
        chord(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        if (getenv("FVM_CLOSE_DURING_WATCH") != NULL)
        {
            puts("PASS native close queued with a page request at a retained Dis stop");
            close_native_window(renderer);
            step = 14;
        }
        break;
    case 9:
        if (await_watch_row("[39]  word  ") < 0 || watch_row("[47]  word  ") >= 0)
            return;
        chord(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        break;
    case 10:
        if (await_watch_row("[47]  word  0x4d") < 0 || watch_row("[31]  word  ") < 0)
            return;
        puts("PASS AS3 appended consecutive pages to the retained Dis array");
        first_stop = location;
        chord(SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 11:
        if (!location || location == first_stop || !expand_watch_array("Probe.init:9\n"))
            return;
        break;
    case 12:
        if (await_watch_row("[47]  word  0x4d") < 0 || watch_row("[39]  word  ") < 0)
            return;
        puts("PASS AS3 restored queried Dis array pages at the next retained stop");
        chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 13:
        if (location || pixel(renderer, 805, 72) == 0x506178)
            return;
        click(25, 61);
        break;
    case 14:
        if (pixel(renderer, 85, 187) != 0x30445b)
            return;
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
