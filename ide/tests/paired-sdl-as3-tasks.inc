/* Copyright (c) 2026 bhgv
 * EN: Verify that switching between the timeline and a worker preserves each owner's stop.
 * RU: Проверить сохранение отдельных остановок при переключении таймлайна и потока.
 */
static unsigned int task_phase; /* Number of admitted worker transitions. */
static uint32_t timeline;       /* Running timeline header before changing selection. */
static uint32_t worker_stop;    /* Header of the retained worker stop. */

/* EN: Look for the task suffix beyond the running timeline's ordinary label.
 * RU: Найти подпись задач справа от обычной надписи работающего таймлайна. */
static int task_list_visible(SDL_Renderer *renderer)
{
    const SDL_Rect region = {365, 69, 125, 24};
    unsigned char pixels[125 * 24 * 3];
    if (SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGB24, pixels, 125 * 3) != 0)
    {
        return 0;
    }
    for (size_t byte = 0; byte < sizeof(pixels); byte += 3)
    {
        if (pixels[byte] > 170)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Cycle to a running worker, pause it and verify the stop survives a round trip.
 * RU: Выбрать работающий поток, остановить его и сверить остановку после возврата. */
static int check_tasks(SDL_Renderer *renderer)
{
    const uint32_t running = movie_title(renderer, 0x335144);
    const uint32_t stopped = stopped_title(renderer);
    switch (task_phase)
    {
    case 0:
        if (!running || !task_list_visible(renderer))
        {
            return 0;
        }
        timeline = running;
        inspector_action(6, SDLK_t, SDL_SCANCODE_T, KMOD_CTRL);
        break;
    case 1:
        if (!running || running == timeline)
        {
            return 0;
        }
        puts("PASS AS3 selected an independent Debug Movie worker");
        inspector_action(2, SDLK_F6, SDL_SCANCODE_F6, KMOD_NONE);
        click(227, 140);
        break;
    case 2:
        if (!stopped)
        {
            return 0;
        }
        worker_stop = stopped;
        inspector_action(8, SDLK_t, SDL_SCANCODE_T, KMOD_CTRL | KMOD_SHIFT);
        break;
    case 3:
        if (running != timeline)
        {
            return 0;
        }
        inspector_action(6, SDLK_t, SDL_SCANCODE_T, KMOD_CTRL);
        break;
    case 4:
        if (stopped != worker_stop)
        {
            return 0;
        }
        puts("PASS AS3 returned to the worker's same stop without pausing the timeline");
        inspector_action(8, SDLK_t, SDL_SCANCODE_T, KMOD_CTRL | KMOD_SHIFT);
        break;
    default:
        return running == timeline;
    }
    fflush(stdout);
    ++task_phase;
    return 0;
}
