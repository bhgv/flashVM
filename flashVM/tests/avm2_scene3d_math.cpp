/* Copyright (c) 2026 bhgv
 * EN: Check mixed display hierarchies, perspective and local hit coordinates without a VM.
 * RU: Проверить смешанную иерархию сцены, перспективу и локальные координаты ввода без ВМ.
 */
#include "../src/avm2/scene3d_math.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
using namespace fvm_avm2;
const Scene3DCamera Camera = {320, 180, 400}; /* Off-origin projection center on a 640 by 360 stage. */
const Vector3DData Zero = {0, 0, 0, 0};       /* Local pivot at the origin. */
const Vector3DData AxisY = {0, 1, 0, 0};      /* Axis for tilting the local plane. */
const Vector3DData AxisZ = {0, 0, 1, 0};      /* Axis for spinning the parent. */
const Vector3DData Sentinel = {1, 2, 3, 4};   /* Detect writes on failed inverse mappings. */


/* EN: Compare all coefficients of two value matrices, allowing float composition error.
 * RU: Сравнить коэффициенты двух матриц с допуском на округление при умножении. */
bool equal(const Matrix3DData &first, const Matrix3DData &second)
{
    for (unsigned int i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
    {
        if (!(std::fabs(first.values[i] - second.values[i]) < 1e-5))
        {
            return false;
        }
    }
    return true;
}


/* EN: Round-trip one point of the local plane through world and the off-center camera.
 * RU: Проверить прямое и обратное отображения точки плоскости через world и смещённую камеру. */
bool round_trip(const Matrix3DData &world, const Vector3DData &point)
{
    double x, y;
    Vector3DData result = Sentinel;
    return scene3d_project(world, Camera, point, x, y) &&
        scene3d_unproject(world, Camera, x, y, result) &&
        result.near_equals(point, 1e-8, false) && result.w == 0;
}


/* EN: Compare a reflected, skewed 2D transform to its spatial embedding at zero depth.
 * RU: Сравнить отражение и скос в 2D с их пространственным представлением на нулевой глубине. */
bool affine()
{
    const FVM_Affine local = {2, -0.25, 0.5, -3, -12.5, 20.25};
    const Vector3DData point = {2.125, -17.25, 0, 31};
    const Matrix3DData world = scene3d_affine(local);
    const Vector3DData raised = {2.125, -17.25, 10.5, 31};
    double x, y, expected_x, expected_y;
    return fvm_affine_transform_point(&local, point.x, point.y, &expected_x, &expected_y) == FVM_OK &&
        scene3d_project(world, Camera, point, x, y) && x == expected_x && y == expected_y &&
        world.transform(raised, false).z == raised.z && round_trip(world, point);
}


/* EN: Check a fixed perspective reference, eye-plane rejection and a homogeneous fourth row.
 * RU: Проверить эталон перспективы, отсечение у глаза и четвёртую строку однородной матрицы. */
bool perspective()
{
    Matrix3DData world;
    const Vector3DData far_point = {520, 100, 400, 99};
    const Vector3DData at_eye = {520, 100, -400, 0};
    const Vector3DData behind = {520, 100, -401, 0};
    double x, y;
    if (!scene3d_project(world, Camera, far_point, x, y) || x != 420 || y != 140 ||
        scene3d_project(world, Camera, at_eye, x, y) ||
        scene3d_project(world, Camera, behind, x, y) || x != 420 || y != 140)
    {
        return false;
    }
    world.values[2] = 0.25f;
    world.values[3] = 0.125f;
    world.values[7] = -0.0625f;
    world.values[15] = 1.25f;
    const Vector3DData local = {8, 4, 0, 9};
    return scene3d_project(world, Camera, local, x, y) &&
        std::fabs(x - 9.6 / 2.005) < 1e-12 && std::fabs(y - 4.9 / 2.005) < 1e-12 &&
        round_trip(world, local);
}


/* EN: Apply local then parent then stage. Recover the local and sibling spaces by inverse composition.
 * RU: Применить местную, родительскую и сценическую матрицы. Восстановить местную и соседнюю системы. */
bool hierarchy()
{
    const FVM_Affine child = {2, 0, 0, 3, 10, -4};
    const Matrix3DData local = scene3d_affine(child);
    const Vector3DData offset = {320, 180, 400, 0};
    const Vector3DData input = {1, 2, 0, 0};
    Matrix3DData parent;
    parent.rotate(90, AxisZ, Zero, false);
    parent.translate(offset, false);
    const Matrix3DData world = scene3d_world(parent, local);
    double x, y;
    Matrix3DData relative;
    if (!scene3d_project(world, Camera, input, x, y) || x != 319 || y != 186 ||
        !round_trip(world, input) || !scene3d_relative(world, parent, relative) || !equal(relative, local))
    {
        return false;
    }
    const FVM_Affine stage = {2, 0, 0, 1, -320, 20};
    const Matrix3DData root = scene3d_affine(stage);
    const Matrix3DData nested = scene3d_world(root, world);
    const Matrix3DData ancestor = scene3d_world(root, parent);
    const FVM_Affine sibling = {1, 0, 0, 1, 3, 5};
    Matrix3DData target = scene3d_world(ancestor, scene3d_affine(sibling));
    const Vector3DData sibling_point = {9, -3, 0, 1};
    return equal(nested, scene3d_world(ancestor, local)) &&
        scene3d_project(nested, Camera, input, x, y) && x == 318 && y == 196 &&
        round_trip(nested, input) && scene3d_relative(nested, target, target) &&
        target.transform(input, false).equals(sibling_point, true);
}


/* EN: Test inverse hit mapping on a tilted plane, including a ray whose intersection is behind the eye.
 * RU: Проверить обратное отображение ввода на наклонной плоскости и пересечение за глазом. */
bool tilted()
{
    const Vector3DData center = {Camera.x, Camera.y, 0, 0};
    Matrix3DData world;
    world.rotate(60, AxisY, Zero, false);
    world.translate(center, false);
    for (int i = -10; i <= 10; ++i)
    {
        for (int j = -8; j <= 8; ++j)
        {
            const Vector3DData point = {i * 43.25, j * 7.5, 0, 0};
            if (!round_trip(world, point))
            {
                return false;
            }
        }
    }
    Vector3DData inside, outside;
    if (!scene3d_unproject(world, Camera, 360, 185, inside) ||
        !scene3d_unproject(world, Camera, 400, 185, outside) ||
        !(inside.x > 0 && inside.x < 100 && inside.y > 0 && inside.y < 10 && outside.x > 100))
    {
        return false;
    }
    const Vector3DData hidden = {600, 0, 0, 0};
    double x = 1, y = 2;
    Vector3DData hit = Sentinel;
    return !scene3d_project(world, Camera, hidden, x, y) && x == 1 && y == 2 &&
        !scene3d_unproject(world, Camera, -700, Camera.y, hit) && hit.equals(Sentinel, true);
}


/* EN: Accept a collapsed depth or uniform reduction, reject singular targets and edge-on planes.
 * RU: Допустить сжатие глубины и равномерное уменьшение, исключить вырождение и боковой вид ребра. */
bool singular()
{
    Matrix3DData world;
    const Vector3DData point = {-2.25, 3.75, 0, 0};
    world.values[10] = 0;
    Matrix3DData output;
    output.set_position(Sentinel);
    const Matrix3DData before = output;
    if (!round_trip(world, point) || scene3d_relative(Matrix3DData(), world, output) ||
        !equal(output, before))
    {
        return false;
    }
    world.values[0] = -1e-18f;
    world.values[5] = 1e-18f;
    if (!round_trip(world, point))
    {
        return false;
    }
    world.values[0] = 0;
    Vector3DData result = Sentinel;
    if (scene3d_unproject(world, Camera, 0, 0, result))
    {
        return false;
    }
    const Vector3DData center = {Camera.x, Camera.y, 0, 0};
    Matrix3DData edge;
    edge.rotate(90, AxisY, Zero, false);
    edge.translate(center, false);
    if (scene3d_unproject(edge, Camera, Camera.x, Camera.y, result) ||
        scene3d_unproject(edge, Camera, Camera.x + 0.125, Camera.y, result) ||
        scene3d_unproject(edge, Camera, 10, Camera.y, result) || !result.equals(Sentinel, true))
    {
        return false;
    }
    edge.values[12] += 40;
    return round_trip(edge, point);
}


/* EN: Invalid cameras, points and matrices must preserve the caller's previous results.
 * RU: При неверной камере, точке или матрице сохранить прежние результаты вызывающего кода. */
bool invalid()
{
    Matrix3DData world;
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Scene3DCamera invalid_cameras[] = {{0, 0, 0}, {0, 0, -1}, {nan, 0, 1}, {0, inf, 1}, {0, 0, inf}};
    double x = 7, y = -2;
    Vector3DData result = Sentinel;
    for (unsigned int i = 0; i < sizeof(invalid_cameras) / sizeof(invalid_cameras[0]); ++i)
    {
        if (scene3d_project(world, invalid_cameras[i], Zero, x, y) ||
            scene3d_unproject(world, invalid_cameras[i], 0, 0, result))
        {
            return false;
        }
    }
    const Vector3DData bad = {nan, 0, 0, 0};
    if (scene3d_project(world, Camera, bad, x, y) || scene3d_project(world, Camera, Zero, x, x) ||
        scene3d_unproject(world, Camera, inf, 0, result) || scene3d_unproject(world, Camera, 0, nan, result))
    {
        return false;
    }
    world.values[12] = std::numeric_limits<float>::infinity();
    Matrix3DData target;
    return !scene3d_project(world, Camera, Zero, x, y) && !scene3d_unproject(world, Camera, 0, 0, result) &&
        x == 7 && y == -2 && result.equals(Sentinel, true) &&
        !scene3d_relative(world, target, target) && equal(target, Matrix3DData());
}
}


/* EN: Report the first failing display math contract, returning zero on complete success.
 * RU: Назвать первую ошибку геометрии сцены, вернуть ноль при успехе всех проверок. */
int main()
{
    if (!affine())
    {
        std::fprintf(stderr, "Scene3D 2D embedding failed\n");
        return 1;
    }
    if (!perspective())
    {
        std::fprintf(stderr, "Scene3D projection failed\n");
        return 1;
    }
    if (!hierarchy())
    {
        std::fprintf(stderr, "Scene3D parent or sibling transform failed\n");
        return 1;
    }
    if (!tilted())
    {
        std::fprintf(stderr, "Scene3D tilted plane hit coordinates failed\n");
        return 1;
    }
    if (!singular())
    {
        std::fprintf(stderr, "Scene3D singular or edge-on plane failed\n");
        return 1;
    }
    if (!invalid())
    {
        std::fprintf(stderr, "Scene3D invalid input policy failed\n");
        return 1;
    }
    return 0;
}
