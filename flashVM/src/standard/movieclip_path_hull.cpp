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


/* [GC:] EN: Keep only native coordinates alongside the private bounds. A rollback
 * saves the Hull base by value, never this pointer. No managed edges are retained.
 * RU: Вместе с границами хранить только нативные координаты. Для отката
 * копируется базовая часть Hull без указателя. Ссылок на объекты VM нет. */
struct Geometry : Hull
{
    FVM_Path *local; /* Optional decoded path in the clip's local coordinates. */


    /* EN: Start with the validated bounds of source and an empty cache.
     * RU: Скопировать проверенные границы source, пока без контура. */
    explicit Geometry(const Hull &source) : Hull(source), local(0)
    {
    }


    /* EN: Drop derived coordinates before mutation or reclamation.
     * RU: Отбросить координаты перед изменением команд или освобождением. */
    void invalidate()
    {
        fvm_path_destroy(local);
        local = 0;
    }
};


/* EN: Retire the bounds and path of the released command table.
 * RU: Освободить границы и контур удаляемой таблицы команд. */
void release_hull(void *pointer)
{
    Geometry *geometry = static_cast<Geometry *>(pointer);
    geometry->invalidate();
    delete geometry;
}


/* EN: Identify native-only geometry by its release callback and ordinary table kind.
 * RU: Определить нативные границы по функции освобождения и типу обычной таблицы. */
Geometry *owned_hull(const FVM_Object &commands)
{
    return commands.resource_kind == FVM_RESOURCE_PLAIN_OBJECT && commands.release_resource == release_hull ?
        static_cast<Geometry *>(commands.resource) : 0;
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
const FVM_Path *local_path(const FVM_Object &commands)
{
    const Geometry *geometry = owned_hull(commands);
    return geometry && geometry->valid && geometry->local &&
        fvm_path_count(geometry->local) == commands.indexed.size() ? geometry->local : 0;
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
void keep_local_path(FVM_Object &commands, FVM_Path *&path)
{
    Geometry *geometry = owned_hull(commands);
    if (geometry && geometry->valid && !geometry->local && path && fvm_path_count(path) == commands.indexed.size())
    {
        geometry->local = path;
        path = 0;
    }
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
void keep_hull(FVM_Object &commands, const Hull &hull)
{
    if (hull.valid && hull.populated && !commands.resource && !commands.release_resource)
    {
        Geometry *saved = new (std::nothrow) Geometry(hull);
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
    if (Geometry *saved = owned_hull(commands))
    {
        saved->invalidate();
        saved->add(command);
    }
}


/* EN/RU: See movieclip_path_hull.hpp. / См. movieclip_path_hull.hpp. */
void restore_hull(FVM_Object &commands, const Hull &saved)
{
    if (Geometry *hull = owned_hull(commands))
    {
        hull->invalidate();
        static_cast<Hull &>(*hull) = saved;
    }
}
}
