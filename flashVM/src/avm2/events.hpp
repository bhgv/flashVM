/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 Event and EventDispatcher to owner-thread listener tables.
 * RU: Связать Event и EventDispatcher AS3 с таблицами слушателей потока владельца.
 */
#ifndef FVM_AVM2_EVENTS_HPP
#define FVM_AVM2_EVENTS_HPP
#include "payload_events.hpp"
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget for delivery. */

namespace fvm_avm2
{
class Activation; /* Uses standard AS3 argument coercion. */
struct Property;  /* Resolved ABC property binding. */


/* EN: Read a public dispatcher key or authenticate the native interface alias.
 * RU: Прочитать открытое имя диспетчера либо проверить нативный псевдоним интерфейса. */
FVM_Value event_property_key(const FVM_AVM2Movie &movie, const FVM_Value &receiver, const Property &binding);


/* EN: Match an event or dispatcher method and return its formal arity.
 * RU: Распознать метод события или диспетчера и вернуть число его параметров. */
size_t event_arity(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name);


/* EN: Match a public method inherited by a display object in the ABC verifier.
 * RU: Распознать публичный метод, наследуемый объектом сцены, при проверке ABC. */
bool dispatcher_method_name(const FVM_Value &name);


/* [GC:] EN: Borrow the public event target of a rooted dispatcher. It defaults
 * to the receiver and does not change listener ownership.
 * RU: Получить открытое значение цели удерживаемого диспетчера. По умолчанию
 * это сам получатель. Владение слушателями сохраняется за диспетчером. */
FVM_Object &event_dispatch_target(FVM_Object &receiver);


/* [GC:] EN: Deliver a native viewport resize to the current Stage.
 * RU: Доставить изменение размера области в текущий Stage. */
FVM_Result stage_resize_event(FVM_Context *context);


/* EN: Convert public arguments for synchronous event calls in the active frame.
 * RU: Преобразовывать публичные аргументы синхронных событий активного кадра. */
class EventOperation
{
    Activation &frame_; /* Live invocation, owner and work budget. */

    /* [GC:] EN: Format the rooted event using normal coercion for its payload objects.
     * RU: Сформировать строку удерживаемого события штатным приведением объектов данных. */
    FVM_Result format(FVM_Object &event, FVM_Value &out);


    /* [GC:] EN: Read named public properties of the rooted event and format them.
     * args contains count values, with the supplied class name first. Returns the string in out.
     * RU: Прочитать и отформатировать открытые свойства удерживаемого события.
     * В args находится count значений, первое задаёт имя класса. Вернуть строку в out. */
    FVM_Result format_fields(FVM_Object &event, size_t count, const FVM_Value *args, FVM_Value &out);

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
