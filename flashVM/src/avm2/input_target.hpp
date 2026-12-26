/* Copyright (c) 2026 bhgv
 * EN: Resolve AS3 input recipients using the native painter order and geometry.
 * RU: Определять цели ввода AS3 по нативному порядку отрисовки и геометрии.
 */
#ifndef FVM_AVM2_INPUT_TARGET_HPP
#define FVM_AVM2_INPUT_TARGET_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Bounds the native traversal. */

namespace fvm_avm2
{


/* [GC:] EN: Query painted descendants at stage coordinates using rooted caller's origin.
 * When restricted is true, report inaccessible hits. Otherwise return an Array
 * of accessible hits in painter order. Charge work for traversal.
 * RU: Найти закрашенных потомков в координатах Stage с учётом источника caller. При restricted=true
 * сообщить о недоступных объектах, иначе вернуть Array доступных объектов
 * в порядке отрисовки. Учесть обход в work. */
FVM_Result objects_at_point(FVM_Object &container, FVM_Object *caller, double x, double y, bool restricted,
                           FVM_ExecutionWorkScope &work, FVM_Value &out);

/* EN: Match an interactive display property and its native storage key.
 * A null clip matches any receiver type for static lookup.
 * RU: Вернуть ключ хранения свойства интерактивного объекта.
 * При clip=null тип получателя не проверяется. */
const char *input_property(const FVM_Value &name, FVM_Object *clip = 0);


/* EN: Read key in clip or return the corresponding Flash default.
 * RU: Прочитать key у clip либо вернуть соответствующее значение по умолчанию. */
bool input_enabled(FVM_Object *clip, const char *key);


/* EN: Convert value to Boolean and store the native key on the rooted target.
 * RU: Преобразовать value в Boolean и сохранить под нативным ключом у удерживаемого target. */
FVM_Result write_input_property(FVM_Object &target, const char *key, FVM_Value value);


/* [GC:] EN: Read or replace a Sprite's hit area on the rooted target. A null
 * value clears the traced reference. Reads return the same Sprite identity.
 * RU: Прочитать или заменить область попадания удерживаемого Sprite.
 * Null очищает ссылку. Чтение возвращает исходный Sprite. */
FVM_Result read_hit_area(FVM_Object &target, FVM_Value &out);
FVM_Result write_hit_area(FVM_Object &target, FVM_Value value);


/* EN: Read the opt-in flag on the actual click target. Missing flags are false.
 * RU: Прочитать разрешение у цели щелчка. Отсутствующий флаг равен false. */
bool double_click_enabled(FVM_Object &target);


/* [GC:] EN: Find the frontmost eligible target of stage at x and y. With no hit the
 * target is Stage. The owner pins or roots the returned object before running guest code.
 * RU: Найти переднюю доступную цель Stage в точке x, y. При промахе целью будет Stage.
 * Владелец удерживает результат до вызова гостевого кода. */
FVM_Result pointer_target(FVM_Object &stage, double x, double y, FVM_ExecutionWorkScope &work, FVM_Object *&out);


/* [GC:] EN: Pick beneath a dragged Sprite, excluding its own subtree, or read its last drop.
 * With remember, retain the result on the Sprite before clearing the live drag.
 * RU: Найти объект под Sprite вне его поддерева либо прочитать результат сброса.
 * С remember сохранить результат у Sprite до завершения перетаскивания. */
FVM_Result read_drop_target(FVM_Object &sprite, FVM_ExecutionWorkScope &work, FVM_Value &out, bool remember = false);


/* [GC:] EN: Borrow the nearest clickable ancestor that accepts focus, or null.
 * RU: Заимствовать ближайшего предка, принимающего фокус, либо вернуть null. */
FVM_Result pointer_focus_target(FVM_Object &stage, FVM_Object *hit, FVM_ExecutionWorkScope &work, FVM_Object *&out);


/* EN: Check movie ancestry against the canonical root with no callbacks or allocations.
 * RU: Проверить принадлежность корню основного фильма без выделения памяти и вызовов. */
bool attached_to_stage(FVM_Object *clip);


/* [GC:] EN: Borrow the interactive keyboard focus on the active stage, if any.
 * RU: Заимствовать текущий интерактивный объект в фокусе активной сцены, если он есть. */
FVM_Result input_focus(FVM_Object &stage, FVM_Object *&out);


/* [GC:] EN: Convert x, y in place from Stage pixels to target-local pixels.
 * Spatial ancestry uses the shared C ABI; hidden or singular inverse yields NaN.
 * RU: Преобразовать x, y из пикселей Stage в локальные пиксели target.
 * Пространственная цепочка использует общий C ABI; скрытый или вырожденный луч даёт NaN. */
FVM_Result target_local(FVM_Object &target, double &x, double &y);
}
#endif
