/* Copyright (c) 2026 bhgv
 * EN: Drive the AS3 brush Nodes toolbar and compare immutable geometry while Dis is stopped.
 * RU: Проверить панель узлов кисти AS3 и сравнить геометрию при остановленном Dis.
 */
#define _GNU_SOURCE
#include "paired-sdl-as3-input.h"
#include <dlfcn.h>
#include <unistd.h>

/* EN/RU: Brush fixture and local node bar / мазок и локальная панель узлов. */
enum { SheetX = 171, SheetY = 90, PointY = 206, Left = 184, BarX = 153, Cell = 31, BarY = 61 };


/* EN: Draw a real brush gesture after the runner pauses Dis.
 * RU: Нарисовать штатный мазок после остановки Dis. */
static Uint32 SDLCALL draw(Uint32 delay, void *unused)
{
    (void)unused;
    if (access("dis-paused", F_OK))
    {
        return delay;
    }
    SDL_Event event = {0};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.x = Left;
    event.button.y = PointY;
    post(&event);
    for (int sample = 1; sample < 19; ++sample)
    {
        event.type = SDL_MOUSEMOTION;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = Left + 12 * sample;
        event.motion.y = PointY + 7 * (sample % 5);
        post(&event);
    }
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_RELEASED;
    event.button.x = Left + 12 * 19;
    event.button.y = PointY + 7 * (19 % 5);
    post(&event);
    return 0;
}


/* EN: Sample the toolbar's real pointer target for one node operation.
 * RU: Нажать на штатную кнопку одной операции над узлами. */
static void node_button(int code)
{
    click(BarX + (code - 24) * Cell + Cell / 2, BarY);
}


/* EN: Request a fresh SVG clipboard snapshot from the current local selection.
 * RU: Запросить свежий снимок SVG текущего локального выделения. */
static void copy_outline(void)
{
    if (SDL_SetClipboardText("") != 0)
    {
        exit(2);
    }
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
}


/* EN: Retry the first selection from native input after the async fit can replace its preview.
 * RU: Повторить первое выделение штатным вводом после замены предпросмотра результатом расчёта. */
static Uint32 SDLCALL select_outline(Uint32 delay, void *unused)
{
    (void)delay;
    (void)unused;
    click(Left, PointY);
    chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    return 0;
}


/* EN: Parse only the application's bounded native clipboard path for the test.
 * RU: Разобрать ограниченный контур из нативного буфера IDE для проверки. */
typedef struct Outline {
    char verb[64]; /* EN/RU: Verbs in visual order / команды контура по порядку. */
    int x[64];     /* EN/RU: Anchor X on the sheet / координаты X узлов листа. */
    int y[64];     /* EN/RU: Anchor Y on the sheet / координаты Y узлов листа. */
    int count;    /* EN/RU: Parsed number of commands / число команд. */
    int cubics;   /* EN/RU: Explicit cubic spans / явные кубические сегменты. */
    int closed;   /* EN/RU: Number of explicit closings / число явных замыканий. */
} Outline;


/* EN: Decode the fixture's small path, returning zero until Copy has delivered it.
 * RU: Прочитать маленький контур теста. Вернуть ноль, пока Copy его не выдал. */
static int outline(const char *text, Outline *shape)
{
    const char *path = text ? strstr(text, " d=\"") : NULL;
    if (!path)
    {
        return 0;
    }
    path += 4;
    memset(shape, 0, sizeof(*shape));
    while (*path && *path != '"')
    {
        const char verb = *path++;
        int count = verb == 'C' ? 6 : verb == 'Z' ? 0 : 2;
        int coords[6];
        const int index = shape->count++;
        if (index >= 64 || (verb != 'C' && verb != 'L' && verb != 'M' && verb != 'Z'))
        {
            fputs("Unexpected brush path fixture\n", stderr);
            exit(2);
        }
        shape->verb[index] = verb;
        shape->cubics += verb == 'C';
        shape->closed += verb == 'Z';
        for (int i = 0; i < count; ++i)
        {
            char *end;
            coords[i] = (int)strtol(path, &end, 10);
            if (end == path)
            {
                exit(2);
            }
            path = end;
        }
        if (count)
        {
            shape->x[index] = coords[count - 2];
            shape->y[index] = coords[count - 1];
        }
        while (*path == ' ')
        {
            ++path;
        }
    }
    return shape->count > 0;
}


/* EN: Choose an interior, well-separated anchor with an outgoing cubic.
 * RU: Выбрать отдельный внутренний узел, за которым идёт кубика. */
static int interior(const Outline *shape)
{
    for (int i = 1; i + 1 < shape->count; ++i)
    {
        if (shape->verb[i + 1] == 'C' &&
            abs(shape->x[i] - shape->x[i - 1]) + abs(shape->y[i] - shape->y[i - 1]) > 12)
        {
            return i;
        }
    }
    fputs("No separated cubic anchor in the fitted fixture\n", stderr);
    exit(2);
}


/* EN: Select one anchor and optionally keep its coincident partner for Join.
 * RU: Выбрать узел, при необходимости оставив совпадающую опору для соединения. */
static void anchor(const Outline *shape, int index, int extend)
{
    SDL_Event ctrl = {0};
    if (extend)
    {
        ctrl.type = SDL_KEYDOWN;
        ctrl.key.state = SDL_PRESSED;
        ctrl.key.keysym.sym = SDLK_LCTRL;
        ctrl.key.keysym.scancode = SDL_SCANCODE_LCTRL;
        ctrl.key.keysym.mod = KMOD_LCTRL;
        post(&ctrl);
    }
    click(SheetX + (shape->x[index] + 2) / 4, SheetY + (shape->y[index] + 2) / 4);
    if (extend)
    {
        ctrl.type = SDL_KEYUP;
        ctrl.key.state = SDL_RELEASED;
        ctrl.key.keysym.mod = KMOD_NONE;
        post(&ctrl);
    }
}


/* EN: Look for a tangent digit only in the SVG attribute, outside the path coordinates.
 * RU: Искать тип узла только в атрибуте SVG, вне координат контура. */
static int mode_present(const char *text, char mode)
{
    const char *modes = strstr(text, "data-flashvm-joins=\"");
    if (!modes)
    {
        return 0;
    }
    modes += strlen("data-flashvm-joins=\"");
    return memchr(modes, mode, strcspn(modes, "\"")) != NULL;
}


/* EN: Retry explicit Save after resume until the updated SVG is visible on disk.
 * RU: Повторять явное сохранение после продолжения Dis до появления обновлённого SVG. */
static Uint32 SDLCALL save_and_close(Uint32 delay, void *data)
{
    char text[8192];
    if (access("dis-resumed", F_OK))
    {
        return delay;
    }
    FILE *source = fopen("Scene.svg", "r");
    if (source)
    {
        text[fread(text, 1, sizeof(text) - 1, source)] = '\0';
        fclose(source);
        if (mode_present(text, '2'))
        {
            SDL_Event event = {0};
            event.type = SDL_WINDOWEVENT;
            event.window.event = SDL_WINDOWEVENT_CLOSE;
            event.window.windowID = *(const Uint32 *)data;
            post(&event);
            return 0;
        }
    }
    chord(SDLK_s, SDL_SCANCODE_S, KMOD_CTRL);
    return delay;
}


/* EN: Fail at the first incorrect geometry receipt with the exact toolbar phase.
 * RU: Завершить тест при первом неверном контуре и указать этап панели. */
static void require_result(int ok, int phase, const char *text)
{
    if (!ok)
    {
        fprintf(stderr, "Draft node phase %d: unexpected SVG %s\n", phase, text);
        exit(2);
    }
}


/* EN: Match brush coverage near the first sample, including thin antialiased edges.
 * RU: Найти покрытие кисти у первого отсчёта, включая тонкие сглаженные границы. */
static int brush_visible(SDL_Renderer *renderer)
{
    for (int x = Left - 1; x <= Left + 1; ++x)
    {
        const unsigned color = pixel(renderer, x, PointY);
        if ((color >> 16) + 32 < (color & 255) && (color & 255) > 140)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Observe a completed edit through Copy while Dis is paused, then issue the next native command.
 * RU: Через Copy проверить правку при остановленном Dis, затем подать следующую штатную команду. */
void SDLCALL SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (SDLCALL *present)(SDL_Renderer *);
    static int phase, initial_count, initial_cubics;
    static Uint32 window_id;
    static Uint32 select_at;
    static char *added, *deleted;
    if (!present)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        memcpy(&present, &symbol, sizeof(present));
    }
    if (phase == 0 && pixel(renderer, 240, 138) == 0xe18437 && pixel(renderer, Left, PointY) == 0xffffff)
    {
        FILE *marker = fopen("table-ready", "w");
        require_result(marker && fclose(marker) == 0 && SDL_AddTimer(10, draw, NULL), phase, "cannot pause");
        ++phase;
    }
    else if (phase == 1 && brush_visible(renderer))
    {
        click(112, 54);
        click(Left, PointY);
        ++phase;
    }
    else if (phase == 2 && pixel(renderer, 102, 48) == 0xaed4f2)
    {
        select_at = SDL_GetTicks() + 150;
        require_result(SDL_AddTimer(150, select_outline, NULL) != 0, phase, "cannot select");
        ++phase;
    }
    else if (phase >= 3 && phase <= 15)
    {
        Outline shape;
        char *text = SDL_GetClipboardText();
        if (outline(text, &shape))
        {
            switch (phase)
            {
            case 3:
                initial_count = shape.count;
                initial_cubics = shape.cubics;
                click(135, 54);
                anchor(&shape, interior(&shape), 0);
                node_button(24);
                break;
            case 4:
                require_result(shape.count == initial_count + 1 && shape.cubics == initial_cubics + 1, phase, text);
                added = SDL_strdup(text);
                chord(SDLK_DELETE, SDL_SCANCODE_DELETE, KMOD_NONE);
                break;
            case 5:
                require_result(shape.count == initial_count && shape.closed == 1, phase, text);
                deleted = SDL_strdup(text);
                chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
                break;
            case 6:
                require_result(!strcmp(added, text), phase, text);
                chord(SDLK_y, SDL_SCANCODE_Y, KMOD_CTRL);
                break;
            case 7:
                require_result(!strcmp(deleted, text), phase, text);
                SDL_free(added);
                SDL_free(deleted);
                node_button(28);
                break;
            case 8:
                require_result(shape.cubics == initial_cubics - 1, phase, text);
                node_button(29);
                break;
            case 9:
                require_result(shape.cubics == initial_cubics, phase, text);
                node_button(31);
                break;
            case 10:
                require_result(mode_present(text, '1'), phase, text);
                node_button(32);
                break;
            case 11:
                require_result(mode_present(text, '2') && !mode_present(text, '1'), phase, text);
                node_button(30);
                break;
            case 12:
                require_result(!mode_present(text, '2'), phase, text);
                node_button(26);
                break;
            case 13:
                require_result(!shape.closed, phase, text);
                anchor(&shape, 0, 1);
                node_button(27);
                break;
            case 14:
                require_result(shape.closed == 1, phase, text);
                chord(SDLK_z, SDL_SCANCODE_Z, KMOD_CTRL);
                anchor(&shape, interior(&shape), 0);
                node_button(32);
                break;
            case 15:
                require_result(!shape.closed && mode_present(text, '2'), phase, text);
                puts("PASS AS3 applied all nine draft node commands and replayed the geometry with Dis stopped");
                fflush(stdout);
                FILE *expected = fopen("expected-draft.svg", "w");
                require_result(expected && fputs(text, expected) >= 0 && fclose(expected) == 0, phase, text);
                FILE *marker = fopen("table-shifted", "w");
                require_result(marker && fclose(marker) == 0, phase, text);
                window_id = SDL_GetWindowID(SDL_RenderGetWindow(renderer));
                require_result(SDL_AddTimer(250, save_and_close, &window_id) != 0, phase, text);
                break;
            }
            ++phase;
            if (phase <= 15)
            {
                copy_outline();
            }
        }
        else if (phase == 3 && SDL_TICKS_PASSED(SDL_GetTicks(), select_at))
        {
            select_at = SDL_GetTicks() + 150;
            require_result(SDL_AddTimer(150, select_outline, NULL) != 0, phase, "cannot select");
        }
        SDL_free(text);
    }
    present(renderer);
}
