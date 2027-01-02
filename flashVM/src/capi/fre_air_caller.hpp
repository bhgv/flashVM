/* Copyright (c) 2027 bhgv
 * [GC:] EN: Borrow the AVM2 calling budget for a synchronous AIR extension.
 * RU: Заимствовать бюджет вызывающего кадра AVM2 на время вызова расширения AIR.
 */
#ifndef FVM_FRE_AIR_CALLER_HPP
#define FVM_FRE_AIR_CALLER_HPP
#include "fre_values_private.hpp"

class FVM_ExecutionWorkScope;
namespace fvm_fre
{


/* [GC:] EN: Try a verified, non-builtin name under the caller's AIR lease.
 * RU: Проверить уже проверенное имя пользовательского класса в кадре AIR. */
FREResult construct_guest(const char *name, uint32_t argc, FREObject *argv, FREObject *out, FREObject *thrown);


/* [GC:] EN: Only the current thread can lend an AVM2 execution frame to
 * the exact dispatcher that entered the native function.
 * RU: Только текущий поток передаёт кадр AVM2 тому диспетчеру,
 * через который был вызван нативный обработчик. */
struct AirCaller
{
    static FVM_FRE_TLS AirCaller *current; /* Topmost AIR lease / Активный вызов AIR. */
    AirCaller *prior;                      /* Enclosing native entry / Внешний вход. */
    FVM_Object *dispatcher;                /* Rooted by invoke / Удерживается вызовом. */
    FVM_ExecutionWorkScope &work;           /* Shared instruction quota / Общий бюджет. */
    size_t available;                      /* Remaining stack bytes / Остаток стека. */
    unsigned int depth;                    /* Depth of native call / Глубина вызова. */
    FVM_Result failure;                    /* Preserve VM aborts / Сохранить останов VM. */


    /* EN: Share scope and bytes at level with gate. A null gate hides the
     * parent for non-AIR leases. RU: Передать scope и bytes на уровне level
     * диспетчеру gate. Нулевой gate скрывает внешний кадр от других вызовов. */
    AirCaller(FVM_Object *gate, FVM_ExecutionWorkScope &scope, size_t bytes, unsigned int level)
        : prior(current), dispatcher(gate), work(scope), available(bytes), depth(level), failure(FVM_OK)
    {
        current = gate ? this : 0;
    }


    /* EN: Restore the previous entry even on failure.
     * RU: Восстановить предыдущий вход даже при ошибке. */
    ~AirCaller()
    {
        current = prior;
    }

  private:

    AirCaller(const AirCaller &); /* A single entry owns the slot / Единственный владелец. */
    AirCaller &operator=(const AirCaller &); /* Stack order is fixed / Порядок задан стеком. */
};
}
#endif
