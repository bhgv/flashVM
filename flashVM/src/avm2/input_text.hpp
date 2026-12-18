/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver AS3 text input events from the native input pipeline.
 * RU: Доставлять события текстового ввода AS3 из штатного обработчика ввода.
 */
#ifndef FVM_AVM2_INPUT_TEXT_HPP
#define FVM_AVM2_INPUT_TEXT_HPP
#include "flashvm/flashvm.h"
#include "flashvm/value.h"

namespace fvm_avm2
{

/* [GC:] EN: Deliver the reading to System.ime before committing its candidate.
 * RU: Доставить строку чтения в System.ime перед подтверждением выбранного варианта. */
FVM_Result ime_composition_event(FVM_Context *context, const FVM_Value &reading);


/* [GC:] EN: Ask the focused TextField whether its text input default action may run.
 * RU: Проверить через событие TextField, разрешена ли вставка текста по умолчанию. */
FVM_Result text_input_event(FVM_Object &target, const FVM_Value &text, bool &allowed);


/* [GC:] EN: Notify AS3 listeners of an edit already published to the native field.
 * RU: Оповестить слушателей AS3 о правке, уже записанной в нативное поле. */
FVM_Result text_change_event(FVM_Object &target);
}
#endif
