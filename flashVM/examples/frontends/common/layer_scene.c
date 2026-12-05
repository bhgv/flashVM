/* Copyright (c) 2026 bhgv
 * EN: Construct one portable retained MovieClip scene for host demonstrations.
 * RU: Построить переносимую сцену слоёв MovieClip для демонстраций хостов.
 */
#include "layer_scene.h"
#include <string.h>

#define SHELF_WIDTH 52U     /* Width of each fixed rail. */
#define WINDOW_WIDTH 220U   /* Local reusable texture width. */
#define WINDOW_HEIGHT 148U  /* Local reusable texture height. */
#define DESKTOP_DEPTH 0U    /* Backmost actor. */
#define LEFT_DEPTH 10U      /* Left rail over the desktop. */
#define RIGHT_DEPTH 20U     /* Right rail over the desktop. */
#define WINDOW_DEPTH 30U    /* Floating actor over the rails. */
#define INITIAL_X 145        /* Initial floating window origin. */
#define INITIAL_Y 88         /* Initial floating window origin. */


/* EN: Set one numeric property on a borrowed clip. / RU: Установить числовое поле клипа. */
FVM_Result layer_scene_number(FVM_Context *context, FVM_Object *clip, const char *name, double value)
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
static FVM_Result panel(FVM_Context *context, FVM_Object *root, const char *name, unsigned depth, unsigned width, unsigned height,
    unsigned long color, FVM_Object **out)
{
    FVM_Value args[2], result; /* Return value holds the attached object until assigned below. */
    FVM_Result status;         /* Propagate the first setup error. */
    fvm_value_string(args, name);
    fvm_value_number(args + 1, depth);
    status = fvm_object_call(context, root, "createEmptyMovieClip", 2, args, &result);
    if (status != FVM_OK || result.type != FVM_VALUE_OBJECT)
    {
        return status == FVM_OK ? FVM_ERROR : status;
    }
    *out = result.object; /* Root now retains this clip. */
    status = layer_scene_number(context, *out, "hostLayerWidth", width);
    if (status == FVM_OK)
    {
        status = layer_scene_number(context, *out, "hostLayerHeight", height);
    }
    if (status == FVM_OK)
    {
        status = rectangle(context, *out, 0, 0, width, height, color);
    }
    return status;
}


/* EN: Assemble two fixed rails plus a movable panel over the desktop.
 * RU: Собрать две неподвижные полки и подвижное окно поверх рабочего стола. */
FVM_Result layer_scene_create(FVM_Context *context, FVM_Object *root, FVM_Object **window, FVM_Affine *pose)
{
    FVM_Object *background, *left, *right; /* Borrow the attached clips from the scene root. */
    if (panel(context, root, "background", DESKTOP_DEPTH, DESKTOP_WIDTH, DESKTOP_HEIGHT, 0x15233aUL, &background) != FVM_OK ||
        panel(context, root, "leftShelf", LEFT_DEPTH, SHELF_WIDTH, DESKTOP_HEIGHT, 0x263855UL, &left) != FVM_OK ||
        panel(context, root, "rightShelf", RIGHT_DEPTH, SHELF_WIDTH, DESKTOP_HEIGHT, 0x263855UL, &right) != FVM_OK ||
        layer_scene_number(context, right, "_x", DESKTOP_WIDTH - SHELF_WIDTH) != FVM_OK ||
        rectangle(context, left, 12, 24, 28, 28, 0x55bdb2UL) != FVM_OK ||
        rectangle(context, left, 12, 64, 28, 28, 0x788be7UL) != FVM_OK ||
        rectangle(context, right, 12, 24, 28, 28, 0x788be7UL) != FVM_OK ||
        panel(context, root, "window", WINDOW_DEPTH, WINDOW_WIDTH, WINDOW_HEIGHT, 0xd7e2f5UL, window) != FVM_OK ||
        rectangle(context, *window, 0, 0, WINDOW_WIDTH, 32, 0x785ee8UL) != FVM_OK ||
        rectangle(context, *window, 16, 54, 166, 12, 0x7388acUL) != FVM_OK ||
        rectangle(context, *window, 16, 78, 124, 9, 0x9cadc9UL) != FVM_OK ||
        rectangle(context, *window, 16, 112, 80, 16, 0x55bdb2UL) != FVM_OK ||
        layer_scene_number(context, *window, "hostLayerOpacity", 84) != FVM_OK)
    {
        return FVM_ERROR; /* A partly built example is never shown. */
    }
    memset(pose, 0, sizeof(*pose));
    pose->xx = pose->yy = 1;
    pose->x0 = INITIAL_X;
    pose->y0 = INITIAL_Y;
    return fvm_movieclip_set_matrix(context, *window, pose);
}
