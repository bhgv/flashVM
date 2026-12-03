/* Copyright (c) 2026 bhgv
 * EN: Apply authored tab indices and navigate focus within a captured movie scene.
 * RU: Применение авторского порядка Tab и перемещение фокуса по снимку сцены.
 */
#ifndef FVM_MOVIECLIP_TAB_FOCUS_HPP
#define FVM_MOVIECLIP_TAB_FOCUS_HPP /* Internal tab navigation contract. */
#include "../core/execution_work_scope.hpp"


/* [GC:] EN: Set clip's authored tab index or clear it on a seek when value is undefined.
 * The clip and its optional field own the resulting scalar properties.
 * RU: Записать индекс Tab для clip или снять при перемотке с undefined в value.
 * Скалярные свойства хранятся в клипе и его текстовом поле. */
FVM_Result fvm_movieclip_apply_tab_index(FVM_Object *clip, const FVM_Value &value);


/* [GC:] EN: Select the next attached focus candidate after Tab or Shift+Tab.
 * context owns scene. The caller retains scene nodes and work through callbacks.
 * RU: Выбрать следующий доступный узел фокуса по Tab или Shift+Tab.
 * context владеет scene. Вызывающий удерживает узлы scene и work на время колбэков. */
FVM_Result fvm_movieclip_tab_focus(FVM_Context *context, const fvm_detail::vector<FVM_Object *> &scene,
    FVM_ExecutionWorkScope &work);
#endif
