/* Copyright (c) 2026 bhgv
 * EN: Bind AS3 display-list operations to the native scene transaction.
 * RU: Связать операции списка отображения AS3 с нативной сценой.
 */
#ifndef FVM_AVM2_DISPLAY_LIST_HPP
#define FVM_AVM2_DISPLAY_LIST_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Activation; /* Caller owning the live operands and execution work. */


/* EN: Return the exact formal count for a native method, or NO_METHOD.
 * RU: Вернуть точное число параметров нативного метода либо NO_METHOD. */
size_t display_arity(FVM_Object *clip, const FVM_Value &name, unsigned int version);


/* EN: Convert AS3 operands and apply native display-list methods in their owning context.
 * RU: Приводить операнды AS3 и исполнять методы списка в его контексте. */
class DisplayOperation
{
    Activation &frame_; /* Live AS3 stack, conversion and instruction budget. */


    /* [GC:] EN: Coerce rooted atom method arguments and use common C queries.
     * RU: Привести удерживаемые аргументы метода атомов и использовать общие C-запросы. */
    FVM_Result fte_atom_method(FVM_Object &clip, const FVM_Value &name, size_t count,
        const FVM_Value *args, FVM_Value &out);

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit DisplayOperation(Activation &frame) : frame_(frame)
    {
    }


    /* EN: Invoke the counted method with rooted arguments and return its script value.
     * RU: Вызвать метод по точному имени с укоренёнными аргументами и выдать результат. */
    FVM_Result call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
