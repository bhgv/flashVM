/* Copyright (c) 2026 bhgv
 * EN: Own ephemeral geometry summaries on private MovieClip command tables.
 * RU: Владеть временными геометрическими данными внутренних таблиц команд MovieClip.
 */
#include "movieclip_path_hull.hpp"
#include "../capi/path_geometry_constants.h"
#include "../core/runtime.hpp"
#include <algorithm>
#include <new>

namespace fvm_movieclip_path
{
namespace
{


/* EN: Retire a plain table's derived geometry. / RU: Освободить производные границы таблицы. */
void release_hull(void *pointer)
{
    delete static_cast<Hull *>(pointer);
}


/* EN: Identify native-only geometry by its release callback and ordinary table kind.
 * RU: Определить нативные границы по функции освобождения и типу обычной таблицы. */
Hull *owned_hull(const FVM_Object &commands)
{
    return commands.resource_kind == FVM_RESOURCE_PLAIN_OBJECT && commands.release_resource == release_hull ?
        static_cast<Hull *>(commands.resource) : 0;
}
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
Hull::Hull() : box(), populated(false), open(false), valid(true)
{
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
void Hull::add(const FVM_PathCommand &command)
{
    const FVM_PathVerb verb = command.verb;
    if (!valid || verb < FVM_PATH_MOVE || verb > FVM_PATH_CLOSE || (verb != FVM_PATH_MOVE && !open))
    {
        valid = false;
        return;
    }
    open = verb != FVM_PATH_CLOSE;
    if (!open)
    {
        return;
    }
    const unsigned count = verb == FVM_PATH_CUBIC ? 3 : verb == FVM_PATH_QUADRATIC ? 2 : 1;
    for (unsigned i = 0; i < count; ++i)
    {
        const double x = command.x[i], y = command.y[i];
        const double limit = FVM_PATH_GEOMETRY_MAX_COORDINATE;
        if (!(x >= -limit && x <= limit && y >= -limit && y <= limit))
        {
            valid = false;
            return;
        }
        if (!populated)
        {
            box.x_min = box.x_max = x;
            box.y_min = box.y_max = y;
            populated = true;
        }
        else
        {
            box.x_min = std::min(box.x_min, x);
            box.y_min = std::min(box.y_min, y);
            box.x_max = std::max(box.x_max, x);
            box.y_max = std::max(box.y_max, y);
        }
    }
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
const Hull *retained_hull(const FVM_Object &commands)
{
    return owned_hull(commands);
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
void keep_hull(FVM_Object &commands, const Hull &hull)
{
    if (hull.valid && hull.populated && !commands.resource && !commands.release_resource)
    {
        Hull *saved = new (std::nothrow) Hull(hull);
        if (saved)
        {
            commands.resource = saved;
            commands.release_resource = release_hull;
        }
    }
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
void extend_hull(FVM_Object &commands, const FVM_PathCommand &command)
{
    if (Hull *saved = owned_hull(commands))
    {
        saved->add(command);
    }
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
void restore_hull(FVM_Object &commands, const Hull &saved)
{
    if (Hull *hull = owned_hull(commands))
    {
        *hull = saved;
    }
}
}
