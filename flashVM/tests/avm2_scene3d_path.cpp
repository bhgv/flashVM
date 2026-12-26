/* Copyright (c) 2026 bhgv
 * EN: Independent numeric tests for perspective-filled vector contours.
 * RU: Независимые числовые тесты перспективных контуров заливки.
 */
#include "flashvm/scene3d.h"
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
const FVM_Scene3DCamera Camera = {0, 0, 100};
const unsigned long Budget = FVM_SCENE3D_PROJECTED_PATH_MAX_WORK;

struct Path
{
    FVM_Path *value;
    Path() : value(0) {}
    ~Path() { fvm_path_destroy(value); }
private:
    Path(const Path &);
    Path &operator=(const Path &);
};


bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "scene3d fill path: %s\n", description);
    }
    return good;
}


bool near(double actual, double expected)
{
    return std::fabs(actual - expected) < 1e-8;
}


/* EN: Add a complete command with explicit control points.
 * RU: Добавить полную команду с явными контрольными точками. */
bool add(FVM_Path *path, FVM_PathVerb verb, double x = 0, double y = 0,
         double cx = 0, double cy = 0, double dx = 0, double dy = 0)
{
    FVM_PathCommand command = {};
    command.verb = verb;
    command.x[0] = x; command.y[0] = y;
    command.x[1] = cx; command.y[1] = cy;
    command.x[2] = dx; command.y[2] = dy;
    return fvm_path_add(path, &command) == FVM_OK;
}


bool rect(FVM_Path *path, double x0, double y0, double x1, double y1, bool closed)
{
    return add(path, FVM_PATH_MOVE, x0, y0) &&
        add(path, FVM_PATH_LINE, x1, y0) && add(path, FVM_PATH_LINE, x1, y1) &&
        add(path, FVM_PATH_LINE, x0, y1) && (!closed || add(path, FVM_PATH_CLOSE));
}


bool hit(const FVM_Path *path, double x, double y, int rule, int expected)
{
    int actual = -1;
    return fvm_path_hit_test(path, x, y, 0, rule, &actual) == FVM_OK && actual == expected;
}


/* EN: Analytic depth=x, screen=(1+2/x,y/x), including hidden geometry.
 * RU: Аналитически depth=x, сцена=(1+2/x,y/x), в том числе скрытая геометрия. */
bool rectangle()
{
    const FVM_Scene3DMatrix world = {{
        1, 0, 100, 0, 0, 1, 0, 0, 0, 0, 1, 0, 2, 0, -100, 1
    }};
    const FVM_PathBounds viewport = {0, -1, 3, 1};
    Path local, projected, hidden, empty;
    if (!check(fvm_path_create(&local.value) == FVM_OK &&
        rect(local.value, -1, -2, 4, 2, false) &&
        fvm_scene3d_project_fill_path(&world, &Camera, local.value, &viewport,
            0.5, 0.01, Budget, &projected.value) == FVM_OK, "project open rectangle"))
    {
        return false;
    }
    FVM_PathBounds bounds;
    if (!check(fvm_path_count(local.value) == 4 && fvm_path_count(projected.value) == 7 &&
        fvm_path_bounds(projected.value, &bounds) == FVM_OK &&
        near(bounds.x_min, 1.5) && near(bounds.x_max, 3) &&
        near(bounds.y_min, -1) && near(bounds.y_max, 1), "six vertices, immutable source"))
    {
        return false;
    }
    unsigned int comparisons = 0;
    for (int ix = 0; ix < 37; ++ix)
    {
        for (int iy = 0; iy < 23; ++iy)
        {
            const double x = 0.031 + ix * 0.079, y = -0.981 + iy * 0.087;
            const double a = 2 / (x - 1), b = y * a;
            if (std::fabs(x - 1.5) < 0.00001 || std::fabs(std::fabs(b) - 2) < 0.00001)
            {
                continue;
            }
            const int expected = x > 1 && a >= 0.5 && a <= 4 && std::fabs(b) <= 2;
            if (!check(hit(projected.value, x, y, 0, expected) &&
                hit(projected.value, x, y, 1, expected), "analytic clipped coverage"))
            {
                return false;
            }
            ++comparisons;
        }
    }
    std::printf("rectangle oracle: %u points\n", comparisons);
    return check(fvm_path_create(&hidden.value) == FVM_OK &&
        rect(hidden.value, -4, -2, -1, 2, true) &&
        fvm_scene3d_project_fill_path(&world, &Camera, hidden.value, &viewport,
            0.5, 0.01, Budget, &empty.value) == FVM_OK &&
        fvm_path_count(empty.value) == 0, "hidden rectangle is empty");
}


/* EN: Distance to one finite line segment, independent of path flattening.
 * RU: Расстояние до конечного отрезка, независимо от разбиения пути. */
double distance(double x, double y, double ax, double ay, double bx, double by)
{
    const double dx = bx - ax, dy = by - ay;
    const double length = dx * dx + dy * dy;
    double t = length > 0 ? ((x - ax) * dx + (y - ay) * dy) / length : 0;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    const double ex = x - ax - t * dx, ey = y - ay - t * dy;
    return std::sqrt(ex * ex + ey * ey);
}


/* EN: Measure against emitted straight edges, not the original path hit helper.
 * RU: Измерить по выданным прямым рёбрам, а не по исходному hit helper. */
double edge_distance(const FVM_Path *path, double x, double y)
{
    double best = std::numeric_limits<double>::max();
    double ax = 0, ay = 0, sx = 0, sy = 0;
    for (size_t i = 0; i < fvm_path_count(path); ++i)
    {
        FVM_PathCommand command;
        if (fvm_path_get(path, i, &command) != FVM_OK)
        {
            return best;
        }
        if (command.verb == FVM_PATH_MOVE)
        {
            ax = sx = command.x[0];
            ay = sy = command.y[0];
            continue;
        }
        const double bx = command.verb == FVM_PATH_CLOSE ? sx : command.x[0];
        const double by = command.verb == FVM_PATH_CLOSE ? sy : command.y[0];
        const double d = distance(x, y, ax, ay, bx, by);
        if (d < best) best = d;
        ax = bx; ay = by;
    }
    return best;
}


/* EN: Independent quadratic/cubic parametric samples, projected with an
 * analytic tilted matrix. Test winding including reflection and a hole.
 * RU: Независимые параметрические выборки квадратичной/кубической кривой
 * с аналитическим наклоном. Проверить обход, отражение и отверстие. */
bool curves()
{
    FVM_Scene3DMatrix world = {{
        1, 0, 5, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1
    }};
    const FVM_PathBounds viewport = {-25, -25, 25, 25};
    const double tolerance = 0.002;
    Path local;
    if (!check(fvm_path_create(&local.value) == FVM_OK &&
        add(local.value, FVM_PATH_MOVE, -5, 0) &&
        add(local.value, FVM_PATH_QUADRATIC, 0, -8, 5, 0) &&
        add(local.value, FVM_PATH_CUBIC, 7, 6, -7, 6, -5, 0) &&
        add(local.value, FVM_PATH_CLOSE) &&
        rect(local.value, -1, 1, 1, -1, true), "build quadratic cubic and reverse hole"))
    {
        return false;
    }
    unsigned int comparisons = 0;
    for (int reflection = 0; reflection < 2; ++reflection)
    {
        Path projected;
        const double sign = reflection ? -1 : 1;
        world.values[0] = static_cast<float>(sign);
        if (!check(fvm_scene3d_project_fill_path(&world, &Camera, local.value, &viewport,
            0.25, tolerance, Budget, &projected.value) == FVM_OK &&
            fvm_path_count(projected.value) > fvm_path_count(local.value), "flatten curved contours"))
        {
            return false;
        }
        for (unsigned int i = 0; i <= 500; ++i)
        {
            const double t = i / 500.0, s = 1 - t;
            const double qx = -5 * s * s + 5 * t * t, qy = -16 * s * t;
            const double cx = 5 * s * s * s + 21 * s * s * t - 21 * s * t * t - 5 * t * t * t;
            const double cy = 18 * s * t;
            const double qd = 1 + qx / 20, cd = 1 + cx / 20;
            if (!check(edge_distance(projected.value, sign * qx / qd, qy / qd) <= tolerance * 1.42 &&
                edge_distance(projected.value, sign * cx / cd, cy / cd) <= tolerance * 1.42,
                "projected Bezier accuracy"))
            {
                return false;
            }
            comparisons += 2;
        }
        if (!check(hit(projected.value, 0, 0, 0, 0) && hit(projected.value, 0, 0, 1, 0) &&
            hit(projected.value, 0, 2, 0, 1) && hit(projected.value, 0, 2, 1, 1),
            "nonzero/even-odd preserve hole under reflection"))
        {
            return false;
        }
    }
    std::printf("curve oracle: %u samples\n", comparisons);
    return true;
}


/* EN: Cross near/viewport boundaries with curved contours; validate every
 * emitted coordinate and atomic failures (including exhausted work).
 * RU: Пересечь near/viewport кривыми; проверить каждую координату и
 * атомарность ошибок, включая исчерпание работы. */
bool device()
{
    const FVM_Scene3DMatrix world = {{
        1, 0, 100, 0, 0, 1, 0, 0, 0, 0, 1, 0, 2, 0, -100, 1
    }};
    const FVM_Affine view = {2, 0, 0, 3, 7, 11};
    const FVM_PathBounds viewport = {7, 8, 13, 14};
    Path local, projected;
    FVM_PathBounds bounds;
    return check(fvm_path_create(&local.value) == FVM_OK &&
        rect(local.value, -1, -2, 4, 2, false) &&
        fvm_scene3d_project_fill_path_device(&world, &Camera, &view, local.value, &viewport,
            0.5, 0.01, Budget, &projected.value) == FVM_OK &&
        fvm_path_count(projected.value) == 7 &&
        fvm_path_bounds(projected.value, &bounds) == FVM_OK &&
        near(bounds.x_min, 10) && near(bounds.x_max, 13) &&
        near(bounds.y_min, 8) && near(bounds.y_max, 14) &&
        hit(projected.value, 11, 11, 0, 1) && hit(projected.value, 9.5, 11, 0, 0),
        "post-project affine and device-space clipping");
}


/* EN: Check malformed parameters and finite output.
 * RU: Проверить неверные параметры и конечность результата. */
bool limits()
{
    const FVM_Scene3DMatrix world = {{
        1, 0, 100, 0, 0, 1, 0, 0, 0, 0, 1, 0, 2, 0, -100, 1
    }};
    const FVM_PathBounds viewport = {0, -1, 3, 1};
    const FVM_PathBounds invalid = {0, -1, 0, 1};
    Path local, projected;
    if (!check(fvm_path_create(&local.value) == FVM_OK &&
        add(local.value, FVM_PATH_MOVE, -1, 0) &&
        add(local.value, FVM_PATH_QUADRATIC, 2, -5, 4, 0) &&
        add(local.value, FVM_PATH_CUBIC, 2, 4, 0, 3, -1, 0) &&
        fvm_scene3d_project_fill_path(&world, &Camera, local.value, &viewport,
            0.5, 0.001, Budget, &projected.value) == FVM_OK &&
        fvm_path_count(projected.value) > 3, "curves crossing eye and viewport"))
    {
        return false;
    }
    for (size_t i = 0; i < fvm_path_count(projected.value); ++i)
    {
        FVM_PathCommand c;
        if (!check(fvm_path_get(projected.value, i, &c) == FVM_OK &&
            (c.verb == FVM_PATH_CLOSE || ((c.verb == FVM_PATH_MOVE || c.verb == FVM_PATH_LINE) &&
            c.x[0] >= 0 && c.x[0] <= 3 && c.y[0] >= -1 && c.y[0] <= 1)), "bounded line output"))
        {
            return false;
        }
    }
    FVM_Path *sentinel = projected.value;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    return check(fvm_scene3d_project_fill_path(&world, &Camera, local.value, &viewport,
        0.5, 0.001, 1, &sentinel) == FVM_UNSUPPORTED && sentinel == projected.value &&
        fvm_scene3d_project_fill_path(&world, &Camera, local.value, &viewport,
        0.5, 0.001, Budget + 1, &sentinel) == FVM_INVALID_ARGUMENT && sentinel == projected.value &&
        fvm_scene3d_project_fill_path(&world, &Camera, local.value, &invalid,
        0.5, 0.001, Budget, &sentinel) == FVM_INVALID_ARGUMENT && sentinel == projected.value &&
        fvm_scene3d_project_fill_path(&world, &Camera, local.value, &viewport,
        0, 0.001, Budget, &sentinel) == FVM_INVALID_ARGUMENT && sentinel == projected.value &&
        fvm_scene3d_project_fill_path(&world, &Camera, local.value, &viewport,
        0.5, nan, Budget, &sentinel) == FVM_INVALID_ARGUMENT && sentinel == projected.value &&
        fvm_path_count(local.value) == 3, "invalid and exhausted work are atomic");
}

/* EN: Compare explicit independent segment coordinates, no fill closure.
 * RU: Сравнить независимые координаты отрезков, без замыкания заливки. */
bool centerline()
{
    const FVM_Scene3DMatrix world = {{
        1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1
    }};
    const FVM_Affine view = {1,0,0,1,0,0};
    const FVM_PathBounds box = {0,0,10,10};
    Path local, output, ring, closed, near_path, near_output;
    if (!check(fvm_path_create(&local.value) == FVM_OK &&
        add(local.value,FVM_PATH_MOVE,-5,2) && add(local.value,FVM_PATH_LINE,5,2) &&
        add(local.value,FVM_PATH_LINE,15,2) && add(local.value,FVM_PATH_LINE,15,8) &&
        add(local.value,FVM_PATH_LINE,5,8) && add(local.value,FVM_PATH_LINE,-5,8) &&
        fvm_scene3d_project_centerline_device(&world,&Camera,&view,local.value,&box,
            0.001,0.125,Budget,&output.value) == FVM_OK &&
        fvm_path_count(output.value) == 6, "two separate clipped open chains"))
    {
        return false;
    }
    const double xs[] = {0,5,10,10,5,0};
    const double ys[] = {2,2,2,8,8,8};
    for (unsigned i = 0; i < 6; ++i)
    {
        FVM_PathCommand cmd;
        if (!check(fvm_path_get(output.value,i,&cmd) == FVM_OK &&
            cmd.verb == (i == 0 || i == 3 ? FVM_PATH_MOVE : FVM_PATH_LINE) &&
            near(cmd.x[0],xs[i]) && near(cmd.y[0],ys[i]), "no boundary or closing edge"))
        {
            return false;
        }
    }
    if (!check(fvm_path_create(&ring.value) == FVM_OK &&
        rect(ring.value,2,2,8,8,true) &&
        fvm_scene3d_project_centerline_device(&world,&Camera,&view,ring.value,&box,
            0.001,0.125,Budget,&closed.value) == FVM_OK &&
        fvm_path_count(closed.value) == 5, "intact closed ring"))
    {
        return false;
    }
    FVM_PathCommand last;
    if (!check(fvm_path_get(closed.value,4,&last) == FVM_OK &&
        last.verb == FVM_PATH_CLOSE, "explicit close retained"))
    {
        return false;
    }
    const FVM_Scene3DMatrix tilted = {{
        1,0,100,0, 0,1,0,0, 0,0,1,0, 2,0,-100,1
    }};
    const FVM_PathBounds narrow = {0,-1,3,1};
    if (!check(fvm_path_create(&near_path.value) == FVM_OK &&
        add(near_path.value,FVM_PATH_MOVE,-1,0) &&
        add(near_path.value,FVM_PATH_LINE,4,0) &&
        fvm_scene3d_project_centerline_device(&tilted,&Camera,&view,near_path.value,&narrow,
            0.5,0.125,Budget,&near_output.value) == FVM_OK &&
        fvm_path_count(near_output.value) == 2, "clip before dividing through camera"))
    {
        return false;
    }
    FVM_PathCommand start, end;
    FVM_Path *sentinel = output.value;
    return check(fvm_path_get(near_output.value,0,&start) == FVM_OK &&
        fvm_path_get(near_output.value,1,&end) == FVM_OK &&
        near(start.x[0],3) && near(end.x[0],1.5) &&
        fvm_scene3d_project_centerline_device(&world,&Camera,&view,local.value,&box,
            0.001,0.125,1,&sentinel) == FVM_UNSUPPORTED && sentinel == output.value,
        "analytic endpoints and transactional work limit");
}


/* EN: Full viewport and query window generate identical point coverage for
 * straight screen strokes. Verify hidden geometry and unchanged error out.
 * RU: Полный viewport и окно запроса дают одинаковое покрытие прямых
 * экранных линий. Проверить скрытую геометрию и неизменный out при ошибке. */
bool screen_outline()
{
    const FVM_Scene3DMatrix world = {{
        1,0,1,0, 0,1,0,0, 0,0,1,0, 0,0,0,1
    }};
    const FVM_Affine view = {1,0,0,1,40,30};
    const FVM_PathBounds viewport = {0,0,128,80};
    const FVM_PathBounds query = {79,34,81,36};
    Path local, full, small, hair;
    if (!check(fvm_path_create(&local.value) == FVM_OK &&
        add(local.value,FVM_PATH_MOVE,0,0) && add(local.value,FVM_PATH_LINE,100,0) &&
        fvm_scene3d_screen_stroke_outline_device(&world,&Camera,&view,local.value,&viewport,
            12,1,1,0,3,&full.value) == FVM_OK &&
        fvm_scene3d_screen_stroke_outline_device(&world,&Camera,&view,local.value,&query,
            12,1,1,0,3,&small.value) == FVM_OK &&
        fvm_scene3d_screen_stroke_outline_device(&world,&Camera,&view,local.value,&viewport,
            1,1,1,0,3,&hair.value) == FVM_OK, "shared full and point outline"))
    {
        return false;
    }
    FVM_Path *sentinel = full.value;
    return check(hit(full.value,80,35,0,1) && hit(small.value,80,35,0,1) &&
        hit(full.value,80,37,0,0) && hit(small.value,80,37,0,0) &&
        hit(hair.value,80,30.2,0,1) && hit(hair.value,80,30.8,0,0) &&
        fvm_scene3d_screen_stroke_outline_device(&world,&Camera,&view,local.value,&viewport,
            -1,1,1,0,3,&sentinel) == FVM_INVALID_ARGUMENT && sentinel == full.value,
        "constant thickness, hairline and atomic failure");
}

}


int main()
{
    return rectangle() && curves() && device() && limits() && centerline() && screen_outline() ? 0 : 1;
}
