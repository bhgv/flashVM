/* Copyright (c) 2026 bhgv
 * EN: Share native event member signatures between dispatch and ABC verification.
 * RU: Сигнатуры нативных членов событий для доставки и проверки ABC.
 */
#ifndef FVM_AVM2_EVENT_MEMBERS_HPP
#define FVM_AVM2_EVENT_MEMBERS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Index native dispatcher and event methods in declaration order.
 * RU: Пронумеровать методы диспетчера и события в порядке объявления. */
enum EventMethod
{
    Listen,          /* Register a listener. */
    Remove,          /* Remove a listener. */
    HasListener,     /* Query the receiver. */
    WillTrigger,     /* Query the receiver and its ancestors. */
    Dispatch,        /* Deliver an event. */
    Stop,            /* Stop delivery after the current recipient. */
    StopNow,         /* Stop delivery immediately. */
    PreventDefault,  /* Mark a cancelable event. */
    CheckDefault,    /* Read the cancellation state. */
    Clone,           /* Copy the native payload. */
    Redraw,          /* Ask the host for display work. */
    Format,          /* Format a native event. */
    FormatFields,    /* Format named public properties. */
    UnknownMethod    /* No binding for this name and receiver. */
};


/* EN: Describe a native method's exact Player 9 signature.
 * RU: Описать точную сигнатуру нативного метода в Player 9. */
struct EventMethodInfo
{
    const char *name;    /* Public member name. */
    size_t minimum;     /* Required argument count. */
    size_t parameters;  /* Formal parameter count, excluding rest. */
    Type result;        /* Declared result type. */
    Type arguments[5];  /* Formal types up to parameters. */
    bool rest;          /* The method accepts additional operands. */
};

struct Linker;       /* ABC plans and the currently owned input blocks. */
struct TraitKey;     /* Counted QName in the linker's namespace table. */
struct ClassMember;  /* Authored binding to validate against the native base. */


/* EN: Borrow the immutable signature of a known method.
 * RU: Заимствовать неизменяемую сигнатуру известного метода. */
const EventMethodInfo &event_method_info(EventMethod method);


/* EN: Find name in id's public instance methods, or return UnknownMethod.
 * RU: Найти name в открытых методах экземпляра id либо вернуть UnknownMethod. */
EventMethod native_event_method(GlobalNative id, const FVM_Value &name);


/* EN: Check whether id provides the public name as a native instance trait.
 * RU: Проверить наличие открытого name среди нативных членов экземпляра id. */
bool event_native_member(GlobalNative id, const FVM_Value &name);


/* EN: Resolve the native class of a same-context Event or EventDispatcher.
 * Other receiver kinds return NoNative. No managed allocations.
 * RU: Определить нативный класс Event или EventDispatcher своего контекста.
 * Остальные виды дают NoNative. Управляемая память не выделяется. */
GlobalNative event_native_receiver(FVM_Context *context, const FVM_Value &receiver);


/* EN: Validate a matching native override in the linked class. Return
 * NOT_FOUND when key has no public native trait on id.
 * RU: Проверить переопределение нативного члена при связывании. Вернуть
 * NOT_FOUND, если в id нет открытого члена key. */
FVM_Result check_event_override(Linker &linker, GlobalNative id, const TraitKey &key, const ClassMember &member);
}
#endif
