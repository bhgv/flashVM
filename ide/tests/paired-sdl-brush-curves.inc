/* Copyright (c) 2026 bhgv
 * EN: Drive short or long self-crossing brush gestures through real SDL input.
 * RU: Провести короткие или длинные самопересекающиеся мазки событиями SDL.
 */
#include "paired-sdl-brush-long.inc"

static const SDL_Point brush_arc[] = { /* EN/RU: Open bend / открытая дуга. */
    {180, 109}, {189, 110}, {199, 112}, {207, 116}, {215, 120}, {222, 127},
    {229, 134}, {233, 142}, {237, 150}, {239, 160}, {240, 169}
};
static const SDL_Point brush_crossing[] = { /* EN/RU: Crossing with one hole / пересечение с одним отверстием. */
    {278, 115}, {390, 215}, {278, 215}, {390, 115}
};
static const SDL_Point brush_loop[] = { /* EN/RU: Circle / круг. */
    {227, 215}, {225, 226}, {218, 236}, {208, 243}, {197, 245}, {186, 243},
    {176, 236}, {169, 226}, {167, 215}, {169, 204}, {176, 194}, {186, 187},
    {197, 185}, {208, 187}, {218, 194}, {225, 204}, {227, 215}
};
static unsigned brush_gesture; /* Zero before opening and after the last release. */
static unsigned brush_point;   /* Last submitted point of the current gesture. */
static Uint32 brush_time;      /* Synthetic timestamp of the current press. */
static int brush_do_long;      /* Select the continuous ten-crossing gesture. */


/* EN: Select the sequence for the empty SVG opened at startup by the test runner.
 * RU: Выбрать последовательность для пустого SVG, открытого при запуске теста. */
static void brush_curves_burst(void)
{
    const char *scenario = getenv("FVM_PAIRED_TEST_BRUSH_CURVES");
    brush_do_long = scenario && !strcmp(scenario, "long");
    if (brush_do_long)
    {
        build_long_brush();
    }
    brush_point = 0;
    brush_gesture = 1;
}


/* EN: Advance the pressed gesture once its last sample is visible. Allow each
 * sample its own 50 ms interval in the elapsed time delivered to the worker.
 * RU: Продвинуть жест после показа предыдущей точки. Временная метка каждой
 * точки сдвинута на 50 мс по времени, переданному рабочему потоку. */
static void inspect_brush_curves(SDL_Renderer *renderer)
{
    static const SDL_Point *const paths[] = {brush_arc, brush_crossing, brush_loop};
    static const unsigned counts[] = {SDL_arraysize(brush_arc), SDL_arraysize(brush_crossing), SDL_arraysize(brush_loop)};
    const SDL_Point *first_path = brush_do_long ? brush_long : paths[0];
    unsigned path_count = brush_do_long ? 1 : SDL_arraysize(paths);
    const SDL_Point *points;
    unsigned count;
    unsigned color;
    SDL_Point point;
    if (brush_gesture == 1)
    {
        if (ink_pixel(renderer, first_path[0].x, first_path[0].y) == 0xffffff &&
            ink_pixel(renderer, brush_crossing[1].x, brush_crossing[1].y) == 0xffffff)
        {
            if (!brush_do_long)
            {
                text("++++++++");
            }
            brush_gesture = 2;
            brush_time = SDL_GetTicks();
            timed_pointer(brush_time, SDL_MOUSEBUTTONDOWN, 0, first_path[0].x, first_path[0].y);
        }
        return;
    }

    points = brush_do_long ? brush_long : paths[brush_gesture - 2];
    count = brush_do_long ? SDL_arraysize(brush_long) : counts[brush_gesture - 2];
    point = points[brush_point];
    color = ink_pixel(renderer, point.x, point.y);
    /* EN/RU: A thin brush can antialias the sample pixel / Тонкая кисть может сгладить пиксель отсчёта. */
    if (color != 0x245ac4 && (!brush_do_long || (color >> 16) > 0x7f))
    {
        return;
    }
    if (brush_point + 1 < count)
    {
        ++brush_point;
        point = points[brush_point];
        timed_pointer(brush_time, SDL_MOUSEMOTION, 50 * brush_point, point.x, point.y);
    }
    else
    {
        timed_pointer(brush_time, SDL_MOUSEBUTTONUP, 50 * (brush_point + 1), point.x, point.y);
        brush_point = 0;
        ++brush_gesture;
        if (brush_gesture - 2 < path_count)
        {
            point = paths[brush_gesture - 2][0];
            brush_time = SDL_GetTicks();
            timed_pointer(brush_time, SDL_MOUSEBUTTONDOWN, 0, point.x, point.y);
        }
        else
        {
            SDL_Event quit;
            brush_gesture = 0;
            shortcut(SDLK_s);
            memset(&quit, 0, sizeof(quit));
            quit.type = SDL_QUIT;
            post(&quit);
            if (brush_do_long)
            {
                puts("PASS long brush released with Save and Quit already queued");
            }
        }
    }
}
