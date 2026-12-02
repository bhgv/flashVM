/* Copyright (c) 2026 bhgv
 * EN: Input and selection for a display-list TextField on the VM owner thread.
 * RU: Ввод и выделение поля TextField из списка отображения в потоке владельца.
 */
#ifndef FVM_TEXT_EDIT_HPP
#define FVM_TEXT_EDIT_HPP /* Guard text focus and edit declarations. */
#include "../core/runtime.hpp"


/* [GC:] EN: Borrow the field behind a native display wrapper.
 * RU: Заимствовать поле из нативной обёртки списка отображения. */
FVM_Object *fvm_movieclip_text_field(FVM_Object *clip);


/* EN: Read the field's scalar type property without invoking user code.
 * RU: Прочитать тип поля без выполнения пользовательского кода. */
bool fvm_textfield_is_input(const FVM_Object *field);


/* [GC:] EN: Select UTF-16 boundaries and update the native caret preview.
 * RU: Установить границы UTF-16 и обновить нативное отображение курсора. */
FVM_Result fvm_textfield_select(FVM_Context *context, FVM_Object *field, double anchor, double caret);


/* [GC:] EN: Set the caret from a Unicode scalar picked in the shaped field.
 * RU: Установить курсор по позиции Unicode, найденной в раскладке. */
FVM_Result fvm_textfield_select_scalar(FVM_Context *context, FVM_Object *field, size_t scalar, bool extend);


/* EN: Read the two stored UTF-16 insertion positions, clamped to current text.
 * RU: Прочитать две позиции UTF-16 в пределах текущей строки. */
FVM_Result fvm_textfield_selection(FVM_Context *context, FVM_Object *field, size_t &anchor, size_t &caret);


/* [GC:] EN: Handle one navigation/edit key for the focused field.
 * RU: Обработать клавишу навигации или редактирования в активном поле. */
FVM_Result fvm_textfield_input_key(FVM_Context *context, unsigned key);


/* [GC:] EN: Implement TextField.replaceSel with the same edit path as host input.
 * RU: Реализовать TextField.replaceSel на общем пути редактирования. */
FVM_Result fvm_textfield_replace_selection(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Publish focus and deliver Selection callbacks using the native wrapper identity.
 * RU: Опубликовать фокус и доставить события Selection по нативной обёртке. */
FVM_Result fvm_selection_focus_clip(FVM_Context *, FVM_Object *);
#endif
