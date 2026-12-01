/* Copyright (c) 2026 bhgv
 * EN: Drive document motion, a title drag and a toolbar press on the running pair.
 * RU: Подать движение в редакторе, перенос окна и нажатие панели на работающей паре.
 */
#define MIXED_EDITOR_MOTIONS 150  /* Real SDL samples at independent input cadence. */
#define MIXED_MENU_LIMIT_MS 3000 /* Enough for a palette without replaying old snapshots. */

static SDL_atomic_t mixed_menu_posted; /* Publishes the measured press time to the SDL owner. */
static Uint64 mixed_menu_started;     /* Read only after mixed_menu_posted. */
static unsigned mixed_closed_pixel;  /* Color behind the closed Files palette. */
static int mixed_title_moved;         /* The shifted editor header has been displayed. */


/* EN: Post one contact inside the empty editor, then move its real title and
 * click Files. SDL accepts the events from this test worker independently of
 * frame presentation. The worker borrows no renderer or VM state.
 * RU: Провести указателем внутри пустого редактора, сдвинуть окно за заголовок
 * и нажать Files. SDL принимает события потока независимо от показа кадров.
 * Поток не заимствует рендерер или состояние VM. */
static int SDLCALL post_mixed_input(void *unused)
{
    SDL_Event event = {0};
    int step;
    (void)unused;
    button(SDL_MOUSEBUTTONDOWN, 210, 315);
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    for (step = 1; step <= MIXED_EDITOR_MOTIONS; ++step)
    {
        event.motion.x = 210 + step / 3;
        event.motion.y = 315 + step / 2;
        post(&event);
        SDL_Delay(6);
    }
    button(SDL_MOUSEBUTTONUP, 260, 390);
    drag(236, 246, 258, 246);
    mixed_menu_started = SDL_GetPerformanceCounter();
    SDL_AtomicSet(&mixed_menu_posted, 1);
    click(929, 68);
    return 0;
}


/* EN: Read the actual menu background on the SDL owner and start the replay.
 * RU: Прочитать фон меню у владельца SDL и запустить последовательность. */
static void start_mixed_input(SDL_Renderer *renderer)
{
    SDL_Thread *producer;
    mixed_closed_pixel = ink_pixel(renderer, 750, 62);
    producer = SDL_CreateThread(post_mixed_input, "paired mixed input", NULL);
    if (!producer)
    {
        fputs("paired drag: cannot start mixed input\n", stderr);
        exit(2);
    }
    SDL_DetachThread(producer);
}


/* EN: Observe the next title position and Files palette. Check the elapsed time
 * through real present, then close the palette and request normal shutdown.
 * RU: Проверить новое положение заголовка и палитру Files по показанным кадрам.
 * Измерить задержку, закрыть палитру и запросить штатное завершение. */
static int inspect_mixed_input(SDL_Renderer *renderer)
{
    mixed_title_moved |= !test_title_at(renderer, drag_edge, 246) && test_title_at(renderer, 236, 246);
    if (SDL_AtomicGet(&mixed_menu_posted) && ink_pixel(renderer, 750, 62) != mixed_closed_pixel)
    {
        SDL_Event quit = {0};
        double ms = 1000.0 * (double)(SDL_GetPerformanceCounter() - mixed_menu_started) /
            (double)SDL_GetPerformanceFrequency();
        if (!mixed_title_moved || ms >= MIXED_MENU_LIMIT_MS)
        {
            fprintf(stderr, "paired drag: mixed input after %.2f ms, title moved=%d\n", ms, mixed_title_moved);
            exit(2);
        }
        puts("PASS editor motion followed by window drag and Files palette");
        click(929, 68);
        quit.type = SDL_QUIT;
        post(&quit);
        return 1;
    }
    return 0;
}
