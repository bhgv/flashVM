/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve AS3 reflection requests within the active movie domain.
 * RU: Разрешать запросы рефлексии AS3 в текущем домене фильма.
 */
#ifndef FVM_AVM2_REFLECTION_HPP
#define FVM_AVM2_REFLECTION_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Construct a visible, already initialized Object subclass by
 * its bounded UTF-8 name in domain. Caller roots args and shares work.
 * RU: Создать экземпляр видимого и уже инициализированного наследника
 * Object по ограниченному имени UTF-8 в domain. Аргументы удерживает
 * вызывающий код, бюджет work общий. */
FVM_Result construct_visible_instance(FVM_AVM2Movie &domain, const char *name, size_t count, const FVM_Value *args,
                                      size_t available, unsigned int depth, FVM_ExecutionWorkScope &work, FVM_Value &out);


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
class Script;


/* EN: Borrow the local class name used by Object.prototype.toString.
 * RU: Заимствовать локальное имя класса для Object.prototype.toString. */
FVM_Result object_class_name(Script &script, const FVM_Value &value, FVM_Value &out);


/* EN: Return a builtin class's unqualified name in out for its class object.
 * RU: Вернуть короткое имя встроенного класса id для его объекта класса. */
FVM_Result builtin_class_local_name(GlobalNative id, FVM_Value &out);

/* [GC:] EN: Find an exact visible definition. A probe reads no initializer.
 * RU: Найти точное видимое определение. Проверка не запускает инициализатор. */
FVM_Result lookup_definition(Script &script, FVM_AVM2Movie *domain, const FVM_Value &name, bool probe,
                             size_t available, unsigned int depth, FVM_Value &out);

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
