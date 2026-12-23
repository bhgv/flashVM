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
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    return row;
}


/* EN: Expand the array through the normal Watch controls.
 * RU: Раскрыть массив штатными командами Watch. */
static int expand_watch_array(const char *caption)
{
    char *text = SDL_GetClipboardText();
    const int ready = text != NULL && strncmp(text, caption, strlen(caption)) == 0;
    SDL_free(text);
    if (!ready)
    {
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        return 0;
    }
    const int row = await_watch_row("items  array  [+]");
    if (row < 0)
    {
        return 0;
    }
    for (int move = 0; move < row; ++move)
    {
        inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
    }
    inspector_action(2, SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
    return 1;
}


/* EN: Assert original, appended, and replayed rows against a real paused task.
 * RU: Сверить исходные, добавленные и восстановленные строки остановленной задачи. */
static void page_watch(SDL_Renderer *renderer)
{
    static int restarted; /* Revisit the array after the restarted program reaches a new entry stop. */
    static uint32_t previous_task_stop; /* Visible stop retained before the first page request. */
    static int graph; /* EN/RU: Copied link traversal / переход по копии ссылки. */
    const int check_lifecycle = getenv("FVM_RESTART_DURING_WATCH") != NULL;
    const int direct = getenv("FVM_REPLAY_DIS_DIRECT_SOURCE") != NULL;
    if (step == 0 && direct)
    {
        if (source_visible(renderer, 300, 23))
        {
            chord(SDLK_F5, SDL_SCANCODE_F5, KMOD_NONE);
            step = 4;
        }
        return;
    }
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
        inspector_action(3, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 6:
        if (!location || location == second_stop)
            return;
        inspector_action(0, SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    case 7:
        if (pixel(renderer, 805, 72) != 0x506178 || !expand_watch_array("Probe.init:8\n"))
            return;
        break;
    case 8:
        if (await_watch_row("[31]  word  ") < 0 || watch_row("[39]  word  ") >= 0)
            return;
        if (check_lifecycle && pixel(renderer, restarted ? 301 : 194, 543) != 0x30445b)
            return;
        if (graph == 0)
        {
            if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
            {
                click(918, 264);
            }
            else
            {
                chord(SDLK_9, SDL_SCANCODE_9, KMOD_CTRL);
            }
            graph = 1;
            return;
        }
        if (graph == 1 || graph == 2)
        {
            if (pixel(renderer, 197, 101) != 0x19354c || pixel(renderer, 343, 164) != 0xc3deef)
            {
                return;
            }
            click(graph == 1 ? 246 : 500, 151);
            ++graph;
            return;
        }
        if (graph == 3)
        {
            if (pixel(renderer, 197, 101) != 0x19354c)
            {
                return;
            }
            click(540, 340);
            graph = 4;
            return;
        }
        if (pixel(renderer, 197, 101) == 0x19354c)
        {
            return;
        }
        puts("PASS AS3 traversed incoming and outgoing Watch links");
        puts("PASS AS3 opened the first copied Dis array rows");
        inspector_action(4, SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        if (check_lifecycle)
        {
            if (restarted)
            {
                click(315, 552);
                puts("PASS Stop clicked with a Dis Watch page request in the new task");
                step = 12;
            }
            else
            {
                previous_task_stop = location;
                click(213, 552);
                puts("PASS Restart clicked with a retained Dis Watch page request");
                step = 14;
            }
        }
        else if (getenv("FVM_CLOSE_DURING_WATCH") != NULL)
        {
            puts("PASS native close queued with a page request at a retained Dis stop");
            close_native_window(renderer);
            step = 14;
        }
        break;
    case 9:
        if (await_watch_row("[39]  word  ") < 0 || watch_row("[47]  word  ") >= 0)
            return;
        inspector_action(4, SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        break;
    case 10:
        if (await_watch_row("[47]  word  0x4d") < 0 || watch_row("[31]  word  ") < 0)
            return;
        if (graph == 4)
        {
            if (watch_row("[55]  word  ") >= 0)
            {
                return;
            }
            SDL_SetClipboardText("items[55] + items[47]");
            watch_pin_action(4, SDLK_v, SDL_SCANCODE_V);
            graph = 5;
            return;
        }
        if (await_watch_row("= items[55] + items[47] = 154") < 0 || watch_row("[55]  word  ") < 0)
        {
            return;
        }
        puts("PASS AS3 formula fetched the missing array page");
        puts("PASS AS3 appended consecutive pages to the retained Dis array");
        first_stop = location;
        inspector_action(10, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        break;
    case 11:
        if (!location || location == first_stop || !expand_watch_array("Probe.init:9\n"))
            return;
        break;
    case 12:
        if (await_watch_row("[47]  word  0x4d") < 0 || watch_row("[39]  word  ") < 0)
            return;
        puts("PASS AS3 restored queried Dis array pages at the next retained stop");
        if (direct)
        {
            close_native_window(renderer);
            step = 16;
            return;
        }
        inspector_action(13, SDLK_F5, SDL_SCANCODE_F5, KMOD_SHIFT);
        break;
    case 13:
        if (location || pixel(renderer, 805, 72) == 0x506178)
            return;
        if (check_lifecycle)
        {
            puts("PASS local Dis detached after the queued Stop");
        }
        click(25, 61);
        break;
    case 14:
        if (pixel(renderer, 85, 187) != 0x30445b)
            return;
        click(110, 187);
        break;
    case 15:
        if (!check_lifecycle || !location || location == previous_task_stop)
            return;
        puts("PASS local Dis reached a fresh entry stop after the Watch request");
        SDL_SetClipboardText("");
        restarted = 1;
        first_stop = location;
        inspector_action(3, SDLK_F11, SDL_SCANCODE_F11, KMOD_NONE);
        step = 4;
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
