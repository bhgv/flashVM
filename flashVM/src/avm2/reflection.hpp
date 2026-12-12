/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve AS3 reflection requests within the active movie domain.
 * RU: Разрешать запросы рефлексии AS3 в текущем домене фильма.
 */
#ifndef FVM_AVM2_REFLECTION_HPP
#define FVM_AVM2_REFLECTION_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Match a counted flash.utils reflection function, returning NoNative on absence.
 * RU: Найти функцию рефлексии flash.utils по имени с длиной либо вернуть NoNative. */
GlobalNative reflection_utility(const FVM_Value &name);


/* EN: Check whether id selects an AS3 reflection function.
 * RU: Проверить, обозначает ли id функцию рефлексии AS3. */
bool is_reflection_utility(GlobalNative id);


/* [GC:] EN: Return a reflection function bound to the current script's domain.
 * RU: Вернуть функцию рефлексии, привязанную к домену текущего скрипта. */
FVM_Result bind_reflection(class Script &script, GlobalNative id, FVM_Value &out);


/* EN: Supply the normal AS3 operand conversion and verified call context to reflection.
 * RU: Использовать штатное приведение AS3 и проверенный контекст вызова для рефлексии. */
class ReflectionOperation
{
    class Activation &frame_; /* Active caller retaining operands and the domain. */

  public:


    /* EN: Borrow frame during the operation. RU: Заимствовать кадр frame на время вызова. */
    explicit ReflectionOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Apply id to its single rooted operand, returning a name or class value.
     * RU: Применить id к единственному удерживаемому операнду и вернуть имя или объект класса. */
    FVM_Result call(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
