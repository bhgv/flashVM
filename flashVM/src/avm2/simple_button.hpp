/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind the AS3 SimpleButton constructor and typed state properties.
 * RU: Связать конструктор SimpleButton и типизированные свойства состояний AS3.
 */
#ifndef FVM_AVM2_SIMPLE_BUTTON_HPP
#define FVM_AVM2_SIMPLE_BUTTON_HPP /* Private AVM2 button interface. */
#include "../core/runtime.hpp"

namespace fvm_avm2
{
class Script; /* Calling domain and rooted work scope. */


/* [GC:] EN: Construct a detached button in script's domain from the borrowed args.
 * RU: Создать отдельную кнопку в домене script с данными аргументами args. */
FVM_Result construct_button(Script &script, size_t count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Invoke the button base constructor on the retained clip.
 * RU: Вызвать базовый конструктор кнопки для удерживаемого clip. */
FVM_Result initialize_button(FVM_Object &clip, size_t count, const FVM_Value *args);


/* EN: Return the state selector for name, or zero when absent on clip.
 * A null clip queries the declared property names.
 * RU: Вернуть номер состояния name или ноль, если у clip нет свойства.
 * Нулевой clip запрашивает объявления свойств. */
unsigned int button_state_property(FVM_Object *clip, const FVM_Value &name);


/* [GC:] EN: Borrow the state object of clip, or produce null for an unset slot.
 * RU: Заимствовать объект состояния clip либо вернуть null для пустого слота. */
FVM_Result read_button_state(FVM_Object &clip, unsigned int slot, FVM_Value &out);


/* [GC:] EN: Coerce value and set slot on clip, raising on type or ancestry errors.
 * RU: Привести value и установить slot в clip, выдавая исключение типа или цикла. */
FVM_Result write_button_state(FVM_Object &clip, unsigned int slot, FVM_Value value);


/* EN: Inspect the native menu flag of a live button or MovieClip. Missing flags default to false.
 * RU: Прочитать нативный флаг меню кнопки или MovieClip. Отсутствующий флаг равен false. */
bool tracks_menu(FVM_Object *clip);


/* [GC:] EN: Convert value to Boolean and set the menu policy on the target.
 * RU: Привести value к Boolean и задать режим меню цели. */
FVM_Result write_menu_tracking(FVM_Object &clip, FVM_Value value);
}
#endif
