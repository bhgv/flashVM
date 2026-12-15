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
        unsigned long preview_frame; /* Native frame already made visible to ENTER_FRAME. */
        bool seek; /* An explicit seek selected this projection during ENTER_FRAME. */
        fvm_detail::vector<FVM_Value> removed; /* Former direct children in removal order. */
        fvm_detail::vector<FVM_Value> ancestors; /* Old bubbling path above the children. */
        bool staged; /* Stage membership before unlinking the children. */


        /* EN: Prepare an unfilled projection record. RU: Подготовить пустую запись проекции. */
        Projection() : data(0), domain(0), preview_frame(0), seek(false), staged(false)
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


    /* EN: Accept native projections for deferred construction.
     * RU: Принимать нативные проекции для отложенных конструкторов. */
    void begin();


    /* EN: Keep captured records but let explicit seeks construct their own placements.
     * RU: Сохранить записи и разрешить явным переходам выполнить свои конструкторы. */
    void pause();


    /* [GC:] EN: Project an eligible SWF 9 clip's native frame and retain its placement events.
     * consumed counts previously applied leading removals. Constructors stay queued.
     * RU: Спроецировать нативный кадр подходящего клипа SWF 9 и удержать события его размещений.
     * consumed учитывает ранние удаления. Конструкторы остаются в очереди. */
    FVM_Result preview(FVM_Object &clip, FVM_Object &data, FVM_Object &domain, unsigned long frame,
                       size_t consumed, bool seek = false, size_t available = 0, unsigned int depth = 0);


    /* EN: Check whether this exact native frame is already projected for clip.
     * RU: Проверить, был ли этот нативный кадр clip уже спроецирован. */
    bool prepared(FVM_Object &clip, unsigned long frame) const;


    /* EN: Report a native child awaiting ActionScript construction in this turn.
     * RU: Проверить, ожидает ли нативный потомок конструктора ActionScript в этом тике. */
    bool pending(FVM_Object &child) const;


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
