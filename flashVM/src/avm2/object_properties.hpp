/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve AVM2 Object reflection and public enumeration attributes.
 * RU: Разрешать рефлексию Object и признаки перечисления открытых свойств AVM2.
 */
#ifndef FVM_AVM2_OBJECT_PROPERTIES_HPP
#define FVM_AVM2_OBJECT_PROPERTIES_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{
class Activation; /* Owner of the active AVM2 call and its coercion budget. */
class Script;     /* Lexical context for a bound native Object method. */


/* EN: Return the declared arity for an Object property method, or the absent sentinel.
 * RU: Вернуть арность метода свойств Object либо признак отсутствия. */
size_t object_property_arity(const FVM_Value &name);


/* [GC:] EN: Read a supported property method on a borrowed rooted receiver.
 * Preserve any already defined own public value and supply the prototype method otherwise.
 * RU: Прочитать поддерживаемый метод удерживаемого получателя.
 * Сохранить явно заданное свойство либо вернуть метод прототипа. */
FVM_Result read_object_property(Script &script, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Coerce arguments and inspect or change a public property of the rooted receiver.
 * RU: Привести аргументы и прочитать либо изменить открытое свойство удерживаемого получателя. */
class ObjectPropertyOperation
{
    Activation &frame_; /* Active call with argument coercion and work limits. */

  public:


    /* EN: Borrow the active frame. RU: Заимствовать активный кадр. */
    explicit ObjectPropertyOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Run the named method with count rooted args and produce out on success.
     * RU: Вызвать именованный метод с count удерживаемыми args и заполнить out при успехе. */
    FVM_Result call(const FVM_Value &receiver, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
