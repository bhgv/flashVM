/* Copyright (c) 2026 bhgv
 * EN: Decode typed graphics commands and preserve output on failure.
 * RU: Декодировать графические команды и проверить атомарность ошибок.
 */
#include "flashvm/graphics_path.h"
#include <cstdio>
#include <limits>

namespace
{
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "graphics path: %s\n", description);
    }
    return good;
}
}


int main()
{
    const long commands[] = {0, 2, 4, 5, 3, 6}, invalid[] = {99};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double coordinates[] = {5, 6, nan, nan, 10, 20, -8, 999, 30, 40,
        31, 41, 32, 42, 33, 43, 34, 44, 35, 45};
    FVM_Path *path = 0, *empty = 0;
    bool ok = check(fvm_graphics_path_build(commands, 6, coordinates, 20, 1, 2, 13, &path) == FVM_OK &&
        fvm_path_count(path) == 6, "implicit move, wide, quadratic and cubic");
    const FVM_PathVerb verbs[] = {FVM_PATH_MOVE, FVM_PATH_LINE, FVM_PATH_MOVE,
        FVM_PATH_LINE, FVM_PATH_QUADRATIC, FVM_PATH_CUBIC};
    const double x[] = {1, 5, 10, 30, 31, 33}, y[] = {2, 6, 20, 40, 41, 43};
    for (size_t i = 0; ok && i < 6; ++i)
    {
        FVM_PathCommand c;
        ok = check(fvm_path_get(path, i, &c) == FVM_OK &&
            c.verb == verbs[i] && c.x[0] == x[i] && c.y[0] == y[i] &&
            (i < 4 || (c.x[1] == x[i] + 1 && c.y[1] == y[i] + 1)) &&
            (i != 5 || (c.x[2] == 35 && c.y[2] == 45)), "command coordinates");
    }
    FVM_Path *sentinel = path;
    ok = ok && check(fvm_graphics_path_build(commands, 6, coordinates, 20, 1, 2, 10, &sentinel) == FVM_UNSUPPORTED &&
        sentinel == path &&
        fvm_graphics_path_build(commands, 5, coordinates, 14, 1, 2, 9, &sentinel) == FVM_UNSUPPORTED &&
        sentinel == path &&
        fvm_graphics_path_build(commands, 5, coordinates, 13, 1, 2, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == path &&
        fvm_graphics_path_build(commands, 5, coordinates, 15, 1, 2, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == path &&
        fvm_graphics_path_build(invalid, 1, 0, 0, 1, 2, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == path &&
        fvm_graphics_path_build(0, 0, 0, 0, 1, 2, 10, &empty) == FVM_OK &&
        fvm_path_count(empty) == 0, "version, strict lengths, malformed and empty inputs");
    fvm_path_destroy(empty);
    fvm_path_destroy(path);
    return ok ? 0 : 1;
}
