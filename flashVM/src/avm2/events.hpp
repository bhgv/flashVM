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
const unsigned long EventDelegate = 0; /* Retained IEventDispatcher passed to the dispatcher constructor. */


/* EN: Check whether id has a native constructor usable by an authored event class.
 * RU: Проверить, есть ли у id нативный конструктор для авторского подкласса события. */
bool event_constructor(GlobalNative id);


/* EN: Return the upper argument count for a supported native event constructor id.
 * RU: Вернуть максимальное число аргументов поддерживаемого конструктора id. */
size_t event_constructor_arity(GlobalNative id);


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


    /* [GC:] EN: Format the native or authored class name of a rooted dispatcher.
     * RU: Сформировать строку с нативным или авторским именем класса диспетчера. */
    FVM_Result format_dispatcher(FVM_Object &receiver, FVM_Value &out);


    /* [GC:] EN: Read named public properties of the rooted event and format them.
     * args contains count values, with the supplied class name first. Returns the string in out.
     * RU: Прочитать и отформатировать открытые свойства удерживаемого события.
     * В args находится count значений, первое задаёт имя класса. Вернуть строку в out. */
    FVM_Result format_fields(FVM_Object &event, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Deliver a rooted source event to target. Redispatch invokes the
     * actual public clone method before taking the display path. Return whether
     * the delivered event's default action remains enabled.
     * RU: Доставить удерживаемое source получателю target. Повторная доставка
     * вызывает действительный открытый clone до построения пути. Вернуть
     * состояние действия по умолчанию доставленного события. */
    FVM_Result dispatch(FVM_Object &target, FVM_Object &source, FVM_Value &out);

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit EventOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Construct an exposed Event class or EventDispatcher with count borrowed arguments.
     * On success out receives the new receiver. RU: Создать Event или EventDispatcher
     * с count заимствованными аргументами. При успехе out получает новый объект. */
    FVM_Result construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Install the native id and payload fields on a rooted receiver.
     * count and args describe constructor operands in this activation. Allocations can fail.
     * RU: Установить нативный id и поля удерживаемого receiver. count и args задают
     * операнды конструктора в этой активации. Возможно исчерпание памяти. */
    FVM_Result initialize(FVM_Object &receiver, GlobalNative id, size_t count, const FVM_Value *args);


    /* [GC:] EN: Register, query or dispatch a rooted event or change its dispatch flags.
     * RU: Зарегистрировать, проверить или доставить удерживаемое событие, либо изменить его флаги. */
    FVM_Result call(FVM_Object &receiver, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
