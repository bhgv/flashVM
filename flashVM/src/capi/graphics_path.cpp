/* Copyright (c) 2026 bhgv
 * EN: Backend-independent bounded GraphicsPath decoder.
 * RU: Независимый от графического backend ограниченный декодер GraphicsPath.
 */
#include "flashvm/graphics_path.h"
#include "path_geometry_constants.h"
#include <new>
#include <cmath>

namespace
{
struct OwnedPath
{
    FVM_Path *value;
    OwnedPath() : value(0) {}
    ~OwnedPath() { fvm_path_destroy(value); }
private:
    OwnedPath(const OwnedPath &);
    OwnedPath &operator=(const OwnedPath &);
};

bool coordinate(double value)
{
    return std::fabs(value) <= FVM_PATH_GEOMETRY_MAX_COORDINATE;
}

/* EN: Return the command's consumed pair count and output verb.
 * RU: Вернуть число потребляемых пар и выходную команду. */
bool decode(long command, unsigned int version, FVM_PathVerb &verb,
            unsigned int &pairs, unsigned int &ignored)
{
    ignored = 0;
    switch (command)
    {
        case FVM_GRAPHICS_PATH_MOVE_TO:
            verb = FVM_PATH_MOVE;
            pairs = 1;
            return true;
        case FVM_GRAPHICS_PATH_LINE_TO:
            verb = FVM_PATH_LINE;
            pairs = 1;
            return true;
        case FVM_GRAPHICS_PATH_CURVE_TO:
            verb = FVM_PATH_QUADRATIC;
            pairs = 2;
            return true;
        case FVM_GRAPHICS_PATH_WIDE_MOVE_TO:
        case FVM_GRAPHICS_PATH_WIDE_LINE_TO:
            verb = command == FVM_GRAPHICS_PATH_WIDE_MOVE_TO ? FVM_PATH_MOVE : FVM_PATH_LINE;
            pairs = 2;
            ignored = 1;
            return true;
        case FVM_GRAPHICS_PATH_CUBIC_CURVE_TO:
            verb = FVM_PATH_CUBIC;
            pairs = 3;
            return version >= 13;
        default:
            return false;
    }
}
}


/* EN/RU: See graphics_path.h. / См. graphics_path.h. */
extern "C" FVM_Result fvm_graphics_path_build(const long *commands, size_t command_count,
                                               const double *coordinates, size_t coordinate_count,
                                               double pen_x, double pen_y, unsigned int swf_version,
                                               FVM_Path **out)
try
{
    if (!out || (!commands && command_count) || (!coordinates && coordinate_count) ||
        command_count > FVM_GRAPHICS_PATH_MAX_COMMANDS ||
        coordinate_count > FVM_GRAPHICS_PATH_MAX_COORDINATES ||
        !coordinate(pen_x) || !coordinate(pen_y))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (swf_version < 10)
    {
        return FVM_UNSUPPORTED;
    }
    OwnedPath destination;
    FVM_Result result = fvm_path_create(&destination.value);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t cursor = 0;
    bool started = false;
    for (size_t i = 0; i < command_count; ++i)
    {
        const long selector = commands[i];
        if (selector == FVM_GRAPHICS_PATH_NO_OP)
        {
            continue;
        }
        FVM_PathCommand command = {};
        unsigned int pairs = 0, ignored = 0;
        if (!decode(selector, swf_version, command.verb, pairs, ignored))
        {
            return selector == FVM_GRAPHICS_PATH_CUBIC_CURVE_TO && swf_version < 13 ?
                FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        }
        if (coordinate_count - cursor < pairs * 2)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (unsigned int j = ignored; j < pairs; ++j)
        {
            const double x = coordinates[cursor + j * 2], y = coordinates[cursor + j * 2 + 1];
            if (!coordinate(x) || !coordinate(y))
            {
                return FVM_INVALID_ARGUMENT;
            }
            command.x[j - ignored] = x;
            command.y[j - ignored] = y;
        }
        cursor += pairs * 2;
        if (!started && command.verb != FVM_PATH_MOVE)
        {
            FVM_PathCommand initial = {};
            initial.verb = FVM_PATH_MOVE;
            initial.x[0] = pen_x;
            initial.y[0] = pen_y;
            result = fvm_path_add(destination.value, &initial);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        started = true;
        result = fvm_path_add(destination.value, &command);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (cursor != coordinate_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = destination.value;
    destination.value = 0;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}


/* EN/RU: See graphics_path.h. / См. graphics_path.h. */
extern "C" FVM_Result fvm_graphics_path_validate_command(long selector,
    const double *coordinates, size_t coordinate_count, unsigned int swf_version)
{
    if (!coordinates && coordinate_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (swf_version < 10)
    {
        return FVM_UNSUPPORTED;
    }
    if (selector == FVM_GRAPHICS_PATH_NO_OP)
    {
        return coordinate_count ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    FVM_PathVerb verb;
    unsigned int pairs = 0, ignored = 0;
    if (!decode(selector, swf_version, verb, pairs, ignored))
    {
        return selector == FVM_GRAPHICS_PATH_CUBIC_CURVE_TO && swf_version < 13 ?
            FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
    }
    if (coordinate_count != pairs * 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = ignored * 2; i < pairs * 2; ++i)
    {
        if (!coordinate(coordinates[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}
