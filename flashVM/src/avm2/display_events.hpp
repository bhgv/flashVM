/* Copyright (c) 2026 bhgv
 * [GC:] EN: Dispatch display-list lifetime events from script and authored placements.
 * RU: Доставлять события списка отображения при скриптовом и авторском размещении.
 */
#ifndef FVM_AVM2_DISPLAY_EVENTS_HPP
#define FVM_AVM2_DISPLAY_EVENTS_HPP
#include "loader_state.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Append the current display subtree in painter order. The caller roots nodes.
 * RU: Добавить текущее поддерево в порядке отрисовки. Вызывающий удерживает nodes. */
FVM_Result capture_display_subtree(FVM_Object &root, fvm_detail::vector<FVM_Value> &nodes,
                                   FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver synchronous display notifications with the caller's execution budget.
 * RU: Доставлять синхронные события сцены с бюджетом вызывающей стороны. */
class DisplayEvents
{
    FVM_ExecutionWorkScope &work_; /* Shared budget for native traversal and script callbacks. */
    size_t available_;           /* Stack bytes available to a nested ActionScript call. */
    unsigned int depth_;         /* Zero for host delivery, otherwise the next AS3 call depth. */

  public:


    /* EN: Borrow work and preserve the dispatch entry mode.
     * RU: Заимствовать work и сохранить режим входа в диспетчеризацию. */
    DisplayEvents(FVM_ExecutionWorkScope &work, size_t available = 0, unsigned int depth = 0)
        : work_(work), available_(available), depth_(depth)
    {
    }


    /* [GC:] EN: Notify while child still belongs to the old parent. destination
     * determines whether the subtree leaves Stage. The caller must revalidate
     * attachment after the callback.
     * RU: Доставить события, пока child у старого родителя. destination задаёт
     * выход поддерева со Stage. Вызывающий затем перепроверяет размещение. */
    FVM_Result before_remove(FVM_Object &child, FVM_Object *destination);


    /* [GC:] EN: Notify the rooted child at its new parent. When entering_stage
     * is true, deliver the stage event to the direct target or the full subtree.
     * RU: Доставить событие удерживаемому child у нового родителя. При entering_stage
     * доставить событие Stage прямой цели либо всему поддереву. */
    FVM_Result after_add(FVM_Object &child, bool entering_stage, bool descendants);


    /* [GC:] EN: Notify an authored child after projection, using its saved ancestor
     * path. If leaving_stage, notify retained descendants still outside Stage.
     * RU: После проекции известить авторского потомка по сохранённому пути предков.
     * При leaving_stage известить удержанных потомков, оставшихся вне Stage. */
    FVM_Result projected_remove(FVM_Object &child, const fvm_detail::vector<FVM_Value> &path, bool leaving_stage);
};
}
#endif
