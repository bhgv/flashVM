/* Copyright (c) 2026 bhgv
 * EN: Synchronize authored TextField variables with their owning AVM1 timeline.
 * RU: Синхронизация переменных TextField с содержащей шкалой AVM1.
 */
#ifndef FVM_TEXT_BINDING_HPP
#define FVM_TEXT_BINDING_HPP /* Guard owner-thread binding synchronization. */
#include "../core/runtime.hpp"


/* [GC:] EN: Read a bound variable or seed an absent variable with the current text.
 * RU: Прочитать связанную переменную либо заполнить отсутствующую текущим текстом. */
FVM_Result fvm_textfield_pull(FVM_Context *, FVM_Object *field);


/* [GC:] EN: Publish committed edits through the active variable binding.
 * RU: Опубликовать сохранённую правку через действующую связь с переменной. */
FVM_Result fvm_textfield_push(FVM_Context *, FVM_Object *field);
#endif
