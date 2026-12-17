/* Copyright (c) 2026 bhgv
 * EN: Input and selection for a display-list TextField on the VM owner thread.
 * RU: Ввод и выделение поля TextField из списка отображения в потоке владельца.
 */
#ifndef FVM_TEXT_EDIT_HPP
#define FVM_TEXT_EDIT_HPP /* Guard text focus and edit declarations. */
#include "../core/runtime.hpp"

struct FVM_TextHTMLRun; /* Paint metadata for a validated UTF-8 insertion. */


/* [GC:] EN: Publish a prepared insertion in args with paint spans relative to the inserted text.
 * RU: Выполнить подготовленную замену из args с диапазонами относительно вставки. */
FVM_Result fvm_textfield_replace_rich(FVM_Object &, const FVM_Value *args,
    const fvm_detail::vector<FVM_TextHTMLRun> &, FVM_Value &out);
/* [GC:] EN: Borrow the field behind a native display wrapper.
 * RU: Заимствовать поле из нативной обёртки списка отображения. */
FVM_Object *fvm_movieclip_text_field(FVM_Object *clip);


/* EN: Read the field's scalar type property without invoking user code.
 * RU: Прочитать тип поля без выполнения пользовательского кода. */
bool fvm_textfield_is_input(const FVM_Object *field);


/* [GC:] EN: Select UTF-16 boundaries. Update the native caret preview when show is set.
 * RU: Установить границы UTF-16. При show обновить отображение курсора. */
FVM_Result fvm_textfield_select(FVM_Context *context, FVM_Object *field, double anchor, double caret,
    bool show = true);


/* [GC:] EN: Hide the previous field's preview and restore the next field's stored selection.
 * RU: Скрыть выделение прежнего поля и восстановить сохранённое выделение нового. */
FVM_Result fvm_textfield_focus_preview(FVM_Context *context, FVM_Object *previous, FVM_Object *next);


/* [GC:] EN: Set the caret from a Unicode scalar picked in the shaped field.
 * RU: Установить курсор по позиции Unicode, найденной в раскладке. */
FVM_Result fvm_textfield_select_scalar(FVM_Context *context, FVM_Object *field, size_t scalar, bool extend);


/* EN: Read the two stored UTF-16 insertion positions, clamped to current text.
 * RU: Прочитать две позиции UTF-16 в пределах текущей строки. */
FVM_Result fvm_textfield_selection(FVM_Context *context, FVM_Object *field, size_t &anchor, size_t &caret);


/* [GC:] EN: Copy the selected plain text into the owner's string storage.
 * RU: Скопировать выделенный простой текст в хранилище строк владельца. */
FVM_Result fvm_textfield_selected_text(FVM_Object &field, FVM_Value &out);


/* [GC:] EN: Handle one navigation/edit key for the focused field.
 * RU: Обработать клавишу навигации или редактирования в активном поле. */
FVM_Result fvm_textfield_input_key(FVM_Context *context, unsigned key);


/* [GC:] EN: Replace the selected UTF-16 range and collapse it after the inserted value.
 * Borrow a String in the current context. Show the collapsed caret when requested.
 * RU: Заменить диапазон UTF-16 и свернуть его после вставки заимствованной строки.
 * Показать новый курсор, если это запросил вызывающий. */
FVM_Result fvm_textfield_replace_selected(FVM_Context *context, FVM_Object *field, const FVM_Value &value, bool show);


/* [GC:] EN: Implement TextField.replaceSel with the same edit path as host input.
 * RU: Реализовать TextField.replaceSel на общем пути редактирования. */
FVM_Result fvm_textfield_replace_selection(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Publish focus and deliver Selection callbacks using the native wrapper identity.
 * RU: Опубликовать фокус и доставить события Selection по нативной обёртке. */
FVM_Result fvm_selection_focus_clip(FVM_Context *, FVM_Object *);
#endif
