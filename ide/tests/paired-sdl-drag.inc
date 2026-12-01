/* Copyright (c) 2026 bhgv
 * EN: Observe native window translation while the paired Dis fixture is stopped.
 * RU: Проверка нативного сдвига окна при остановленной тестовой Dis.
 */
#define DRAG_MOTIONS 48U /* One cold preparation followed by warmed raster composites. */
#define DRAG_QUEUED 64U /* Four times the old limit while Dis holds its first receipt. */

enum DragFixturePhase
{
    DRAG_WAIT_START,   /* The real desktop must start receiving SDL input. */
    DRAG_WAIT_SCENE,   /* Wait for a presented hit tree. */
    DRAG_CADENCE,      /* Drive independent live Dis motion before suspending it. */
    DRAG_FIRST_PRESS,  /* Present without a move or a running DisVM. */
    DRAG_FIRST_MOVES,  /* Measure single pointer samples on the frozen window. */
    DRAG_QUEUE_DROPS,  /* Observe alternating placements with completed drops queued. */
    DRAG_SECOND_PRESS, /* Raise the overlapping window locally. */
    DRAG_SHELF_DROP,   /* Confirm local hiding before allowing the reply. */
    DRAG_MIXED,        /* Check that ordinary editor motion yields to later commands. */
    DRAG_DONE         /* Observe no further frames. */
};
static enum DragFixturePhase drag_phase;     /* Current event/presentation checkpoint. */
static unsigned drag_samples;                /* Number of confirmed visible translations. */
static unsigned drag_queued;                 /* Number of confirmed queued placements. */
static unsigned drag_close;                  /* Interior of the first window's close control. */
static unsigned drag_header;                 /* Header pixel at the original scene position. */
static Uint64 press_posted;                   /* Counter before a title press enters SDL. */
static double first_press_ms;                 /* First press to visible frame. */
static double second_press_ms;                /* Repeat press to visible overlap change. */
static Uint64 shelf_posted;                   /* Counter immediately before release at the shelf. */
static Uint64 drag_posted;                    /* Counter immediately before the pending move. */
static Uint64 drag_latency[DRAG_MOTIONS];     /* Counter deltas through actual present. */
static Uint64 followup_posted;               /* Counter before a press queued behind a release. */
static Uint64 followup_latency[DRAG_QUEUED];  /* Press-to-present across successive captures. */
static int drag_x, drag_y;                    /* Latest native pointer move coordinates. */
static int drag_edge;                        /* Pixel covered before the additional translation. */

#include "paired-sdl-drag-cadence.inc"

/* EN: Close the timing file and release the first capture with Dis still stopped.
 * RU: Закрыть файл замеров и отпустить первый захват при остановленной Dis. */
static void finish_drag_fixture(void)
{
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
    puts("PASS local drag: 48 translated frames while Dis was suspended");
    drag_phase = DRAG_QUEUE_DROPS;
    drag_edge = 96 + drag_x - 200 + 10;
    button(SDL_MOUSEBUTTONUP, drag_x, drag_y);
    followup_posted = SDL_GetPerformanceCounter();
    drag(236, 246, 254, 246);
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
    drag_phase = DRAG_FIRST_PRESS;
    press_posted = SDL_GetPerformanceCounter();
    button(SDL_MOUSEBUTTONDOWN, 200, 82);
}


/* EN: Resolve the child at first SDL input and use the last displayed raster if ready.
 * RU: Определить дочерний процесс при первом вводе и использовать готовый кадр. */
static void local_drag_burst(void)
{
    ink_dis = fixture_dis_pid();
    atexit(resume_ink_dis);
    drag_phase = DRAG_WAIT_SCENE;
    if (drag_header)
    {
        start_cadence();
    }
}


/* EN: Check active and inactive title colors at one viewport pixel.
 * RU: Проверить цвета активного и неактивного заголовка в одной точке. */
static int test_title_at(SDL_Renderer *renderer, int x, int y)
{
    unsigned pixel = ink_pixel(renderer, x, y);
    return pixel == 0x9bc1d3 || pixel == 0x6ba3be;
}

#include "paired-sdl-drag-mixed.inc"


/* EN: Confirm that the frozen header moved and exposed the background in its old place.
 * RU: Убедиться, что заголовок сместился, а на прежнем месте виден фон. */
static void inspect_drag_frame(SDL_Renderer *renderer)
{
    if (drag_phase < DRAG_CADENCE && getenv("FVM_PAIRED_TEST_LOCAL_DRAG"))
    {
        unsigned pixel = ink_pixel(renderer, 200, 78);
        if (pixel == 0x9bc1d3 || pixel == 0x6ba3be)
        {
            drag_header = pixel;
            drag_close = ink_pixel(renderer, 449, 83);
            cadence_left = title_left(renderer);
            if (drag_phase == DRAG_WAIT_SCENE)
            {
                start_cadence();
            }
        }
    }
    else if (drag_phase == DRAG_CADENCE && inspect_cadence(renderer))
    {
        drag_header = ink_pixel(renderer, 200, 78);
        drag_close = ink_pixel(renderer, 449, 83);
        start_drag_fixture();
    }
    else if (drag_phase == DRAG_FIRST_PRESS && ink_pixel(renderer, 200, 78) == drag_header)
    {
        drag_phase = DRAG_FIRST_MOVES;
        first_press_ms = 1000.0 * (double)(SDL_GetPerformanceCounter() - press_posted) /
            (double)SDL_GetPerformanceFrequency();
        puts("PASS title press presented with Dis suspended and without pointer motion");
        next_drag_move();
    }
    else if (drag_phase == DRAG_FIRST_MOVES && ink_pixel(renderer, drag_x, drag_y - 4) == drag_header &&
             ink_pixel(renderer, 200, 78) != drag_header)
    {
        if (ink_pixel(renderer, 449 + drag_x - 200, 83 + drag_y - 82) != drag_close ||
            ink_pixel(renderer, 449, 83) == drag_close)
        {
            fputs("paired drag: the close control did not move with its pane\n", stderr);
            exit(2);
        }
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
    else if (drag_phase == DRAG_QUEUE_DROPS &&
             test_title_at(renderer, 236, 246) && test_title_at(renderer, 600, 78) &&
             test_title_at(renderer, drag_edge, 246) == (int)(drag_queued % 2))
    {
        followup_latency[drag_queued++] = SDL_GetPerformanceCounter() - followup_posted;
        if (drag_queued == DRAG_QUEUED)
        {
            double unit = 1000000.0 / (double)SDL_GetPerformanceFrequency();
            unsigned index;
            FILE *timings = fopen("paired-drag-followup.txt", "w");
            if (!timings)
            {
                perror("paired follow-up timings");
                exit(2);
            }
            for (index = 0; index < DRAG_QUEUED; ++index)
            {
                fprintf(timings, "%.0f\n", (double)followup_latency[index] * unit);
            }
            if (fclose(timings) != 0)
            {
                perror("paired follow-up timings");
                exit(2);
            }
            puts("PASS 64 additional placements with Dis suspended");
            drag_phase = DRAG_SECOND_PRESS;
            press_posted = SDL_GetPerformanceCounter();
            button(SDL_MOUSEBUTTONDOWN, 600, 82);
        }
        else if (drag_queued % 2)
        {
            followup_posted = SDL_GetPerformanceCounter();
            drag(254, 246, 236, 246);
        }
        else
        {
            followup_posted = SDL_GetPerformanceCounter();
            drag(236, 246, 254, 246);
        }
    }
    else if (drag_phase == DRAG_SECOND_PRESS && test_title_at(renderer, 600, 78) && !test_title_at(renderer, 490, 246))
    {
        SDL_Event event;
        int step;
        drag_phase = DRAG_SHELF_DROP;
        second_press_ms = 1000.0 * (double)(SDL_GetPerformanceCounter() - press_posted) /
            (double)SDL_GetPerformanceFrequency();
        puts("PASS second title press raised the overlapping window before any Dis reply");
        memset(&event, 0, sizeof(event));
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        for (step = 1; step <= 50; ++step)
        {
            event.motion.x = 600 - step * 11;
            event.motion.y = 82 + step * 5;
            post(&event);
        }
        shelf_posted = SDL_GetPerformanceCounter();
        button(SDL_MOUSEBUTTONUP, 50, 360);
        memset(&event, 0, sizeof(event));
        event.type = SDL_MOUSEMOTION;
        event.motion.x = 700;
        event.motion.y = 500;
        post(&event);
    }
    else if (drag_phase == DRAG_SHELF_DROP)
    {
        if (!test_title_at(renderer, 600, 78) && !test_title_at(renderer, 110, 356))
        {
            double elapsed = 1000.0 * (double)(SDL_GetPerformanceCounter() - shelf_posted) /
                (double)SDL_GetPerformanceFrequency();
            FILE *output = fopen("paired-shelf-latency.txt", "w");
            if (!output || fprintf(output, "%.2f %.2f %.2f\n", elapsed, first_press_ms, second_press_ms) < 0 || fclose(output) != 0)
            {
                perror("paired shelf timing");
                exit(2);
            }
            drag_phase = DRAG_MIXED;
            puts("PASS shelf drop hid the second capture with Dis suspended");
            resume_ink_dis();
            start_mixed_input(renderer);
        }
    }
    else if (drag_phase == DRAG_MIXED && inspect_mixed_input(renderer))
    {
        drag_phase = DRAG_DONE;
    }
    else if (drag_phase == DRAG_DONE && test_title_at(renderer, 600, 78))
    {
        fputs("paired drag: the first acknowledgment restored a later hidden pane\n", stderr);
        exit(2);
    }
}
