/* Copyright (c) 2026 bhgv
 * EN: Identify native properties on verified AVM2 functions.
 * RU: Определять встроенные свойства проверенных функций AVM2.
 */
#ifndef FVM_AVM2_FUNCTION_MEMBERS_HPP
#define FVM_AVM2_FUNCTION_MEMBERS_HPP
#include "initializer.hpp"

namespace fvm_avm2
{


enum FunctionMember
{
    NoFunctionMember,
    FunctionCall,
    FunctionApply,
    FunctionLength
};


/* EN: Identify a native member of receiver using its linked name in movie.
 * RU: Определить встроенное свойство receiver по имени, связанному в movie. */
FunctionMember function_member(const FVM_AVM2Movie &movie, const FVM_Value &receiver, const Property &binding);


/* EN: Read function's formal arity into out using its own verified domain.
 * RU: Записать число формальных параметров function в out по её домену. */
FVM_Result function_length(const FVM_Object *function, FVM_Value &out);
}
#endif
