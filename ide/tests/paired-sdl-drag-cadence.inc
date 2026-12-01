/* Copyright (c) 2026 bhgv
 * EN: Drive consecutive drags at fixed input intervals while Dis is live.
 * RU: Подать серию переносов с независимым интервалом при работающей Dis.
 */
#define CADENCE_DRAGS 6
#define CADENCE_STEPS 10
#define CADENCE_DISTANCE 40
static SDL_Thread *cadence_thread;
static SDL_atomic_t cadence_drag, cadence_done;
static Uint64 cadence_press[CADENCE_DRAGS];
static Uint64 cadence_latency[CADENCE_DRAGS];
static int cadence_frames[CADENCE_DRAGS];
static int cadence_farthest[CADENCE_DRAGS];
static int cadence_left;

/* EN: Post real SDL transitions even if the player misses a frame.
 * RU: Вставлять события SDL, даже если плеер пропустил кадр. */
static int SDLCALL send_cadence(void *state)
{
    (void)state;
    for (int i = 0; i < CADENCE_DRAGS; ++i)
    {
        int origin = 200 + (i % 2) * CADENCE_DISTANCE;
        int direction = i % 2 ? -1 : 1;
        cadence_press[i] = SDL_GetPerformanceCounter();
        SDL_AtomicSet(&cadence_drag, i + 1);
        button(SDL_MOUSEBUTTONDOWN, origin, 82);
        for (int step = 1; step <= CADENCE_STEPS; ++step)
        {
            SDL_Event event = {0};
            SDL_Delay(12);
            event.type = SDL_MOUSEMOTION;
            event.motion.state = SDL_BUTTON_LMASK;
            event.motion.x = origin + direction * step * CADENCE_DISTANCE / CADENCE_STEPS;
            event.motion.y = 82;
            post(&event);
        }
        if (i == CADENCE_DRAGS - 1)
        {
            SDL_AtomicSet(&cadence_done, 1);
        }
        button(SDL_MOUSEBUTTONUP, origin + direction * CADENCE_DISTANCE, 82);
        if (i == 2)
        {
            SDL_Delay(250);
        }
    }
    return 0;
}

/* EN: Measure one contiguous scan through the header, before the real present.
 * RU: Измерить позицию заголовка одним чтением полосы до штатного показа. */
static int title_left(SDL_Renderer *renderer)
{
    SDL_Rect row = {85, 78, 100, 1};
    unsigned char rgb[300];
    if (SDL_RenderReadPixels(renderer, &row, SDL_PIXELFORMAT_RGB24, rgb, sizeof(rgb)))
    {
        fprintf(stderr, "paired drag cadence: %s\n", SDL_GetError());
        exit(2);
    }
    for (int x = 0; x < row.w; ++x)
    {
        unsigned value = ((unsigned)rgb[x * 3] << 16) | ((unsigned)rgb[x * 3 + 1] << 8) | rgb[x * 3 + 2];
        if (value == 0x9bc1d3 || value == 0x6ba3be)
        {
            return row.x + x;
        }
    }
    return 0;
}

static void start_cadence(void)
{
    cadence_thread = SDL_CreateThread(send_cadence, "drag-cadence", NULL);
    if (!cadence_thread)
    {
        fprintf(stderr, "paired drag cadence: %s\n", SDL_GetError());
        exit(2);
    }
    drag_phase = DRAG_CADENCE;
}

static int inspect_cadence(SDL_Renderer *renderer)
{
    int current = SDL_AtomicGet(&cadence_drag) - 1;
    int left = title_left(renderer);
    if (left && current >= 0)
    {
        int distance = current % 2 ? cadence_left + CADENCE_DISTANCE - left : left - cadence_left;
        if (distance > cadence_farthest[current] && distance <= CADENCE_DISTANCE)
        {
            if (!cadence_frames[current])
            {
                cadence_latency[current] = SDL_GetPerformanceCounter() - cadence_press[current];
            }
            ++cadence_frames[current];
            cadence_farthest[current] = distance;
        }
    }
    if (!SDL_AtomicGet(&cadence_done) || left != cadence_left)
    {
        return 0;
    }
    SDL_WaitThread(cadence_thread, NULL);
    FILE *timings = fopen("paired-drag-cadence.txt", "w");
    if (!timings)
    {
        perror("paired drag cadence");
        exit(2);
    }
    double unit = 1000000.0 / (double)SDL_GetPerformanceFrequency();
    for (int i = 0; i < CADENCE_DRAGS; ++i)
    {
        fprintf(timings, "%.0f %d\n", (double)cadence_latency[i] * unit, cadence_frames[i]);
    }
    if (fclose(timings))
    {
        perror("paired drag cadence");
        exit(2);
    }
    puts("PASS six drags driven independently of frame presentation");
    return 1;
}
