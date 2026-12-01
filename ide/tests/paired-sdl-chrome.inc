/* Copyright (c) 2026 bhgv
 * EN: Drive the three local desktop surfaces with the fixture's Dis child suspended.
 * RU: Проверить три локальные области desktop при остановленном дочернем Dis.
 */
static unsigned chrome_phase;
static unsigned chrome_palette_pixel;
static unsigned chrome_shelf_pixels;
static unsigned chrome_shelf_bottom;
static unsigned chrome_table_pixels;
static int chrome_title_y;
static Uint32 chrome_tap_start;

static void chrome_finger(Uint32 type, Uint32 elapsed)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.tfinger.timestamp = chrome_tap_start + elapsed;
    event.tfinger.touchId = 901;
    event.tfinger.fingerId = 1;
    event.tfinger.x = 195.25f / 960.0f;
    event.tfinger.y = 61.25f / 640.0f;
    if (SDL_PeepEvents(&event, 1, SDL_ADDEVENT, type, type) != 1)
    {
        fprintf(stderr, "paired title tap: %s\n", SDL_GetError());
        exit(2);
    }
}

static void chrome_wheel(int delta)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.x = 40;
    event.motion.y = 250;
    post(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = delta;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    event.wheel.preciseY = (float)delta;
#endif
#if SDL_VERSION_ATLEAST(2, 26, 0)
    event.wheel.mouseX = 40;
    event.wheel.mouseY = 250;
#endif
    post(&event);
}

static unsigned chrome_column(SDL_Renderer *renderer, int x)
{
    unsigned hash = 0;
    int y;
    for (y = 81; y < 621; y += 7)
    {
        hash = hash * 31 + ink_pixel(renderer, x, y);
    }
    return hash;
}

static void start_local_chrome(void)
{
    chrome_phase = 1;
    ink_dis = fixture_dis_pid();
    atexit(resume_ink_dis);
    shortcut(SDLK_n);
}

static void inspect_local_chrome(SDL_Renderer *renderer)
{
    if (!chrome_phase && getenv("FVM_PAIRED_TEST_LOCAL_CHROME") && desktop_ready)
    {
        chrome_shelf_bottom = ink_pixel(renderer, 40, 629);
    }
    if (chrome_phase == 1 && ink_pixel(renderer, 40, 629) != chrome_shelf_bottom)
    {
        if (kill(ink_dis, SIGSTOP) != 0)
        {
            perror("suspend fixture Dis");
            exit(2);
        }
        chrome_palette_pixel = ink_pixel(renderer, 750, 70);
        chrome_phase = 2;
        button(SDL_MOUSEBUTTONDOWN, 929, 68);
    }
    else if (chrome_phase == 2 && ink_pixel(renderer, 750, 70) != chrome_palette_pixel)
    {
        puts("PASS local palette opened with Dis suspended");
        chrome_phase = 3;
        button(SDL_MOUSEBUTTONUP, 929, 68);
        click(929, 68);
    }
    else if (chrome_phase == 3 && ink_pixel(renderer, 750, 70) == chrome_palette_pixel)
    {
        chrome_phase = 4;
        chrome_shelf_pixels = chrome_column(renderer, 40);
        chrome_wheel(-2);
    }
    else if (chrome_phase == 4 && chrome_shelf_pixels != chrome_column(renderer, 40))
    {
        puts("PASS local shelf scrolled with wheel and Dis suspended");
        chrome_phase = 5;
        chrome_shelf_pixels = chrome_column(renderer, 40);
        drag(40, 200, 40, 270);
    }
    else if (chrome_phase == 5 && chrome_shelf_pixels != chrome_column(renderer, 40))
    {
        puts("PASS local shelf scrolled by mouse drag");
        chrome_phase = 6;
        chrome_shelf_pixels = chrome_column(renderer, 40);
        finger(SDL_FINGERDOWN, 1, 25, 223);
        finger(SDL_FINGERDOWN, 2, 47, 223);
        finger(SDL_FINGERMOTION, 1, 25, 199);
        finger(SDL_FINGERMOTION, 2, 47, 199);
        finger(SDL_FINGERMOTION, 1, 25, 177);
        finger(SDL_FINGERMOTION, 2, 47, 177);
        finger(SDL_FINGERUP, 2, 47, 177);
        finger(SDL_FINGERUP, 1, 25, 177);
    }
    else if (chrome_phase == 6 && chrome_shelf_pixels != chrome_column(renderer, 40))
    {
        puts("PASS local shelf scrolled with two fingers");
        chrome_phase = 7;
        chrome_table_pixels = chrome_column(renderer, 200);
        for (chrome_title_y = 72; chrome_title_y < 560 && !test_title_at(renderer, 200, chrome_title_y);
             ++chrome_title_y)
        {
        }
        chrome_title_y += 4;
        drag(876, 340, 876, 270);
    }
    else if (chrome_phase == 7 && chrome_table_pixels != chrome_column(renderer, 200))
    {
        puts("PASS local table panned with Dis suspended");
        chrome_phase = 8;
        drag(876, 270, 876, 340);
    }
    else if (chrome_phase == 8 && chrome_table_pixels == chrome_column(renderer, 200))
    {
        chrome_phase = 9;
        chrome_tap_start = SDL_GetTicks();
        timed_pointer(chrome_tap_start, SDL_MOUSEBUTTONDOWN, 0, 195, chrome_title_y);
        timed_pointer(chrome_tap_start, SDL_MOUSEBUTTONUP, 15, 195, chrome_title_y);
        timed_pointer(chrome_tap_start, SDL_MOUSEBUTTONDOWN, 130, 195, chrome_title_y);
        timed_pointer(chrome_tap_start, SDL_MOUSEBUTTONUP, 145, 195, chrome_title_y);
    }
    else if (chrome_phase == 9 && test_title_at(renderer, 750, 61))
    {
        puts("PASS local title double click maximized with Dis suspended");
        chrome_phase = 10;
        chrome_finger(SDL_FINGERDOWN, 600);
        chrome_finger(SDL_FINGERUP, 615);
        chrome_finger(SDL_FINGERDOWN, 710);
        chrome_finger(SDL_FINGERUP, 725);
    }
    else if (chrome_phase == 10 && test_title_at(renderer, 200, chrome_title_y) &&
             !test_title_at(renderer, 750, 61))
    {
        SDL_Event quit;
        puts("PASS local title double tap restored with Dis suspended");
        chrome_phase = 11;
        resume_ink_dis();
        memset(&quit, 0, sizeof(quit));
        quit.type = SDL_QUIT;
        post(&quit);
    }
}
