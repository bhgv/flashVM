/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share display-list event propagation and stage membership across scene updates.
 * RU: Общая доставка событий списка отображения и принадлежности Stage при обновлении сцены.
 */
#include "display_events.hpp"
#include "display_event_ids.h"
#include "host_bindings.hpp"
#include "../core/keyboard_state.hpp"
#include "input_target.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_order.hpp"
#include "../standard/movieclip_scene.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const fvm_detail::string Removing("avm2_removing"); /* Suppress duplicate removal under synchronous reentry. */


/* EN: Own the recursion mark on a rooted clip's state for one pre-removal delivery.
 * RU: Удерживать признак рекурсии у состояния клипа на время событий перед удалением. */
class RemovalScope
{
    FVM_Object &data_; /* Retained private data of the child. */

    RemovalScope(const RemovalScope &);
    RemovalScope &operator=(const RemovalScope &);

  public:


    /* EN: Set the mark in the rooted child's private data.
     * RU: Записать признак в закрытое состояние удерживаемого потомка. */
    explicit RemovalScope(FVM_Object &data) : data_(data)
    {
        data_.properties[Removing] = number(1);
    }


    /* EN: Clear the mark after callback return or failure.
     * RU: Снять признак после возврата обработчика или ошибки. */
    ~RemovalScope()
    {
        data_.properties.erase(Removing);
    }
};


/* [GC:] EN: Walk the current subtree from root in painter order. The caller
 * roots nodes. If descendants is false, append only the root.
 * RU: Обойти поддерево от root в порядке отрисовки. Вызывающий удерживает nodes.
 * При descendants=false добавить только корень. */
FVM_Result collect(FVM_Object &root, bool descendants, unsigned int level, fvm_detail::vector<FVM_Value> &nodes,
                   FVM_ExecutionWorkScope &work)
{
    FVM_Result result = work.step();
    if (result != FVM_OK || level > FVM_MOVIECLIP_ADVANCE_MAX_DEPTH)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    nodes.push_back(object(&root));
    if (!descendants)
    {
        return FVM_OK;
    }
    FVM_Object *children = 0;
    result = fvm_movieclip_scene_children(&root, &children);
    fvm_scene_order::Order order;
    if (result == FVM_OK)
    {
        result = fvm_scene_order::read(*children, order, work);
    }
    for (size_t i = 0; result == FVM_OK && i < order.size(); ++i)
    {
        const FVM_Value &child = children->indexed.find(order[i])->second;
        if (child.type != FVM_VALUE_OBJECT || !child.object || parent(child.object) != &root)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = collect(*child.object, true, level + 1, nodes, work);
    }
    return result;
}


/* [GC:] EN: Emit an event to target using its retained path, creating nothing if unused.
 * RU: Доставить событие target по удерживаемому пути. Без слушателей ничего не создавать. */
FVM_Result emit(FVM_Object &target, LoaderEvent id, const fvm_detail::vector<FVM_Value> &path, unsigned int flags,
                FVM_ExecutionWorkScope &work, size_t available, unsigned int depth)
{
    FVM_Value name;
    fvm_value_string(&name, loader_event_name(id));
    if (!event_path_listens(target, name, path))
    {
        return FVM_OK;
    }
    FVM_Object *event = 0;
    const FVM_Result status = new_event(target.owner, name, id, flags, event);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(target.owner, event);
    return deliver_event_path(target, *event, path, work, available, depth);
}


/* EN: Check that node is still in the changed subtree after earlier listeners ran.
 * RU: Проверить, остался ли node в изменяемом поддереве после предыдущих обработчиков. */
bool member_of(FVM_Object &root, FVM_Object *node)
{
    for (unsigned int i = 0; node && i <= FVM_MOVIECLIP_ADVANCE_MAX_DEPTH; ++i)
    {
        if (node == &root)
        {
            return true;
        }
        node = parent(node);
    }
    return false;
}


/* [GC:] EN: Notify rooted members still in root and with the expected stage state.
 * After authored removal, former_path supplies the old ancestors above root.
 * RU: Известить удерживаемых участников root с ожидаемым состоянием Stage.
 * После удаления с таймлайна former_path хранит прежних предков выше root. */
FVM_Result stage_members(FVM_Object &root, const fvm_detail::vector<FVM_Value> &nodes, LoaderEvent id,
                         bool staged, FVM_ExecutionWorkScope &work, size_t available, unsigned int depth,
                         const fvm_detail::vector<FVM_Value> *former_path = 0)
{
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope retained(root.owner, path);
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        FVM_Object &child = *nodes[i].object;
        if (attached_to_stage(&child) != staged || !member_of(root, &child))
        {
            continue;
        }
        path.clear();
        FVM_Result status = capture_event_path(child, path, work);
        if (status == FVM_OK && former_path)
        {
            for (size_t j = 0; j < former_path->size(); ++j)
            {
                path.push_back((*former_path)[j]);
            }
        }
        if (status == FVM_OK)
        {
            status = emit(child, id, path, 0, work, available, depth);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See display_events.hpp. / См. display_events.hpp. */
FVM_Result capture_display_subtree(FVM_Object &root, fvm_detail::vector<FVM_Value> &nodes,
                                   FVM_ExecutionWorkScope &work)
{
    return collect(root, true, 0, nodes, work);
}


/* [GC:] EN/RU: See display_events.hpp. / См. display_events.hpp. */
FVM_Result DisplayEvents::before_remove(FVM_Object &child, FVM_Object *destination)
{
    FVM_Object *data = 0;
    FVM_Object *previous = parent(&child);
    if (!previous || state(&child, data) != FVM_OK)
    {
        return FVM_OK;
    }
    if (data->properties.find(Removing) != data->properties.end())
    {
        return destination ? FVM_OK : raise_error(child.owner, NativeError, "Event dispatch recursion overflow.",
            FVM_AVM2_REMOVAL_RECURSION);
    }
    FVM_ObjectRootScope root(child.owner, &child), data_root(child.owner, data);
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope path_root(child.owner, path);
    FVM_Result result = capture_event_path(child, path, work_);
    if (result != FVM_OK)
    {
        return result;
    }
    RemovalScope removing(*data);
    result = emit(child, Removed, path, FVM_AVM2_EVENT_BUBBLES, work_, available_, depth_);
    if (result != FVM_OK || parent(&child) != previous || !attached_to_stage(&child) || attached_to_stage(destination))
    {
        return result;
    }
    fvm_detail::vector<FVM_Value> nodes;
    FVM_ValueVectorRootScope roots(child.owner, nodes);
    result = collect(child, true, 0, nodes, work_);
    return result == FVM_OK ? stage_members(child, nodes, RemovedFromStage, true, work_, available_, depth_) : result;
}


/* [GC:] EN/RU: See display_events.hpp. / См. display_events.hpp. */
FVM_Result DisplayEvents::after_add(FVM_Object &child, bool entering_stage, bool descendants)
{
    if (entering_stage)
    {
        fvm_stage_focus_attached(child.owner);
    }
    FVM_ObjectRootScope root(child.owner, &child);
    FVM_Object *container = parent(&child);
    fvm_detail::vector<FVM_Value> nodes, path;
    FVM_ValueVectorRootScope roots(child.owner, nodes), path_root(child.owner, path);
    FVM_Result result = entering_stage ? collect(child, descendants, 0, nodes, work_) : FVM_OK;
    if (result == FVM_OK)
    {
        result = capture_event_path(child, path, work_);
    }
    if (result == FVM_OK)
    {
        result = emit(child, Added, path, FVM_AVM2_EVENT_BUBBLES, work_, available_, depth_);
    }
    if (result == FVM_OK && entering_stage && parent(&child) == container)
    {
        result = stage_members(child, nodes, AddedToStage, true, work_, available_, depth_);
    }
    return result;
}


/* [GC:] EN/RU: See display_events.hpp. / См. display_events.hpp. */
FVM_Result DisplayEvents::projected_remove(FVM_Object &child, const fvm_detail::vector<FVM_Value> &path,
                                           bool leaving_stage)
{
    if (leaving_stage)
    {
        fvm_stage_focus_detached(child.owner, &child);
    }
    FVM_ObjectRootScope root(child.owner, &child);
    fvm_detail::vector<FVM_Value> nodes;
    FVM_ValueVectorRootScope roots(child.owner, nodes);
    FVM_Result result = leaving_stage ? collect(child, true, 0, nodes, work_) : FVM_OK;
    if (result == FVM_OK)
    {
        result = emit(child, Removed, path, FVM_AVM2_EVENT_BUBBLES, work_, available_, depth_);
    }
    if (result == FVM_OK && leaving_stage)
    {
        result = stage_members(child, nodes, RemovedFromStage, false, work_, available_, depth_, &path);
    }
    return result;
}
}
