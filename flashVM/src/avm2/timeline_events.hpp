/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain the identity changes of an authored frame until its AS3 constructors return.
 * RU: Сохранять изменения состава авторского кадра до возврата конструкторов AS3.
 */
#ifndef FVM_AVM2_TIMELINE_EVENTS_HPP
#define FVM_AVM2_TIMELINE_EVENTS_HPP
#include "display_events.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Notify each rooted formerly direct child through the saved ancestors.
 * Use prior stage membership and propagate callback failures on the owner's work scope.
 * RU: Уведомить удерживаемых бывших потомков через прежних предков ancestors.
 * Учесть исходную сцену и передать ошибки обработчиков в бюджете владельца. */
FVM_Result deliver_timeline_removals(FVM_Object &clip, bool staged, const fvm_detail::vector<FVM_Value> &removed,
    const fvm_detail::vector<FVM_Value> &ancestors, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Fire addition events for a rooted child still in clip, propagating callback failures.
 * RU: Доставить события добавления удерживаемому child, оставшемуся в clip, и передать ошибки. */
FVM_Result deliver_timeline_addition(FVM_Object &clip, FVM_Object &child, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Unlink the authored child and dispatch through its old AS3 ancestry before clearing its field.
 * available and depth identify a nested AS3 caller. Zero depth is an owner frame tick.
 * RU: Удалить авторского потомка из списка и доставить события по прежней цепочке AS3 до очистки поля.
 * available и depth задают вложенный вызов AS3. Нулевая глубина соответствует тику владельца. */
FVM_Result remove_timeline_child(FVM_Object &clip, FVM_Object &child, FVM_ExecutionWorkScope &work,
                                size_t available = 0, unsigned int depth = 0);


/* [GC:] EN: Compare physical slots before and after projection. Retain the
 * affected objects until lifecycle delivery. A null clip skips all work.
 * RU: Сравнить физические позиции до и после проекции. Удерживать изменившиеся
 * объекты до доставки событий. Нулевой clip отключает работу. */
class TimelineEvents
{
    FVM_Object *clip_;                         /* Owner-thread timeline, retained by frame traversal. */
    FVM_ExecutionWorkScope &work_;             /* Shared budget for projection and AS3 callbacks. */
    bool staged_;                             /* Stage membership before projection. */
    fvm_movieclip_storage::Slots previous_;   /* Borrowed old slot snapshot, used before construction. */
    fvm_detail::vector<FVM_Value> removed_;   /* [GC:] Old direct children missing after projection. */
    fvm_detail::vector<FVM_Value> added_;     /* [GC:] Newly projected authored children. */
    fvm_detail::vector<FVM_Value> ancestors_; /* [GC:] Previous bubbling path for removed children. */
    FVM_ValueVectorRootScope removed_roots_;  /* [GC:] Protect the removed vector. */
    FVM_ValueVectorRootScope added_roots_;    /* [GC:] Protect the added vector. */
    FVM_ValueVectorRootScope ancestor_roots_; /* [GC:] Protect the previous path. */

  public:


    /* [GC:] EN: Link transient roots for clip's transition if it is an AVM2 timeline.
     * RU: Подключить временные корни перехода clip, если это шкала AVM2. */
    TimelineEvents(FVM_Object *clip, FVM_ExecutionWorkScope &work);


    /* EN: Capture the slots of an already entered clip under the native projection barrier.
     * RU: Сохранить позиции уже запущенного клипа под нативным барьером проекции. */
    FVM_Result before_frame(bool entered);


    /* [GC:] EN: Root the changes after projection and before any AS3 constructor.
     * RU: Удержать изменения после проекции и до вызова любого конструктора AS3. */
    FVM_Result after_projection();


    /* [GC:] EN: Deliver retained transitions after constructors, before frame listeners.
     * RU: Доставить сохранённые события после конструкторов и до слушателей кадра. */
    FVM_Result deliver();
};
}
#endif
