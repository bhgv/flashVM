/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain and project live DisplayObject states of an AVM2 button.
 * RU: Удерживать и показывать объекты состояний кнопки AVM2.
 */
#ifndef FVM_MOVIECLIP_BUTTON_STATES_HPP
#define FVM_MOVIECLIP_BUTTON_STATES_HPP /* Private native scene bridge. */
#include "../core/runtime.hpp"


/* [GC:] EN: Borrow the state table of clip, or null before programmatic initialization.
 * RU: Заимствовать таблицу состояний clip либо вернуть null до инициализации из скрипта. */
FVM_Object *fvm_button_states(FVM_Object *clip);


/* [GC:] EN: Install the four nullable, rooted DisplayObjects on a new button clip.
 * Initialize Up and preserve the empty-hit fallback for authored SWF art.
 * On failure publish no states.
 * RU: Установить четыре удерживаемых объекта или null для новой кнопки.
 * Подготовить Up и сохранить проверку видимой графики при пустом кадре
 * попадания SWF. При ошибке состояния не публикуются. */
FVM_Result fvm_button_init_states(FVM_Object &clip, FVM_Object *const *items, bool authored = false);


/* [GC:] EN: Replace slot in clip. If currently displayed, switch scene ownership atomically.
 * The caller validates and retains child, which may be null.
 * RU: Заменить slot в clip. Для текущего состояния согласованно изменить владение.
 * Вызывающий проверяет и удерживает child, который может быть null. */
FVM_Result fvm_button_write_state(FVM_Object &clip, unsigned int slot, FVM_Object *child);


/* [GC:] EN: Select the live child for a valid visual frame of the rooted clip.
 * RU: Выбрать живой объект указанного видимого состояния удерживаемого clip. */
FVM_Result fvm_button_select_state(FVM_Object &clip, unsigned int frame);


/* [GC:] EN: Test the independent retained hit state in clip's coordinate system.
 * Writes hit on success, without changing its parent or executing scripts.
 * RU: Проверить отдельное состояние попадания в координатах clip.
 * Записать hit без изменения родителя и без выполнения скриптов. */
FVM_Result fvm_button_state_hit(FVM_Object &clip, double x, double y, bool &hit);
#endif
