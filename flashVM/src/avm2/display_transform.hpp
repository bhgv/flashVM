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
FVM_Result write_display_transform(FVM_Object &display, FVM_Value value, unsigned int version);


/* [GC:] EN: Bind a new Transform to the required DisplayObject argument.
 * RU: Привязать новый Transform к обязательному аргументу DisplayObject. */
FVM_Result construct_transform(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out);


/* EN: Match an owned Transform value and return its borrowed display target.
 * RU: Распознать Transform своего контекста и вернуть заимствованный узел. */
FVM_Object *transform_target(FVM_Context *context, const FVM_Value &value);


/* EN: Match public Transform property name for caller SWF version, return native key or null.
 * RU: Найти открытое свойство Transform для версии SWF вызывающего, вернуть имя или null. */
const char *transform_property(const FVM_Value &name, unsigned int version);


/* [GC:] EN: Read name on transform bound to target, using the caller SWF version.
 * Publish a managed snapshot in out or an error; owner thread.
 * RU: Прочитать name у transform, связанного с target, с учётом версии SWF.
 * Записать управляемую копию в out либо вернуть ошибку; поток-владелец. */
FVM_Result read_transform(FVM_Object &transform, FVM_Object &target, const FVM_Value &name, FVM_Value &out, unsigned int version);


/* [GC:] EN: Apply value to name of rooted transform and target for caller SWF version.
 * Validate type before publishing; request a stage update on success.
 * RU: Применить value к name удерживаемых transform и target с учётом версии SWF.
 * Проверить тип до записи; при успехе запросить обновление сцены. */
FVM_Result write_transform(FVM_Object &transform, FVM_Object &target, const FVM_Value &name, FVM_Value value, unsigned int version);
}
#endif
