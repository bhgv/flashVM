/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind AS3 Transform to the shared native display node and geometry.
 * RU: Привязать AS3 Transform к общему нативному узлу сцены и его геометрии.
 */
#ifndef FVM_AVM2_DISPLAY_TRANSFORM_HPP
#define FVM_AVM2_DISPLAY_TRANSFORM_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Return a Transform bound to the rooted display node.
 * RU: Вернуть Transform, привязанный к удерживаемому узлу сцены. */
FVM_Result read_display_transform(FVM_Object &display, FVM_Value &out);


/* [GC:] EN: Copy local matrix and color state from a typed Transform to display.
 * RU: Скопировать локальную матрицу и цвет из типизированного Transform в display. */
FVM_Result write_display_transform(FVM_Object &display, FVM_Value value);


/* [GC:] EN: Bind a new Transform to the required DisplayObject argument.
 * RU: Привязать новый Transform к обязательному аргументу DisplayObject. */
FVM_Result construct_transform(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Match an owned Transform value and return its borrowed display target.
 * RU: Распознать Transform своего контекста и вернуть заимствованный узел. */
FVM_Object *transform_target(FVM_Context *context, const FVM_Value &value);


/* EN: Match a public Transform property and return its native key or null.
 * RU: Вернуть нативное имя открытого свойства Transform либо null. */
const char *transform_property(const FVM_Value &name);


/* [GC:] EN: Return the current geometry snapshot for one admitted property.
 * RU: Вернуть снимок текущей геометрии для поддерживаемого свойства. */
FVM_Result read_transform(FVM_Object &transform, FVM_Object &target, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Apply a typed matrix or color snapshot to a rooted Transform.
 * RU: Применить типизированную матрицу или цвет к удерживаемому Transform. */
FVM_Result write_transform(FVM_Object &transform, FVM_Object &target, const FVM_Value &name, FVM_Value value);
}
#endif
