/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain SWF 9 projections and finalize their placements in display order.
 * RU: Удерживать проекции SWF 9 и завершать размещения в порядке сцены.
 */
#ifndef FVM_AVM2_FRAME_CONSTRUCTION_HPP
#define FVM_AVM2_FRAME_CONSTRUCTION_HPP
#include "../core/value_vector_root_scope.hpp"

class FVM_ExecutionWorkScope; /* Shared budget for the complete turn. */

namespace fvm_avm2
{


/* [GC:] EN: Keep the projected state and native changes rooted until construction.
 * RU: Удерживать спроецированное состояние и изменения до построения. */
class FrameConstruction
{
    struct Projection
    {
        FVM_Object *data; /* State still supplying the projected frame. */
        FVM_Object *domain; /* Dictionary and AVM2 class plan of the receiver. */
        fvm_detail::vector<FVM_Value> removed; /* Former direct children in removal order. */
        fvm_detail::vector<FVM_Value> ancestors; /* Old bubbling path above the children. */
        bool staged; /* Stage membership before unlinking the children. */


        /* EN: Prepare an unfilled projection record. RU: Подготовить пустую запись проекции. */
        Projection() : data(0), domain(0), staged(false)
        {
        }
    };

    typedef fvm_detail::map<size_t, Projection> Projections; /* Records indexed by receiver identity. */
    FVM_Context *context_; /* Owner of the rooted projections, or null for an AVM1 turn. */
    FVM_ExecutionWorkScope &work_; /* Shared budget across construction and events. */
    bool collecting_; /* Accept projection records during ordinary timeline traversal. */
    Projections projections_; /* Captured frames, retaining private state and domain. */
    fvm_detail::map<size_t, FVM_Object *> additions_; /* New child identity to its projected parent. */
    fvm_detail::vector<FVM_Value> retained_; /* Heap edges held until the turn ends. */
    FVM_ValueVectorRootScope roots_; /* Roots over retained_, which outlives the scope. */

    FrameConstruction(const FrameConstruction &); /* Each instance has unique GC roots. */
    FrameConstruction &operator=(const FrameConstruction &); /* Roots keep their original address. */


    /* [GC:] EN: Borrow the record if clip still has the same state and domain.
     * RU: Заимствовать запись, если состояние и домен clip совпадают. */
    const Projection *find(FVM_Object &clip) const;


    /* [GC:] EN: Construct a new node and run the still-applicable notifications for it.
     * RU: Построить новый узел и доставить всё ещё применимые уведомления. */
    FVM_Result visit(FVM_Object &clip);

  public:


    /* [GC:] EN: Borrow the context and work scope of the whole frame.
     * RU: Заимствовать контекст и общий бюджет кадра. */
    FrameConstruction(FVM_Context *context, FVM_ExecutionWorkScope &work);


    /* EN: Start collection after explicit early frame changes.
     * RU: Начать сбор после явных ранних переходов. */
    void begin();


    /* [GC:] EN: Record the current projection when ordinary SWF 9 construction is deferred.
     * RU: Записать проекцию, если обычное построение кадра SWF 9 отложено. */
    bool project(FVM_Object &clip, FVM_Object &domain, FVM_Object &library);


    /* [GC:] EN: Retain lifecycle data from the native projection before dropping its short-lived roots.
     * RU: Удержать данные событий проекции до снятия её временных корней. */
    bool defer(FVM_Object &clip, bool staged, const fvm_detail::vector<FVM_Value> &removed,
        const fvm_detail::vector<FVM_Value> &added, const fvm_detail::vector<FVM_Value> &ancestors);


    /* [GC:] EN: Construct the staged placements of root and its extra levels.
     * RU: Построить отложенные размещения root и дополнительных уровней. */
    FVM_Result finish(FVM_Object &root, const fvm_detail::vector<FVM_Object *> &levels);
};
}
#endif
