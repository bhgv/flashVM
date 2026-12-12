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


/* EN: Match a counted DisplayObject geometry method and return its arity.
 * RU: Распознать метод геометрии DisplayObject и вернуть число его параметров. */
size_t display_geometry_arity(const FVM_Value &name);


/* [GC:] EN: Adapt typed point and bounds queries to the shared display geometry.
 * RU: Направлять типизированные запросы координат и границ в общую геометрию сцены. */
class DisplayGeometry
{
    Activation &frame_; /* Live AS3 stack with the borrowed operands. */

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
