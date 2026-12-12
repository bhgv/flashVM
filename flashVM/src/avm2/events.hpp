/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 Event and EventDispatcher to owner-thread listener tables.
 * RU: Связать Event и EventDispatcher AS3 с таблицами слушателей потока владельца.
 */
#ifndef FVM_AVM2_EVENTS_HPP
#define FVM_AVM2_EVENTS_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget for delivery. */
class FVM_NativeCallGuard;    /* Traversal entry protected from GC until values are rooted. */

namespace fvm_avm2
{
class Activation; /* Uses standard AS3 argument coercion. */


/* EN: Match an event or dispatcher method and return its formal arity.
 * RU: Распознать метод события или диспетчера и вернуть число его параметров. */
size_t event_arity(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name);


/* EN: Match a public method inherited by a display object in the ABC verifier.
 * RU: Распознать публичный метод, наследуемый объектом сцены, при проверке ABC. */
bool dispatcher_method_name(const FVM_Value &name);


/* [GC:] EN: Deliver a native frame tick only when an event table exists.
 * RU: Доставить нативный кадровый тик только при наличии таблицы событий. */
FVM_Result enter_frame_event(FVM_Object &clip, FVM_ExecutionWorkScope &work);


/* EN: Check whether a clip has a private event table. The caller retains the clip.
 * RU: Проверить наличие закрытой таблицы событий. Вызывающая сторона удерживает клип. */
bool has_event_table(FVM_Object &clip);


/* [GC:] EN: Deliver a native viewport resize to the current Stage.
 * RU: Доставить изменение размера области в текущий Stage. */
FVM_Result stage_resize_event(FVM_Context *context);


/* [GC:] EN: Deliver the canonical Stage frame tick under the traversal work budget.
 * RU: Доставить кадровый тик основного Stage в рамках бюджета обхода. */
FVM_Result stage_frame_event(FVM_Context *context, FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard);


/* EN: Convert public arguments for synchronous event calls in the active frame.
 * RU: Преобразовывать публичные аргументы синхронных событий активного кадра. */
class EventOperation
{
    Activation &frame_; /* Live invocation, owner and work budget. */

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit EventOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Construct a base Event or an owner-local EventDispatcher.
     * RU: Создать базовый Event или EventDispatcher у владельца. */
    FVM_Result construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Register, query or dispatch a rooted event or change its dispatch flags.
     * RU: Зарегистрировать, проверить или доставить удерживаемое событие, либо изменить его флаги. */
    FVM_Result call(FVM_Object &receiver, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
