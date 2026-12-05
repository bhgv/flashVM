/* Copyright (c) 2026 bhgv
 * EN: Move, scale and fade one MovieClip over a desktop and two retained shelves.
 * RU: Сдвиг, масштаб и прозрачность MovieClip над рабочим столом и двумя полками.
 */
#define CLUTTER_DISABLE_DEPRECATION_WARNINGS 1 /* Use the selected fork's texture actor API. */
#include "layer_view.h"
#include "flashvm/gc.h"
#include "flashvm/mouse.h"
#include "flashvm/standard.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DESKTOP_WIDTH 640U  /* Fixed stage width in logical pixels. */
#define DESKTOP_HEIGHT 360U /* Fixed stage height in logical pixels. */
#define SHELF_WIDTH 52U     /* Width of each fixed rail. */
#define WINDOW_WIDTH 220U   /* Local reusable texture width. */
#define WINDOW_HEIGHT 148U  /* Local reusable texture height. */
#define DESKTOP_DEPTH 0U    /* Backmost actor. */
#define LEFT_DEPTH 10U      /* Left rail over the desktop. */
#define RIGHT_DEPTH 20U     /* Right rail over the desktop. */
#define WINDOW_DEPTH 30U    /* Floating actor over the rails. */
#define ZOOM_STEP 1.125     /* Scale multiplier for one scroll notch. */
#define ZOOM_MIN 0.5        /* Lower interactive scale bound. */
#define ZOOM_MAX 2.0        /* Upper interactive scale bound. */
#define INITIAL_X 145        /* Initial floating window origin. */
#define INITIAL_Y 88         /* Initial floating window origin. */
#define SMOKE_DELAY_MS 80U   /* Give Clutter a turn to allocate and paint the stage. */
#define SMOKE_BLEND_RED_MIN 40  /* Window header raises red above the desktop's value. */
#define SMOKE_BLEND_RED_MAX 110 /* The half-alpha header stays below its opaque red value. */


/* [GC:] EN: Keep the stage's scene on the main thread, with root pinned in the VM.
 * RU: Держать сцену в главном потоке, закрепив корень в VM. */
typedef struct Desktop
{
    FVM_Context *context; /* Owned by main, borrowed by native event callbacks. */
    FVM_Object *root;     /* Pinned owner of all attached clips. */
    FVM_Object *window;   /* Borrowed from root for local pose updates. */
    LayerView view;       /* Clutter presentation and retained pixel ownership. */
    FVM_Affine pose;      /* Window position and scale in stage coordinates. */
    double grab_x;        /* Horizontal grab offset in stage pixels. */
    double grab_y;        /* Vertical grab offset in stage pixels. */
    FVM_Result status;    /* Last operation status returned by the event callback. */
    int dragging;        /* True between the primary press and release on a window. */
    unsigned smoke_step; /* Number of completed steps in the bounded smoke run. */
    guint source;        /* Active smoke timer, or zero. */
} Desktop;


/* EN: Set one numeric property on a borrowed clip. / RU: Установить числовое поле клипа. */
static FVM_Result number(FVM_Context *context, FVM_Object *clip, const char *name, double value)
{
    FVM_Value property;                      /* The object copies the value immediately. */
    fvm_value_number(&property, value);
    return fvm_object_set(context, clip, name, &property);
}


/* EN: Draw one rectangle with the same MovieClip commands available to ActionScript.
 * RU: Нарисовать прямоугольник теми же командами MovieClip, что доступны в ActionScript. */
static FVM_Result rectangle(FVM_Context *context, FVM_Object *clip, double x, double y,
    double width, double height, unsigned long rgb)
{
    const unsigned points[][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {0, 0}}; /* Unit contour including closure. */
    FVM_Value args[2], out;                                                 /* Borrowed call arguments, reused per point. */
    FVM_Result result;                                                       /* Stop at the first VM error. */
    unsigned i;                                                              /* Index of the next contour point. */
    fvm_value_number(args, (double)rgb);
    result = fvm_object_call(context, clip, "beginFill", 1, args, &out); /* Fill is recorded in this MovieClip. */
    for (i = 0; result == FVM_OK && i < sizeof(points) / sizeof(points[0]); ++i)
    {
        fvm_value_number(args, x + width * points[i][0]);
        fvm_value_number(args + 1, y + height * points[i][1]);
        result = fvm_object_call(context, clip, i ? "lineTo" : "moveTo", 2, args, &out);
    }
    return result == FVM_OK ? fvm_object_call(context, clip, "endFill", 0, NULL, &out) : result;
}


/* [GC:] EN: Attach a clip retained by the root and declare its local texture rectangle.
 * RU: Добавить клип, удерживаемый корнем, и задать локальный прямоугольник текстуры. */
static FVM_Result panel(Desktop *desktop, const char *name, unsigned depth, unsigned width, unsigned height,
    unsigned long color, FVM_Object **out)
{
    FVM_Value args[2], result; /* Return value holds the attached object until assigned below. */
    FVM_Result status;         /* Propagate the first setup error. */
    fvm_value_string(args, name);
    fvm_value_number(args + 1, depth);
    status = fvm_object_call(desktop->context, desktop->root, "createEmptyMovieClip", 2, args, &result);
    if (status != FVM_OK || result.type != FVM_VALUE_OBJECT)
    {
        return status == FVM_OK ? FVM_ERROR : status;
    }
    *out = result.object; /* Root now retains this clip. */
    status = number(desktop->context, *out, "hostLayerWidth", width);
    if (status == FVM_OK)
    {
        status = number(desktop->context, *out, "hostLayerHeight", height);
    }
    if (status == FVM_OK)
    {
        status = rectangle(desktop->context, *out, 0, 0, width, height, color);
    }
    return status;
}


/* EN: Assemble two fixed rails plus a movable panel over the desktop.
 * RU: Собрать две неподвижные полки и подвижное окно поверх рабочего стола. */
static FVM_Result make_scene(Desktop *desktop)
{
    FVM_Object *background, *left, *right; /* Borrow the attached clips from the scene root. */
    FVM_Context *context = desktop->context;
    if (panel(desktop, "background", DESKTOP_DEPTH, DESKTOP_WIDTH, DESKTOP_HEIGHT, 0x15233aUL, &background) != FVM_OK ||
        panel(desktop, "leftShelf", LEFT_DEPTH, SHELF_WIDTH, DESKTOP_HEIGHT, 0x263855UL, &left) != FVM_OK ||
        panel(desktop, "rightShelf", RIGHT_DEPTH, SHELF_WIDTH, DESKTOP_HEIGHT, 0x263855UL, &right) != FVM_OK ||
        number(context, right, "_x", DESKTOP_WIDTH - SHELF_WIDTH) != FVM_OK ||
        rectangle(context, left, 12, 24, 28, 28, 0x55bdb2UL) != FVM_OK ||
        rectangle(context, left, 12, 64, 28, 28, 0x788be7UL) != FVM_OK ||
        rectangle(context, right, 12, 24, 28, 28, 0x788be7UL) != FVM_OK ||
        panel(desktop, "window", WINDOW_DEPTH, WINDOW_WIDTH, WINDOW_HEIGHT, 0xd7e2f5UL, &desktop->window) != FVM_OK ||
        rectangle(context, desktop->window, 0, 0, WINDOW_WIDTH, 32, 0x785ee8UL) != FVM_OK ||
        rectangle(context, desktop->window, 16, 54, 166, 12, 0x7388acUL) != FVM_OK ||
        rectangle(context, desktop->window, 16, 78, 124, 9, 0x9cadc9UL) != FVM_OK ||
        rectangle(context, desktop->window, 16, 112, 80, 16, 0x55bdb2UL) != FVM_OK ||
        number(context, desktop->window, "hostLayerOpacity", 84) != FVM_OK)
    {
        return FVM_ERROR; /* A partly built example is never shown. */
    }
    desktop->pose.xx = desktop->pose.yy = 1;
    desktop->pose.x0 = INITIAL_X;
    desktop->pose.y0 = INITIAL_Y;
    return fvm_movieclip_set_matrix(context, desktop->window, &desktop->pose);
}


/* EN: Ask FlashVM to test world coordinates against the window's current shape.
 * RU: Проверить координаты сцены относительно текущей формы окна в FlashVM. */
static int window_hit(Desktop *desktop, double x, double y)
{
    FVM_Value args[3], hit; /* Shape test uses the same authored transform as rendering. */
    fvm_value_number(args, x);
    fvm_value_number(args + 1, y);
    fvm_value_boolean(args + 2, 1);
    desktop->status = fvm_object_call(desktop->context, desktop->window, "hitTest", 3, args, &hit);
    return desktop->status == FVM_OK && hit.type == FVM_VALUE_BOOLEAN && hit.boolean;
}


/* EN: Transfer a new authored pose before presenting it to the native compositor.
 * RU: Записать новое преобразование Flash перед передачей композитору. */
static FVM_Result update(Desktop *desktop)
{
    const FVM_Result status = fvm_movieclip_set_matrix(desktop->context, desktop->window, &desktop->pose);
    return status == FVM_OK ? layer_view_present(&desktop->view, desktop->context, desktop->root) : status;
}


/* EN: Scale the window around the pointer while keeping the pixel under it fixed.
 * RU: Масштабировать окно вокруг указателя, сохранив пиксель под ним. */
static void zoom(Desktop *desktop, ClutterEvent *event)
{
    const ClutterScrollDirection direction = clutter_event_get_scroll_direction(event);
    gfloat x, y; /* Stage-space pivot taken from the same event as the scroll. */
    double next, factor; /* Clamped target scale and ratio to the existing scale. */
    if (desktop->dragging || (direction != CLUTTER_SCROLL_UP && direction != CLUTTER_SCROLL_DOWN))
    {
        return;
    }
    clutter_event_get_coords(event, &x, &y);
    if (!window_hit(desktop, x, y))
    {
        return;
    }
    next = direction == CLUTTER_SCROLL_UP ? desktop->pose.xx * ZOOM_STEP : desktop->pose.xx / ZOOM_STEP;
    next = next < ZOOM_MIN ? ZOOM_MIN : (next > ZOOM_MAX ? ZOOM_MAX : next);
    factor = next / desktop->pose.xx;
    desktop->pose.x0 = x - (x - desktop->pose.x0) * factor;
    desktop->pose.y0 = y - (y - desktop->pose.y0) * factor;
    desktop->pose.xx = desktop->pose.yy = next;
    desktop->status = update(desktop); /* A scale-only edit retains textures and local hit geometry. */
}


/* EN: Route primary-pointer events in stage pixels and drag the window after a hit.
 * RU: Передать события основной кнопки в координатах сцены и перетащить окно после попадания. */
static gboolean pointer(ClutterActor *stage, ClutterEvent *event, gpointer userdata)
{
    Desktop *desktop = (Desktop *)userdata;          /* Borrowed main-thread desktop. */
    FVM_MouseEventType type = FVM_MOUSE_EVENT_MOVE;  /* Motion is the normal case. */
    const ClutterEventType kind = clutter_event_type(event);
    gfloat x, y; /* The stage is fixed-size and coincides with FlashVM world space. */
    (void)stage;
    if (kind == CLUTTER_SCROLL)
    {
        zoom(desktop, event);
        if (desktop->status != FVM_OK)
        {
            clutter_main_quit();
        }
        return TRUE;
    }
    if (kind == CLUTTER_BUTTON_PRESS || kind == CLUTTER_BUTTON_RELEASE)
    {
        if (clutter_event_get_button(event) != 1)
        {
            return FALSE;
        }
        type = kind == CLUTTER_BUTTON_PRESS ? FVM_MOUSE_EVENT_DOWN : FVM_MOUSE_EVENT_UP;
    }
    else if (kind != CLUTTER_MOTION)
    {
        return FALSE;
    }
    clutter_event_get_coords(event, &x, &y);
    desktop->status = fvm_input_dispatch_mouse(desktop->context, type, (double)x, (double)y);
    if (desktop->status == FVM_OK && type == FVM_MOUSE_EVENT_DOWN)
    {
        desktop->dragging = window_hit(desktop, x, y);
        desktop->grab_x = x - desktop->pose.x0;
        desktop->grab_y = y - desktop->pose.y0;
    }
    if (desktop->status == FVM_OK && desktop->dragging && type == FVM_MOUSE_EVENT_MOVE)
    {
        desktop->pose.x0 = x - desktop->grab_x;
        desktop->pose.y0 = y - desktop->grab_y;
        desktop->status = update(desktop);
    }
    if (type == FVM_MOUSE_EVENT_UP)
    {
        desktop->dragging = 0;
    }
    if (desktop->status != FVM_OK)
    {
        clutter_main_quit(); /* Main owns cleanup even when an event fails. */
    }
    return TRUE;
}


/* EN: Quit after the user closes the stage; lifetime cleanup stays in main.
 * RU: Выйти после закрытия сцены. Ресурсы освобождает main. */
static gboolean close_stage(ClutterStage *stage, ClutterEvent *event, gpointer userdata)
{
    (void)stage;
    (void)event;
    (void)userdata;
    clutter_main_quit();
    return TRUE; /* Main destroys the stage once after callbacks return. */
}


/* EN: Move, scale and fade; check actor projection, hit testing and texture reuse.
 * RU: Сдвинуть, масштабировать и ослабить альфу. Проверить проекцию, попадание и кэш. */
static gboolean smoke(gpointer userdata)
{
    Desktop *desktop = (Desktop *)userdata; /* Owned for the entire main loop. */
    gfloat local_x, local_y;                 /* Coordinates recovered from the Clutter actor. */
    guchar *pixel;                           /* One borrowed-by-call, caller-owned readback pixel. */
    if (!desktop->smoke_step++)
    {
        desktop->pose.xx = desktop->pose.yy = 1.25;
        desktop->pose.x0 = 240;
        desktop->pose.y0 = 70;
        desktop->status = number(desktop->context, desktop->window, "hostLayerOpacity", 50);
        if (desktop->status == FVM_OK)
        {
            desktop->status = update(desktop);
        }
        if (desktop->status == FVM_OK)
        {
            return TRUE; /* Let Clutter allocate/repaint with the new transform. */
        }
    }
    if (desktop->status == FVM_OK && desktop->view.uploads != 4)
    {
        desktop->status = FVM_ERROR; /* A full-frame fallback or extra upload fails the smoke check. */
    }
    if (desktop->status == FVM_OK)
    {
        const gboolean point = clutter_actor_transform_stage_point(desktop->view.actors[3], 265, 90, &local_x, &local_y);
        pixel = clutter_stage_read_pixels(CLUTTER_STAGE(desktop->view.stage), 265, 90, 1, 1);
        if (!point || fabs(local_x - 20) > 0.1 || fabs(local_y - 16) > 0.1 ||
            !window_hit(desktop, 265, 90) || window_hit(desktop, 160, 110) || !pixel ||
            pixel[0] < SMOKE_BLEND_RED_MIN || pixel[0] > SMOKE_BLEND_RED_MAX)
        {
            desktop->status = FVM_ERROR;
        }
        g_free(pixel);
    }
    if (desktop->status == FVM_OK)
    {
        puts("PASS four actor textures, zero repeat uploads, transformed hit and blended pixel");
    }
    desktop->source = 0; /* This timer is removed by returning FALSE. */
    clutter_main_quit();
    return FALSE;
}


/* EN: Keep the VM and Clutter on the main thread and release all owned objects.
 * RU: Выполнять VM и Clutter в главном потоке, освободить все ресурсы. */
int main(int argc, char **argv)
{
    const int run_smoke = argc == 2 && !strcmp(argv[1], "--smoke"); /* No interactive loop in tests. */
    Desktop desktop;             /* Live until every native callback has returned. */
    FVM_Runtime *runtime = NULL; /* Main owns runtimes and contexts in that order. */
    FVM_Config config;           /* Default VM configuration. */
    ClutterActor *stage = NULL;  /* Main destroys the stage and its texture children. */
    memset(&desktop, 0, sizeof(desktop));
    if (run_smoke)
    {
        argc = 1; /* Do not pass an application switch to Clutter's option parser. */
    }
    if (clutter_init(&argc, &argv) != CLUTTER_INIT_SUCCESS)
    {
        return EXIT_FAILURE;
    }
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &desktop.context) != FVM_OK || fvm_standard_install(desktop.context) != FVM_OK ||
        fvm_movieclip_create(desktop.context, "stage", 1, &desktop.root) != FVM_OK ||
        fvm_gc_pin(desktop.context, desktop.root) != FVM_OK || make_scene(&desktop) != FVM_OK)
    {
        desktop.status = FVM_ERROR; /* A partial root only needs the normal context cleanup. */
    }
    if (desktop.status == FVM_OK)
    {
        stage = clutter_stage_new();
        clutter_stage_set_title(CLUTTER_STAGE(stage), "FlashVM | MovieClip layers");
        clutter_actor_set_size(stage, DESKTOP_WIDTH, DESKTOP_HEIGHT);
        clutter_actor_set_clip_to_allocation(stage, TRUE);
        clutter_stage_set_user_resizable(CLUTTER_STAGE(stage), FALSE);
        desktop.status = layer_view_init(&desktop.view, stage, DESKTOP_WIDTH, DESKTOP_HEIGHT);
    }
    if (desktop.status == FVM_OK)
    {
        desktop.status = layer_view_present(&desktop.view, desktop.context, desktop.root);
    }
    if (desktop.status == FVM_OK)
    {
        g_signal_connect(stage, "event", G_CALLBACK(pointer), &desktop);
        g_signal_connect(stage, "delete-event", G_CALLBACK(close_stage), &desktop);
        clutter_actor_show(stage);
        if (run_smoke)
        {
            desktop.source = g_timeout_add(SMOKE_DELAY_MS, smoke, &desktop);
        }
        clutter_main(); /* Native events and VM work share this owner thread. */
    }
    if (desktop.source)
    {
        g_source_remove(desktop.source);
    }
    if (stage)
    {
        clutter_actor_destroy(stage); /* Dispose native textures while the GUI owner lives. */
    }
    layer_view_release(&desktop.view);
    if (desktop.context)
    {
        fvm_context_destroy(desktop.context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return desktop.status == FVM_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
