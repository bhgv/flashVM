/* Copyright (c) 2026 bhgv
 * EN: Verify local pixels while the fixture's own Dis child cannot send a scene.
 * RU: Проверить локальные пиксели, пока дочерний Dis теста не может прислать сцену.
 */
#include <signal.h>
#include <unistd.h>

#define SWEEP_FINISHED 11U   /* Both strokes have been sent to the document. */
#define SWEEP_OPEN_STEPS 46U /* Gentle alternating turns yielding a multi-fragment contour. */
#define INK_MOTION_COUNT 201U /* Enough samples to span more than one stroke fragment. */
#define INK_FINISHED 14U      /* Tool changes, history and width clicks have been shown. */

static pid_t ink_dis;        /* Verified child in this fixture's process group. */
static unsigned ink_phase;  /* Zero until requested; nonzero tracks presented transitions. */
static unsigned ink_steps;  /* Samples posted after the second stroke becomes visible. */
static Uint32 ink_time;     /* SDL timestamp of the test stroke press. */
static Uint32 ink_elapsed;  /* Deterministic input clock for the saved contour. */
static Uint64 ink_posted;   /* Monotonic counter immediately before the pending SDL motion. */
static Uint64 ink_latency[INK_MOTION_COUNT]; /* Counter deltas through the renderer on the owner. */
static unsigned sweep_phase; /* Closed sweep, Undo, Redo, open sweep, then save. */
static Uint32 sweep_time;    /* Explicit SDL time at the current test stroke's press. */
static unsigned sweep_step;  /* Last sample posted for the second, open sweep. */


/* EN: Resume the child on normal completion or an explicit fixture failure.
 * RU: Возобновить дочерний Dis при завершении или явной ошибке теста. */
static void resume_ink_dis(void)
{
    if (ink_dis > 1)
    {
        kill(ink_dis, SIGCONT);
    }
}


/* EN: Borrow the SDL renderer and sample one pixel from its pending frame.
 * RU: Прочитать пиксель готовящегося кадра из заимствованного SDL-рендерера. */
static unsigned ink_pixel(SDL_Renderer *renderer, int x, int y)
{
    SDL_Rect pixel = {x, y, 1, 1};
    unsigned char rgb[3];
    if (SDL_RenderReadPixels(renderer, &pixel, SDL_PIXELFORMAT_RGB24, rgb, sizeof(rgb)) != 0)
    {
        fprintf(stderr, "paired ink capture: %s\n", SDL_GetError());
        exit(2);
    }
    return ((unsigned)rgb[0] << 16) | ((unsigned)rgb[1] << 8) | rgb[2];
}


/* EN: Queue a pointer event at a prescribed elapsed time, including wrap.
 * SDL_PushEvent would replace the timestamp with the current clock reading.
 * RU: Поставить событие указателя с заданным временем, включая переполнение.
 * SDL_PushEvent заменил бы время текущим значением часов. */
static void timed_pointer(Uint32 start, Uint32 type, Uint32 elapsed, int x, int y)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.common.timestamp = start + elapsed;
    if (type == SDL_MOUSEMOTION)
    {
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = y;
    }
    else
    {
        event.button.button = BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = y;
    }
    if (SDL_PeepEvents(&event, 1, SDL_ADDEVENT, type, type) != 1)
    {
        fprintf(stderr, "paired timed pointer event: %s\n", SDL_GetError());
        exit(2);
    }
}


/* EN: Queue exactly one motion and track real latency independently of its gesture time.
 * RU: Передать одно движение и измерить реальную задержку отдельно от времени жеста. */
static void ink_motion(int x, int y)
{
    ink_elapsed += 16;
    ink_posted = SDL_GetPerformanceCounter();
    timed_pointer(ink_time, SDL_MOUSEMOTION, ink_elapsed, x, y);
}


/* EN: Start a fixture stroke with a fixed elapsed-time origin.
 * RU: Начать тестовый штрих с фиксированным началом отсчёта. */
static void ink_press(int x, int y)
{
    ink_time = SDL_GetTicks();
    ink_elapsed = 0;
    timed_pointer(ink_time, SDL_MOUSEBUTTONDOWN, 0, x, y);
}


/* EN: Save each motion's latency in microseconds for the test runner.
 * RU: Сохранить задержку каждого движения в микросекундах для сценария проверки. */
static void report_ink_latency(void)
{
    FILE *report = fopen("paired-ink-latency.txt", "w");
    double microseconds = 1000000.0 / (double)SDL_GetPerformanceFrequency();
    unsigned i;
    if (!report)
    {
        perror("paired ink latency");
        exit(2);
    }
    for (i = 0; i < ink_steps; ++i)
    {
        fprintf(report, "%.0f\n", (double)ink_latency[i] * microseconds);
    }
    if (fclose(report) != 0)
    {
        perror("paired ink latency");
        exit(2);
    }
}


/* EN: Read and validate the test's own Dis child before any process signals.
 * RU: Проверить дочерний процесс Dis, прежде чем посылать ему сигналы. */
static pid_t fixture_dis_pid(void)
{
    FILE *identity = fopen("paired-ink-dis.pid", "r");
    int pid = 0;
    if (!identity || fscanf(identity, "%d", &pid) != 1 || pid <= 1 || getpgid(pid) != getpgrp())
    {
        fputs("paired ink fixture: missing Dis child\n", stderr);
        exit(2);
    }
    fclose(identity);
    return pid;
}


/* EN: Open the test SVG and retain the verified Dis child for the preview test.
 * RU: Открыть SVG и запомнить проверенный процесс для теста предпросмотра. */
static void local_ink_burst(void)
{
    ink_dis = fixture_dis_pid();
    atexit(resume_ink_dis);
    ink_phase = 1;
    open_vector();
}


/* EN: Suspend only the verified fixture child. The player still owns SDL input.
 * RU: Приостановить только проверенный дочерний процесс. Ввод SDL остаётся у плеера. */
static void suspend_ink_dis(void)
{
    if (kill(ink_dis, SIGSTOP) != 0)
    {
        perror("paired ink stop");
        exit(2);
    }
}


/* EN: Set the brush width with sixteen clicks on one real palette button,
 * then preview a short stroke at y=490 without saving it.
 * RU: Изменить ширину шестнадцатью щелчками по кнопке палитры
 * и показать короткий мазок на y=490 без сохранения. */
static void preview_brush_width(int button_y)
{
    unsigned at;
    for (at = 0; at < 16; ++at)
    {
        click(120, button_y);
    }
    ink_press(235, 490);
    ink_motion(276, 490);
}


/* EN: Cancel the current preview and release its captured SDL pointer.
 * RU: Отменить текущий предпросмотр и отпустить захваченный указатель SDL. */
static void cancel_width_preview(void)
{
    key(SDL_KEYDOWN, SDLK_ESCAPE, KMOD_NONE);
    timed_pointer(ink_time, SDL_MOUSEBUTTONUP, ink_elapsed + 16, 276, 490);
}


/* EN: Inspect real displayed pixels before release. Cancel the first gesture
 * while Dis is suspended. Send the second only after more than one wire batch
 * of distinct motions has been presented by FlashVM alone.
 * RU: Проверить показанные пиксели до отпускания. Отменить первый жест при
 * остановленном Dis. Отправить второй, когда FlashVM покажет больше одного
 * фрагмента отдельных движений. */
static void inspect_ink_frame(SDL_Renderer *renderer)
{
    SDL_Event event;
    if (ink_phase == 1 && ink_pixel(renderer, 200, 462) == 0xe04444)
    {
        suspend_ink_dis();
        ink_phase = 2;
        ink_press(235, 490);
        ink_motion(276, 490);
    }
    else if (ink_phase == 2 && ink_pixel(renderer, 255, 490) == 0x245ac4)
    {
        ink_phase = 3;
        key(SDL_KEYDOWN, SDLK_ESCAPE, KMOD_NONE);
    }
    else if (ink_phase == 3 && ink_pixel(renderer, 255, 490) == 0xffffff)
    {
        ink_phase = 4;
        resume_ink_dis();
        puts("PASS local ink drew and canceled while Dis was suspended");
        timed_pointer(ink_time, SDL_MOUSEBUTTONUP, ink_elapsed + 16, 276, 490);
        ink_press(235, 518);
        ink_motion(276, 518);
    }
    else if (ink_phase == 4 && ink_pixel(renderer, 255, 518) == 0x245ac4)
    {
        suspend_ink_dis();
        ink_phase = 5;
        ink_motion(277, 518);
    }
    else if (ink_phase == 5)
    {
        ink_latency[ink_steps++] = SDL_GetPerformanceCounter() - ink_posted;
        if (ink_steps < INK_MOTION_COUNT)
        {
            ink_motion(277 + ink_steps % 101, 518 + 5 * (ink_steps / 101));
        }
        else
        {
            ink_phase = 6;
            report_ink_latency();
            puts("PASS 201 local ink motions before release");
            timed_pointer(ink_time, SDL_MOUSEBUTTONUP, ink_elapsed + 16, 382, 523);
            ink_posted = SDL_GetPerformanceCounter();
            click(113, 515); /* Node tool in the SVG pane. */
        }
    }
    else if (ink_phase == 6 && ink_pixel(renderer, 123, 516) == 0xaed4f2)
    {
        double milliseconds = 1000.0 * (SDL_GetPerformanceCounter() - ink_posted) / SDL_GetPerformanceFrequency();
        FILE *latency = fopen("paired-ink-tool.txt", "w");
        if (latency)
        {
            fprintf(latency, "%.2f\n", milliseconds);
            fclose(latency);
        }
        puts("PASS SVG toolbar changed after release with Dis suspended");
        ink_phase = 7;
        key(SDL_KEYDOWN, SDLK_b, KMOD_NONE);
        shortcut(SDLK_z);
    }
    else if (ink_phase == 7 && ink_pixel(renderer, 255, 518) == 0xffffff)
    {
        ink_phase = 8;
        shortcut(SDLK_y);
    }
    else if (ink_phase == 8 && ink_pixel(renderer, 255, 518) == 0x245ac4)
    {
        puts("PASS AS committed, undid and restored vector ink with Dis suspended");
        ink_phase = 10;
        preview_brush_width(577); /* + in the left palette. */
    }
    else if (ink_phase == 10 && ink_pixel(renderer, 255, 492) == 0x245ac4)
    {
        puts("PASS SVG plus button widened the live brush with Dis suspended");
        ink_phase = 11;
        cancel_width_preview();
    }
    else if (ink_phase == 11 && ink_pixel(renderer, 255, 490) == 0xffffff)
    {
        ink_phase = 12;
        preview_brush_width(561); /* - in the left palette. */
    }
    else if (ink_phase == 12 && ink_pixel(renderer, 255, 490) == 0x245ac4 &&
             ink_pixel(renderer, 255, 492) == 0xffffff)
    {
        puts("PASS SVG minus button narrowed the live brush with Dis suspended");
        ink_phase = 13;
        cancel_width_preview();
    }
    else if (ink_phase == 13 && ink_pixel(renderer, 255, 490) == 0xffffff)
    {
        ink_phase = INK_FINISHED;
        resume_ink_dis();
        shortcut(SDLK_s);
        memset(&event, 0, sizeof(event));
        event.type = SDL_QUIT;
        post(&event);
    }
}


/* EN: Open the blank SVG before injecting any samples of the closed stroke.
 * RU: Открыть пустой SVG до передачи точек замкнутого мазка. */
static void sweep_burst(void)
{
    sweep_phase = 1;
    open_vector();
}


/* EN: Advance an open sweep only after the previous point was presented.
 * RU: Продвинуть открытый мазок только после показа предыдущей точки. */
static void advance_open_sweep(SDL_Renderer *renderer)
{
    const int x = 170 + 5 * (int)sweep_step;
    const int y = 556 + 4 * (int)(sweep_step % 2);
    if (ink_pixel(renderer, x, y) != 0x245ac4)
    {
        return;
    }
    if (sweep_step < SWEEP_OPEN_STEPS)
    {
        ++sweep_step;
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 50 * sweep_step, 170 + 5 * (int)sweep_step,
            556 + 4 * (int)(sweep_step % 2));
    }
    else
    {
        SDL_Event quit;
        sweep_phase = SWEEP_FINISHED;
        timed_pointer(sweep_time, SDL_MOUSEBUTTONUP, 50 * (sweep_step + 1), x, y);
        shortcut(SDLK_s);
        memset(&quit, 0, sizeof(quit));
        quit.type = SDL_QUIT;
        post(&quit);
    }
}


/* EN: Verify the jittered loop and its history before sending a long open sweep.
 * RU: Проверить петлю с подрагиваниями и её историю перед длинным открытым мазком. */
static void inspect_sweep_frame(SDL_Renderer *renderer)
{
    if (sweep_phase == 1 && ink_pixel(renderer, 220, 490) == 0xffffff &&
        ink_pixel(renderer, 285, 448) == 0xffffff)
    {
        sweep_phase = 2;
        text("++++++++");
        sweep_time = (Uint32)-20;
        timed_pointer(sweep_time, SDL_MOUSEBUTTONDOWN, 0, 160, 448);
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 39, 204, 477);
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 40, 285, 448);
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 50, 287, 446);
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 60, 283, 450);
    }
    else if (sweep_phase == 2 && ink_pixel(renderer, 282, 448) == 0x245ac4)
    {
        sweep_phase = 3;
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 100, 285, 540);
    }
    else if (sweep_phase == 3 && ink_pixel(renderer, 285, 490) == 0x245ac4)
    {
        sweep_phase = 4;
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 160, 160, 540);
    }
    else if (sweep_phase == 4 && ink_pixel(renderer, 220, 540) == 0x245ac4)
    {
        sweep_phase = 5;
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 220, 160, 448);
    }
    else if (sweep_phase == 5 && ink_pixel(renderer, 160, 490) == 0x245ac4)
    {
        sweep_phase = 6;
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 269, 210, 470);
    }
    else if (sweep_phase == 6 && ink_pixel(renderer, 210, 470) == 0x245ac4)
    {
        sweep_phase = 7;
        timed_pointer(sweep_time, SDL_MOUSEBUTTONUP, 270, 160, 448);
    }
    else if (sweep_phase == 7 && ink_pixel(renderer, 220, 540) == 0x245ac4 &&
        ink_pixel(renderer, 210, 470) == 0xffffff)
    {
        sweep_phase = 8;
        shortcut(SDLK_z);
    }
    else if (sweep_phase == 8 && ink_pixel(renderer, 220, 540) == 0xffffff)
    {
        sweep_phase = 9;
        shortcut(SDLK_y);
    }
    else if (sweep_phase == 9 && ink_pixel(renderer, 220, 540) == 0x245ac4)
    {
        sweep_phase = 10;
        puts("PASS one Undo and Redo for the smoothed brush stroke");
        sweep_time = SDL_GetTicks();
        timed_pointer(sweep_time, SDL_MOUSEBUTTONDOWN, 0, 170, 556);
        sweep_step = 1;
        timed_pointer(sweep_time, SDL_MOUSEMOTION, 50, 175, 560);
    }
    else if (sweep_phase == 10)
    {
        advance_open_sweep(renderer);
    }
}


#include "paired-sdl-drag.inc"
#include "paired-sdl-brush-curves.inc"
#include "paired-sdl-object-id.inc"
#include "paired-sdl-scene.inc"
#include "paired-sdl-key-retime.inc"
#include "paired-sdl-scene-onion.inc"
#include "paired-sdl-movie-timing.inc"


#include "paired-sdl-palette.inc"


/* EN: Observe a moved control before releasing it, then persist that edit.
 * RU: Увидеть сдвинутую ручку до отпускания, затем сохранить правку. */
static void inspect_dense_node(SDL_Renderer *renderer)
{
    SDL_Event event;
    if (dense_node_phase == 1 && ink_pixel(renderer, 123, 516) == 0xaed4f2)
    {
        dense_node_phase = 2;
        timed_pointer(ink_time, SDL_MOUSEBUTTONDOWN, 0, 166, 420);
        timed_pointer(ink_time, SDL_MOUSEMOTION, 16, 178, 432);
    }
    else if (dense_node_phase == 2 && ink_pixel(renderer, 178, 432) == 0x2765c7)
    {
        dense_node_phase = 3;
        puts("PASS dense node handle moved before release");
        timed_pointer(ink_time, SDL_MOUSEBUTTONUP, 32, 178, 432);
        shortcut(SDLK_s);
        memset(&event, 0, sizeof(event));
        event.type = SDL_QUIT;
        post(&event);
    }
}


/* EN: Read the actual renderer before present, then forward the host operation.
 * RU: Прочитать настоящий растр перед показом и передать вызов SDL. */
#include "paired-sdl-chrome.inc"
#include "paired-sdl-editor.inc"
#include "paired-sdl-shell.inc"
#include "paired-sdl-tutorial.inc"

void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present_real)(SDL_Renderer *); /* Resolved once on the SDL owner. */
    if (!present_real)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present_real, &symbol, sizeof(present_real));
        if (!present_real)
        {
            exit(2);
        }
    }
    if (!desktop_ready && test_title_at(renderer, 200, 78))
    {
        desktop_ready = 1;
    }
    if (ink_phase && ink_phase < INK_FINISHED)
    {
        inspect_ink_frame(renderer);
    }
    if (dense_node_phase && dense_node_phase < 3)
    {
        inspect_dense_node(renderer);
    }
    if (sweep_phase && sweep_phase < SWEEP_FINISHED)
    {
        inspect_sweep_frame(renderer);
    }
    if (brush_gesture)
    {
        inspect_brush_curves(renderer);
    }
    inspect_drag_frame(renderer);
    inspect_files_menu(renderer);
    inspect_object_id(renderer);
    inspect_scene_palette(renderer);
    inspect_scene_drag(renderer);
    inspect_scene_timeline(renderer);
    inspect_scene_key_retime(renderer);
    inspect_scene_onion(renderer);
    inspect_scene_movie_timing(renderer);
    inspect_scene_movie(renderer);
    inspect_local_chrome(renderer);
    inspect_local_editor(renderer);
    inspect_local_shell(renderer);
    inspect_tutorials(renderer);
    present_real(renderer);
    advance_files_menu();
}
