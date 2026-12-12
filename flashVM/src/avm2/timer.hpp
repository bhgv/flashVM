/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 Timer, TimerEvent and flash.utils functions to the VM scheduler.
 * RU: Связать Timer, TimerEvent и функции flash.utils с планировщиком VM.
 */
#ifndef FVM_AVM2_TIMER_HPP
#define FVM_AVM2_TIMER_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget between the owner poll and its callbacks. */

namespace fvm_avm2
{
class Activation; /* Rooted call arguments, coercion and budget. */
class Script;     /* Lexical owner of a first-class utility function. */


/* EN: Borrow an owner-local Timer for the duration of a rooted call.
 * RU: Заимствовать Timer своего контекста на время удерживаемого вызова. */
FVM_Object *timer_value(FVM_Context *context, const FVM_Value &value);


/* EN: Read a counted public Timer property into out. Unknown names return NOT_FOUND.
 * RU: Прочитать публичное свойство Timer в out. Неизвестное имя даёт NOT_FOUND. */
FVM_Result read_timer(const FVM_Object &timer, const FVM_Value &name, FVM_Value &out);


/* EN: Return the formal arity of a Timer method or NO_METHOD.
 * RU: Вернуть число параметров метода Timer либо NO_METHOD. */
size_t timer_arity(const FVM_Value &name);


/* [GC:] EN: Notify timer for its still-owned registration id during an owner poll.
 * Work includes listener delivery, reentry into script and eventual cancellation.
 * RU: Известить timer о срабатывании принадлежащей ему регистрации id из опроса.
 * Work учитывает вызовы слушателей и снятие регистрации. */
FVM_Result fire_timer(FVM_Object &timer, unsigned long id, FVM_ExecutionWorkScope &work);


/* EN: Resolve an exact flash.utils spelling in a verified utility call.
 * RU: Разрешить точное имя flash.utils в проверенном вызове утилиты. */
GlobalNative timer_utility(const FVM_Value &name);


/* EN: Check whether id names one of the registered flash.utils functions.
 * RU: Проверить, обозначает ли id зарегистрированную функцию flash.utils. */
bool is_timer_utility(GlobalNative id);


/* [GC:] EN: Bind the utility id to script so it can also be used as a Function.
 * RU: Связать утилиту id со script для использования в качестве Function. */
FVM_Result bind_timer_utility(Script &script, GlobalNative id, FVM_Value &out);


/* [GC:] EN: Execute Timer calls with normal AS3 coercion and strong transient roots.
 * RU: Выполнять вызовы Timer с обычными приведениями AS3 и временными корнями. */
class TimerOperation
{
    Activation &frame_; /* Live AVM2 frame borrowing operands and the execution budget. */

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit TimerOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Construct a stopped Timer from rooted delay and optional repeat count.
     * RU: Создать остановленный Timer с удерживаемыми задержкой и числом повторов. */
    FVM_Result construct(size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Write a valid delay or repeat count through the owner's live scheduler.
     * RU: Записать допустимую задержку или число повторов с учётом очереди владельца. */
    FVM_Result write(FVM_Object &timer, const FVM_Value &name, const FVM_Value &value);


    /* EN: Apply a synchronous start, stop or reset. No inline listener delivery.
     * RU: Синхронно запустить, остановить или сбросить таймер. Без вызова слушателей. */
    FVM_Result method(FVM_Object &timer, const FVM_Value &name, size_t count, FVM_Value &out);


    /* [GC:] EN: Run an owner-local flash.utils timer function against rooted args.
     * RU: Выполнить функцию таймеров flash.utils с удерживаемыми аргументами владельца. */
    FVM_Result utility(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);
};


/* [GC:] EN: Snapshot an owner-local callable or Timer and its args before scheduling.
 * On success return the positive registration id. delay is already validated.
 * RU: Скопировать функцию или Timer и args перед регистрацией у владельца.
 * При успехе выдать положительный id. delay уже проверен. */
FVM_Result schedule_timer(FVM_Object &target, double delay, bool repeat, size_t count, const FVM_Value *args,
                          FVM_ExecutionWorkScope &work, unsigned long &out);
}
#endif
