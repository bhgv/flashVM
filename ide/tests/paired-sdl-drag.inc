/* Copyright (c) 2026 bhgv
 * EN: Observe native window translation while the paired Dis fixture is stopped.
 * RU: Проверка нативного сдвига окна при остановленной тестовой Dis.
 */
#define DRAG_MOTIONS 48U /* One cold preparation followed by warmed raster composites. */

static unsigned drag_phase;                  /* Wait for the ready scene, then test native moves. */
static unsigned drag_samples;                /* Number of confirmed visible translations. */
static unsigned drag_header;                 /* Header pixel at the original scene position. */
static Uint64 drag_posted;                    /* Counter immediately before the pending move. */
static Uint64 drag_latency[DRAG_MOTIONS];     /* Counter deltas through actual present. */
static int drag_x, drag_y;                    /* Latest native pointer move coordinates. */


/* EN: Close the timing file and resume the verified child before committing the drop.
 * RU: Закрыть файл замеров и возобновить проверенный процесс перед фиксацией. */
static void finish_drag_fixture(void)
{
    SDL_Event event;
    FILE *output = fopen("paired-drag-latency.txt", "w");
    unsigned index;
    double unit = 1000000.0 / (double)SDL_GetPerformanceFrequency();
    if (!output)
    {
        perror("paired drag timings");
        exit(2);
    }
    for (index = 0; index < DRAG_MOTIONS; ++index)
    {
        fprintf(output, "%.0f\n", (double)drag_latency[index] * unit);
    }
    if (fclose(output) != 0)
    {
        perror("paired drag timings");
        exit(2);
    }
    drag_phase = 3;
    resume_ink_dis();
    puts("PASS local drag: 48 translated frames while Dis was suspended");
    button(SDL_MOUSEBUTTONUP, drag_x, drag_y);
    memset(&event, 0, sizeof(event));
    event.type = SDL_QUIT;
    post(&event);
}


/* EN: Queue exactly one move, after the previous translated frame became visible.
 * RU: Передать ровно одно движение после показа предыдущего смещённого кадра. */
static void next_drag_move(void)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    drag_x = 234 + (int)(drag_samples % 9);
    drag_y = 242 + (int)(drag_samples % 13);
    event.motion.x = drag_x;
    event.motion.y = drag_y;
    drag_posted = SDL_GetPerformanceCounter();
    post(&event);
}


/* EN: Begin measuring only once both native input and a complete raster are ready.
 * RU: Начать замер, когда готовы нативный ввод и полный растр. */
static void start_drag_fixture(void)
{
    suspend_ink_dis();
    drag_phase = 2;
    button(SDL_MOUSEBUTTONDOWN, 200, 82);
    next_drag_move();
}


/* EN: Resolve the child at first SDL input and use the last displayed raster if ready.
 * RU: Определить дочерний процесс при первом вводе и использовать готовый кадр. */
static void local_drag_burst(void)
{
    ink_dis = fixture_dis_pid();
    atexit(resume_ink_dis);
    drag_phase = 1;
    if (drag_header)
    {
        start_drag_fixture();
    }
}


/* EN: Confirm that the frozen header moved and exposed the background in its old place.
 * RU: Убедиться, что заголовок сместился, а на прежнем месте виден фон. */
static void inspect_drag_frame(SDL_Renderer *renderer)
{
    if (drag_phase < 2 && getenv("FVM_PAIRED_TEST_LOCAL_DRAG"))
    {
        unsigned pixel = ink_pixel(renderer, 200, 78);
        if (pixel == 0x9bc1d3 || pixel == 0x6ba3be)
        {
            drag_header = pixel;
            if (drag_phase == 1)
            {
                start_drag_fixture();
            }
        }
    }
    else if (drag_phase == 2 && ink_pixel(renderer, drag_x, drag_y - 4) == drag_header &&
             ink_pixel(renderer, 200, 78) != drag_header)
    {
        drag_latency[drag_samples++] = SDL_GetPerformanceCounter() - drag_posted;
        if (drag_samples == DRAG_MOTIONS)
        {
            finish_drag_fixture();
        }
        else
        {
            next_drag_move();
        }
    }
}
