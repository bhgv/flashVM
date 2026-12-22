/* Copyright (c) 2026 bhgv
 * EN: Assemble SWF styles and connected contour edges.
 * RU: Собирать стили SWF и связанные рёбра контуров.
 */
#include "scene.h"
#include <math.h>
#include <string.h>


/* EN: Keep the current pen and contour origin on the integer twip grid.
 * RU: Хранить текущую точку и начало контура на целочисленной сетке твипов. */
typedef struct
{
    SceneBits bits; /* Bit cursor for the current contour. / Курсор текущего контура. */
    double x;       /* Pen X. / X пера. */
    double y;       /* Pen Y. / Y пера. */
    double sx;      /* Origin X. / X начала. */
    double sy;      /* Origin Y. / Y начала. */
    int filled;     /* One left fill style. / Один стиль заливки слева. */
    int stroked;    /* One line style. / Один стиль линии. */
    int styled;     /* Whether the first move has selected styles. / Включены ли стили. */
    int stroke_off; /* Implicit closure temporarily suppressed the stroke. / Обводка отключена при замыкании. */
} Pen;


/* EN: Round an absolute coordinate so shared knots stay equal on the SWF grid.
 * RU: Округлить абсолютную координату, сохраняя общие узлы на сетке SWF. */
static double twip(double value)
{
    return floor(value + 0.5);
}


/* EN: Add a straight edge in twips, subdividing spans wider than SWF allows.
 * RU: Добавить прямое ребро в твипах, разбив смещение при нехватке битов. */
static void line(Pen *pen, double x, double y)
{
    x = twip(x);
    y = twip(y);
    double dx = x - pen->x;
    double dy = y - pen->y;
    unsigned width = swl_scene_width(dx, dy, 0, 0);
    if (width > 17)
    {
        line(pen, pen->x + floor(dx / 2), pen->y + floor(dy / 2));
        line(pen, x, y);
    }
    else if (dx || dy)
    {
        swl_scene_put(&pen->bits, 3, 2);
        swl_scene_put(&pen->bits, width - 2, 4);
        swl_scene_put(&pen->bits, 1, 1);
        swl_scene_put(&pen->bits, (int32_t)dx, width);
        swl_scene_put(&pen->bits, (int32_t)dy, width);
    }
    pen->x = x;
    pen->y = y;
}


/* EN: Add a quadratic in twips. Split around the midpoint for large deltas.
 * RU: Добавить квадратичную дугу в твипах. Разбить большие смещения пополам. */
static void quadratic(Pen *pen, double x, double y, double cx, double cy)
{
    x = twip(x);
    y = twip(y);
    cx = twip(cx);
    cy = twip(cy);
    double a = cx - pen->x;
    double b = cy - pen->y;
    double c = x - cx;
    double d = y - cy;
    unsigned width = swl_scene_width(a, b, c, d);
    if (width > 17)
    {
        double left_x = (pen->x + cx) / 2;
        double left_y = (pen->y + cy) / 2;
        double right_x = (cx + x) / 2;
        double right_y = (cy + y) / 2;
        quadratic(pen, (left_x + right_x) / 2, (left_y + right_y) / 2, left_x, left_y);
        quadratic(pen, x, y, right_x, right_y);
    }
    else
    {
        swl_scene_put(&pen->bits, 2, 2);
        swl_scene_put(&pen->bits, width - 2, 4);
        swl_scene_put(&pen->bits, (int32_t)a, width);
        swl_scene_put(&pen->bits, (int32_t)b, width);
        swl_scene_put(&pen->bits, (int32_t)c, width);
        swl_scene_put(&pen->bits, (int32_t)d, width);
    }
    pen->x = x;
    pen->y = y;
}


/* EN: Sample a cubic at dyadic intervals from its third difference.
 * Coordinates in points are control1, control2, end, each in pixels.
 * RU: Выбирать части кубической кривой по третьей разности. В points
 * переданы две управляющие и конечная точки в пикселях. */
static void cubic(Pen *pen, const double points[6])
{
    double x0 = pen->x;
    double y0 = pen->y;
    double x1 = 20 * points[0];
    double y1 = 20 * points[1];
    double x2 = 20 * points[2];
    double y2 = 20 * points[3];
    double x3 = 20 * points[4];
    double y3 = 20 * points[5];
    double ax = x3 - 3 * x2 + 3 * x1 - x0;
    double ay = y3 - 3 * y2 + 3 * y1 - y0;
    double bx = 3 * (x2 - 2 * x1 + x0);
    double by = 3 * (y2 - 2 * y1 + y0);
    double cx = 3 * (x1 - x0);
    double cy = 3 * (y1 - y0);
    unsigned count = 1, at;
    double extent = fmax(fabs(ax), fabs(ay));
    while (extent > 16.0 * count * count * count)
    {
        count *= 2;
    }
    double step = 1.0 / count;
    for (at = 0; at < count && !pen->bits.body->failed; ++at)
    {
        double t = at * step;
        double end = (at + 1) * step;
        double px = x0 + t * (cx + t * (bx + t * ax));
        double py = y0 + t * (cy + t * (by + t * ay));
        double ex = x0 + end * (cx + end * (bx + end * ax));
        double ey = y0 + end * (cy + end * (by + end * ay));
        double dx = cx + t * (2 * bx + 3 * t * ax);
        double dy = cy + t * (2 * by + 3 * t * ay);
        double ux = cx + end * (2 * bx + 3 * end * ax);
        double uy = cy + end * (2 * by + 3 * end * ay);
        double qx = (px + ex) / 2 + step * (dx - ux) / 4;
        double qy = (py + ey) / 2 + step * (dy - uy) / 4;
        quadratic(pen, ex, ey, qx, qy);
    }
}


/* EN: Close a fill without introducing a stroke on SVG's implicit closing edge.
 * RU: Замкнуть область заливки, сохраняя обводку SVG разомкнутой. */
static void close_fill(Pen *pen)
{
    if (pen->styled && pen->filled && (pen->x != pen->sx || pen->y != pen->sy))
    {
        if (pen->stroked)
        {
            swl_scene_put(&pen->bits, 8, 6);
            swl_scene_put(&pen->bits, 0, 1);
            pen->stroke_off = 1;
        }
        line(pen, pen->sx, pen->sy);
    }
}


/* EN: Move the pen to a new contour at x,y and restore its selected styles.
 * RU: Перенести перо в начало контура x,y и восстановить выбранные стили. */
static void move(Pen *pen, double x, double y)
{
    close_fill(pen);
    x = twip(x);
    y = twip(y);
    int fill = !pen->styled && pen->filled;
    int stroke = pen->stroked && (!pen->styled || pen->stroke_off);
    unsigned width = swl_scene_width(x, y, 0, 0);
    swl_scene_put(&pen->bits, 1 + 4 * fill + 8 * stroke, 6);
    swl_scene_put(&pen->bits, width, 5);
    swl_scene_put(&pen->bits, (int32_t)x, width);
    swl_scene_put(&pen->bits, (int32_t)y, width);
    if (fill)
    {
        swl_scene_put(&pen->bits, 1, 1);
    }
    if (stroke)
    {
        swl_scene_put(&pen->bits, 1, 1);
    }
    pen->sx = pen->x = x;
    pen->sy = pen->y = y;
    pen->stroke_off = 0;
    pen->styled = 1;
}


/* EN: Read a contour range. With box, measure the control-point bounds;
 * with pen, write exactly the same checked commands to the shape body.
 * RU: Прочитать контуры. С box измерить рамку управляющих точек,
 * с pen упаковать те же проверенные команды в тело фигуры. */
static void path(SceneInput *input, double *box, Pen *pen)
{
    const char *verb;
    size_t size;
    int started = 0;
    while (!input->failed && swl_scene_token(input, &verb, &size) && size == 1)
    {
        if (*verb == ';' && started)
        {
            return;
        }
        if ((!started && *verb != 'M') || !*verb || !strchr("MLQCZ", *verb))
        {
            break;
        }
        int pairs = *verb == 'Z' ? 0 : *verb == 'Q' ? 2 : *verb == 'C' ? 3 : 1;
        double points[6] = {0};
        int i;
        for (i = 0; i < pairs; ++i)
        {
            double x = swl_scene_number(input);
            double y = swl_scene_number(input);
            if (fabs(x) > 1000000 || fabs(y) > 1000000)
            {
                input->failed = 1;
                return;
            }
            points[i * 2] = x;
            points[i * 2 + 1] = y;
            if (box)
            {
                box[0] = fmin(box[0], x);
                box[1] = fmin(box[1], y);
                box[2] = fmax(box[2], x);
                box[3] = fmax(box[3], y);
            }
        }
        if (pen)
        {
            switch (*verb)
            {
                case 'M':
                    move(pen, 20 * points[0], 20 * points[1]);
                    break;
                case 'L':
                    line(pen, 20 * points[0], 20 * points[1]);
                    break;
                case 'Q':
                    quadratic(pen, 20 * points[2], 20 * points[3], 20 * points[0], 20 * points[1]);
                    break;
                case 'C':
                    cubic(pen, points);
                    break;
                case 'Z':
                    line(pen, pen->sx, pen->sy);
                    break;
            }
            if (pen->bits.body->size > SWL_SCENE_MOVIE_LIMIT)
            {
                pen->bits.body->failed = 1;
            }
            if (pen->bits.body->failed)
            {
                break;
            }
        }
        started = 1;
    }
    input->failed = 1;
}


/* EN/RU: See swl.h for path and result ownership. / См. swl.h. */
int swl_scene_bounds(const void *bytes, size_t size, double box[4])
{
    if (!bytes || !size || size > SWL_SCENE_PLAN_LIMIT || !box)
    {
        return 0;
    }
    const char *text = bytes;
    SceneInput input = {text, text + size, 0};
    double measured[4] = {INFINITY, INFINITY, -INFINITY, -INFINITY};
    path(&input, measured, NULL);
    const char *trailing;
    size_t count;
    if (input.failed || swl_scene_token(&input, &trailing, &count))
    {
        return 0;
    }
    memcpy(box, measured, sizeof(measured));
    return 1;
}


/* EN: Append a packed RGB color and its opacity.
 * RU: Записать упакованный цвет RGB и его непрозрачность. */
static void rgba(Buffer *body, unsigned rgb, unsigned alpha)
{
    swl_byte(body, rgb >> 16);
    swl_byte(body, rgb >> 8);
    swl_byte(body, rgb);
    swl_byte(body, alpha);
}


/* EN: Encode one bitmap-backed rectangle. Read the bitmap ID and pixel size.
 * RU: Записать прямоугольник с растровой заливкой, прочитав ID и размеры. */
static void bitmap_shape(SceneInput *input, Buffer *body)
{
    int image = swl_scene_int(input, 1, 65535);
    int w = swl_scene_int(input, 1, 65535);
    int h = swl_scene_int(input, 1, 65535);
    double box[4] = {0, 0, w, h};
    const double matrix[6] = {20, 0, 0, 20, 0, 0};
    Pen pen = {{body, 0}, 0, 0, 0, 0, 1, 0, 0, 0};
    swl_scene_rect(body, box);
    swl_byte(body, 1);
    swl_byte(body, 65);
    swl_word(body, image);
    swl_scene_matrix(body, matrix);
    swl_byte(body, 0);
    swl_byte(body, 16);
    move(&pen, 0, 0);
    line(&pen, 20 * w, 0);
    line(&pen, 20 * w, 20 * h);
    line(&pen, 0, 20 * h);
    line(&pen, 0, 0);
    swl_scene_put(&pen.bits, 0, 6);
}


/* EN: Read one shape, bounding box, fill/line styles and edges. Keep the
 * bounds scan separate from emission so no intermediate point array is needed.
 * RU: Прочитать фигуру, рамку, заливку, обводку и рёбра. Два прохода
 * позволяют обойтись без промежуточного массива точек. */
void swl_scene_shape(SceneInput *input, Buffer *body, char code)
{
    swl_word(body, swl_scene_int(input, 1, 65535));
    if (code == 'B')
    {
        bitmap_shape(input, body);
        return;
    }
    int fill = swl_scene_int(input, -1, 0xffffff);
    int alpha = swl_scene_int(input, 0, 255);
    int gradient = swl_scene_int(input, -1, 0xffffff);
    int stroke = swl_scene_int(input, -1, 0xffffff);
    int opacity = swl_scene_int(input, 0, 255);
    double width = swl_scene_number(input);
    double box[4] = {INFINITY, INFINITY, -INFINITY, -INFINITY};
    SceneInput scan = *input;
    path(&scan, box, NULL);
    if (scan.failed || width < 0 || width * 20 > 65535)
    {
        input->failed = 1;
        return;
    }
    double padded[4] = {box[0] - width / 2, box[1] - width / 2,
                        box[2] + width / 2, box[3] + width / 2};
    swl_scene_rect(body, stroke < 0 ? box : padded);
    if (code == 'W')
    {
        swl_scene_rect(body, box);
        /* UsesFillWindingRule, with normal scaling when a stroke is present. */
        swl_byte(body, 4 | (stroke >= 0));
    }
    swl_byte(body, fill >= 0);
    if (fill >= 0)
    {
        if (gradient >= 0)
        {
            const double matrix[6] = {fmax(1, box[2] - box[0]) * 20 / 32768, 0, 0, 1,
                                      (box[0] + box[2]) / 2, (box[1] + box[3]) / 2};
            swl_byte(body, 16);
            swl_scene_matrix(body, matrix);
            swl_byte(body, 2);
            swl_byte(body, 0);
            rgba(body, fill, alpha);
            swl_byte(body, 255);
            rgba(body, gradient, alpha);
        }
        else
        {
            swl_byte(body, 0);
            rgba(body, fill, alpha);
        }
    }
    swl_byte(body, stroke >= 0);
    if (stroke >= 0)
    {
        swl_word(body, (unsigned)(20 * width));
        if (code == 'W')
        {
            /* Default LINESTYLE2 round caps and joins. / Круглые торцы и соединения. */
            swl_word(body, 0);
        }
        rgba(body, stroke, opacity);
    }
    swl_byte(body, 16 * (fill >= 0) + (stroke >= 0));
    Pen pen = {{body, 0}, 0, 0, 0, 0, fill >= 0, stroke >= 0, 0, 0};
    path(input, NULL, &pen);
    close_fill(&pen);
    swl_scene_put(&pen.bits, 0, 6);
}
