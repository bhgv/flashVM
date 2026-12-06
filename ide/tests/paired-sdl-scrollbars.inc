/* Copyright (c) 2026 bhgv
 * EN: Drive maximized terminal and SVG scrollbars through SDL on a real IDE scene.
 * RU: Проверить через SDL полосы развёрнутого терминала и окна SVG в штатной IDE.
 */


/* EN: Advance on observed drawing changes after posting the current test input.
 * RU: Продвигаться по изменениям рисунка после передачи текущего тестового ввода. */
enum
{
    ScrollIdle,             /* No selected scenario. */
    ScrollShellMenu,        /* Build submenu open. */
    ScrollShellReady,       /* Initial terminal projection and track. */
    ScrollShellOutput,      /* History long enough to scroll. */
    ScrollShellMaximized,   /* Terminal title and bar in maximized coordinates. */
    ScrollShellWheel,       /* Thumb moved after wheel input. */
    ScrollShellSwipe,       /* Thumb moved after two contacts. */
    ScrollShellDrag,        /* Thumb moved to the start of the track. */
    ScrollShellFollow,      /* Thumb returned to the bottom after typing. */
    ScrollShellCommand,     /* Typed command produced its file. */
    ScrollVectorReady,      /* SVG track in the normal pane. */
    ScrollVectorMaximized,  /* SVG title and track in maximized coordinates. */
    ScrollVectorZoom,       /* Enlarged stage with both thumbs visible. */
    ScrollVectorHorizontal, /* Horizontal drag moved the thumb and drawing. */
    ScrollVectorVertical,   /* Vertical drag moved the thumb and drawing. */
    ScrollVectorReset,      /* Reset restored the original viewport. */
    ScrollFinished          /* Normal SDL quit requested. */
};


/* EN: Describe a continuous track or thumb in the captured frame.
 * RU: Описать непрерывную полосу или бегунок в снятом кадре. */
typedef struct ScrollbarRun
{
    int x; /* Window coordinate of the run's first pixel. */
    int y; /* Window coordinate of the run's first pixel. */
    int length; /* Consecutive pixels along the requested axis. */
} ScrollbarRun;

#define SCROLL_WIDTH 960  /* Fixed acceptance viewport width in SDL pixels. */
#define SCROLL_HEIGHT 640 /* Fixed acceptance viewport height in SDL pixels. */
#define SCROLL_TRACK 0xd8e4e7u /* Painted track in desktop-paired-scrollbar.as. */
#define SCROLL_THUMB 0x86a0a8u /* Painted thumb in desktop-paired-scrollbar.as. */

static unsigned scroll_phase; /* Progress through the chosen terminal or SVG scenario. */
static ScrollbarRun scroll_previous; /* Thumb before the input under test. */
static unsigned scroll_art; /* Previous drawing-area pixel signature. */
static unsigned scroll_art_start; /* SVG drawing-area signature before zoom. */
static Uint32 scroll_frame[SCROLL_WIDTH * SCROLL_HEIGHT]; /* Borrowed by scan functions until the next present. */
static SDL_Point scroll_drag_end; /* Target copied before arming the SDL timer. */


/* EN: Post two timed primary clicks on the visible title at x,y.
 * RU: Поставить два щелчка по видимому заголовку в точке x,y. */
static void scroll_maximize(int x, int y)
{
    Uint32 start = SDL_GetTicks();
    timed_pointer(start, SDL_MOUSEBUTTONDOWN, 0, x, y);
    timed_pointer(start, SDL_MOUSEBUTTONUP, 15, x, y);
    timed_pointer(start, SDL_MOUSEBUTTONDOWN, 130, x, y);
    timed_pointer(start, SDL_MOUSEBUTTONUP, 145, x, y);
}


/* EN: Move the pressed SVG thumb on a later SDL turn and release at its target.
 * RU: Сдвинуть захваченный бегунок SVG в следующем такте SDL и отпустить в цели. */
static Uint32 SDLCALL finish_scroll_drag(Uint32 interval, void *target)
{
    SDL_Point end = *(SDL_Point *)target;
    (void)interval;
    Uint32 now = SDL_GetTicks();
    timed_pointer(now, SDL_MOUSEMOTION, 0, end.x, end.y);
    timed_pointer(now, SDL_MOUSEBUTTONUP, 1, end.x, end.y);
    return 0;
}


/* EN: Let the player admit the thumb press before delivering its displacement.
 * RU: Дать плееру принять нажатие бегунка до передачи смещения. */
static void scroll_drag(int from_x, int from_y, int to_x, int to_y)
{
    scroll_drag_end.x = to_x;
    scroll_drag_end.y = to_y;
    button(SDL_MOUSEBUTTONDOWN, from_x, from_y);
    if (!SDL_AddTimer(100, finish_scroll_drag, &scroll_drag_end))
    {
        fprintf(stderr, "paired SVG scrollbar drag: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Send parallel two-finger motion with short alternating steps, keeping
 * contact separation stable so the native recognizer admits a swipe.
 * RU: Передать параллельное движение двумя пальцами небольшими шагами,
 * чтобы распознавание приняло свайп при стабильном расстоянии. */
static void scroll_swipe(void)
{
    int y;
    finger(SDL_FINGERDOWN, 1, 320, 220);
    finger(SDL_FINGERDOWN, 2, 540, 220);
    for (y = 230; y <= 330; y += 10)
    {
        finger(SDL_FINGERMOTION, 1, 320, y);
        finger(SDL_FINGERMOTION, 2, 540, y);
    }
    finger(SDL_FINGERUP, 1, 320, 330);
    finger(SDL_FINGERUP, 2, 540, 330);
}


/* EN: Find the longest thumb or track along one axis, including its covered part for a track search.
 * RU: Найти самую длинную полосу или бегунок по одной оси, включая занятый участок полосы. */
static ScrollbarRun scrollbar_run(unsigned color, int vertical)
{
    ScrollbarRun best = {0, 0, 0};
    int line;
    for (line = vertical ? 84 : 80; line < (vertical ? 894 : 628); ++line)
    {
        int position, length = 0;
        for (position = vertical ? 80 : 84; position < (vertical ? 628 : 894); ++position)
        {
            int x = vertical ? line : position;
            int y = vertical ? position : line;
            unsigned pixel = scroll_frame[y * SCROLL_WIDTH + x] & 0xffffffu;
            if (pixel == color || (color == SCROLL_TRACK && pixel == SCROLL_THUMB))
            {
                ++length;
                if (length > best.length)
                {
                    best.x = x - (vertical ? 0 : length - 1);
                    best.y = y - (vertical ? length - 1 : 0);
                    best.length = length;
                }
            }
            else
            {
                length = 0;
            }
        }
    }
    return best;
}


/* EN: Hash the inner drawing, excluding its rails and scrollbar decoration.
 * RU: Снять хеш внутренней части рисунка, исключив полки и полосы. */
static unsigned scrollbar_art(void)
{
    unsigned hash = 0;
    int x, y;
    for (y = 200; y < 470; y += 7)
    {
        for (x = 220; x < 738; x += 7)
        {
            hash = hash * 31 + scroll_frame[y * SCROLL_WIDTH + x];
        }
    }
    return hash;
}


/* EN: Exit through the same SDL quit event as ordinary player window closure.
 * RU: Завершить тест штатным событием SDL закрытия окна. */
static void scrollbar_finish(void)
{
    SDL_Event quit;
    scroll_phase = ScrollFinished;
    memset(&quit, 0, sizeof(quit));
    quit.type = SDL_QUIT;
    post(&quit);
}


/* EN: Open the tested pane. The SVG case starts with a document supplied by the runner.
 * RU: Открыть проверяемое окно. SVG в этом сценарии загружает запускатель. */
static void start_maximized_scroll(const char *scenario)
{
    if (!strcmp(scenario, "svg"))
    {
        scroll_phase = ScrollVectorReady;
    }
    else
    {
        scroll_phase = ScrollShellMenu;
        click(929, 165);
    }
}


/* EN: Observe rendered shell geometry and drive wheel, swipe, thumb and bottom-follow.
 * RU: По отрисованному терминалу проверить колесо, свайп, бегунок и переход в конец. */
static void inspect_maximized_shell(SDL_Renderer *renderer)
{
    ScrollbarRun track = scrollbar_run(SCROLL_TRACK, 1);
    ScrollbarRun thumb = scrollbar_run(SCROLL_THUMB, 1);
    switch (scroll_phase)
    {
        case ScrollShellMenu:
            if (ink_pixel(renderer, 753, 185) == 0x252b2e)
            {
                scroll_phase = ScrollShellReady;
                click(764, 197);
            }
            break;
        case ScrollShellReady:
            if (track.length > 30 && test_title_at(renderer, 180, 400))
            {
                scroll_phase = ScrollShellOutput;
                text("cat rows; echo x > ready");
                key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
            }
            break;
        case ScrollShellOutput:
            if (thumb.length > 10 && thumb.length * 3 < track.length &&
                thumb.y + thumb.length + 4 >= track.y + track.length && access("ready", F_OK) == 0)
            {
                scroll_phase = ScrollShellMaximized;
                scroll_maximize(180, 400);
            }
            break;
        case ScrollShellMaximized:
            if (thumb.length > 10 && track.length > 300 && test_title_at(renderer, 620, 61))
            {
                scroll_previous = thumb;
                scroll_phase = ScrollShellWheel;
                vector_wheel(330, 300);
            }
            break;
        case ScrollShellWheel:
            if (thumb.length > 10 && thumb.y < scroll_previous.y)
            {
                puts("PASS maximized terminal scrolled with the SDL wheel");
                scroll_previous = thumb;
                scroll_phase = ScrollShellSwipe;
                scroll_swipe();
            }
            break;
        case ScrollShellSwipe:
            if (thumb.length > 10 && thumb.y < scroll_previous.y)
            {
                puts("PASS maximized terminal scrolled with two SDL contacts");
                scroll_previous = thumb;
                scroll_phase = ScrollShellDrag;
                drag(thumb.x + 2, thumb.y + thumb.length / 2, thumb.x + 2, track.y + 2);
            }
            break;
        case ScrollShellDrag:
            if (thumb.length > 10 && thumb.y < scroll_previous.y)
            {
                puts("PASS maximized terminal thumb followed the SDL drag");
                scroll_phase = ScrollShellFollow;
                text("echo ok > followed");
            }
            break;
        case ScrollShellFollow:
            if (thumb.length > 10 && thumb.y + thumb.length + 4 >= track.y + track.length)
            {
                puts("PASS maximized terminal followed new input to the bottom");
                scroll_phase = ScrollShellCommand;
                key(SDL_KEYDOWN, SDLK_RETURN, KMOD_NONE);
            }
            break;
        case ScrollShellCommand:
            if (access("followed", F_OK) == 0)
            {
                scrollbar_finish();
            }
            break;
        default:
            break;
    }
}


/* EN: Observe both painted SVG thumbs and require each drag to move the drawing.
 * RU: По отрисованным бегункам SVG проверить, что каждое перетаскивание двигает рисунок. */
static void inspect_maximized_vector(SDL_Renderer *renderer)
{
    ScrollbarRun track = scrollbar_run(SCROLL_TRACK, 0);
    ScrollbarRun horizontal = scrollbar_run(SCROLL_THUMB, 0);
    ScrollbarRun vertical = scrollbar_run(SCROLL_THUMB, 1);
    switch (scroll_phase)
    {
        case ScrollVectorReady:
            /* The initial SVG rail sits above the background source editor's track.
             * Начальная полоса SVG находится выше полосы фонового редактора исходника. */
            if (track.length > 50 && track.y < 400 && test_title_at(renderer, 200, 78))
            {
                scroll_phase = ScrollVectorMaximized;
                scroll_maximize(200, 84);
            }
            break;
        case ScrollVectorMaximized:
            if (track.length > 700 && test_title_at(renderer, 620, 61) &&
                ink_pixel(renderer, 828, 60) == 0x313439)
            {
                scroll_art_start = scrollbar_art();
                scroll_phase = ScrollVectorZoom;
                click(828, 60);
                vector_wheel(485, 295);
            }
            break;
        case ScrollVectorZoom:
            if (horizontal.length > 25 && vertical.length > 20)
            {
                scroll_art = scrollbar_art();
                scroll_previous = horizontal;
                scroll_phase = ScrollVectorHorizontal;
                scroll_drag(horizontal.x + horizontal.length / 2, horizontal.y + 2, track.x + 2, horizontal.y + 2);
            }
            break;
        case ScrollVectorHorizontal:
            if (horizontal.length > 25 && horizontal.x < scroll_previous.x && scrollbar_art() != scroll_art)
            {
                ScrollbarRun rail = scrollbar_run(SCROLL_TRACK, 1);
                puts("PASS maximized SVG moved horizontally with the SDL thumb drag");
                scroll_art = scrollbar_art();
                scroll_previous = vertical;
                scroll_phase = ScrollVectorVertical;
                scroll_drag(vertical.x + 2, vertical.y + vertical.length / 2, vertical.x + 2, rail.y + 2);
            }
            break;
        case ScrollVectorVertical:
            /* The scene palette covers the upper end of the vertical track.
             * Панель сцены закрывает верхний край вертикальной полосы. */
            if (vertical.length > 20 && vertical.y + vertical.length < scroll_previous.y + scroll_previous.length &&
                scrollbar_art() != scroll_art)
            {
                puts("PASS maximized SVG moved vertically with the SDL thumb drag");
                scroll_phase = ScrollVectorReset;
                click(849, 65);
            }
            break;
        case ScrollVectorReset:
            if (!horizontal.length && !vertical.length && scrollbar_art() == scroll_art_start)
            {
                puts("PASS maximized SVG reset restored its original viewport");
                scrollbar_finish();
            }
            break;
        default:
            break;
    }
}


/* EN: Read the fixed window once per presented frame and advance the selected scenario.
 * RU: Считать окно один раз за показанный кадр и продвинуть выбранный сценарий. */
static void inspect_maximized_scroll(SDL_Renderer *renderer)
{
    SDL_Rect screen = {0, 0, SCROLL_WIDTH, SCROLL_HEIGHT};
    if (scroll_phase == ScrollIdle || scroll_phase == ScrollFinished)
    {
        return;
    }
    if (SDL_RenderReadPixels(renderer, &screen, SDL_PIXELFORMAT_RGB888,
                             scroll_frame, SCROLL_WIDTH * (int)sizeof(Uint32)) != 0)
    {
        fprintf(stderr, "scrollbar capture: %s\n", SDL_GetError());
        exit(2);
    }
    if (scroll_phase < ScrollVectorReady)
    {
        inspect_maximized_shell(renderer);
    }
    else
    {
        inspect_maximized_vector(renderer);
    }
}
