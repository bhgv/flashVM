/* Copyright (c) 2026 bhgv
 * EN: Expose AS3 geometric queries over the native display tree.
 * RU: Предоставить геометрические запросы AS3 для нативного дерева сцены.
 */
#ifndef FVM_AVM2_DISPLAY_GEOMETRY_HPP
#define FVM_AVM2_DISPLAY_GEOMETRY_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Activation; /* Coercion and rooted arguments for the active invocation. */


/* EN: Match a counted geometry method and return its arity. With a receiver,
 * restrict Sprite drag methods to Sprite or MovieClip.
 * RU: Распознать метод геометрии и вернуть число параметров. С получателем
 * ограничить методы перетаскивания классами Sprite и MovieClip. */
size_t display_geometry_arity(const FVM_Value &name, FVM_Object *clip, unsigned int version);


/* [GC:] EN: Adapt typed point and bounds queries to the shared display geometry.
 * RU: Направлять типизированные запросы координат и границ в общую геометрию сцены. */
class DisplayGeometry
{
    Activation &frame_; /* Live AS3 stack with the borrowed operands. */


    /* [GC:] EN: Adapt borrowed Sprite drag arguments to the context's drag engine.
     * RU: Преобразовать заимствованные параметры Sprite для перетаскивания в контексте. */
    FVM_Result drag(FVM_Object &clip, bool start, size_t count, const FVM_Value *args, FVM_Value &out);

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit DisplayGeometry(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Check args, query rooted clip and publish a Point, Rectangle or Boolean.
     * RU: Проверить args, запросить геометрию удерживаемого clip и выдать Point, Rectangle или Boolean. */
    FVM_Result call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
