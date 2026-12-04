/* Copyright (c) 2026 bhgv
 * EN: Bind SWF8 display filters and share authored and assigned filter models.
 * RU: Привязка фильтров сцены SWF8 и общая модель авторских и присвоенных эффектов.
 */
#ifndef FVM_CLIP_FILTERS_HPP
#define FVM_CLIP_FILTERS_HPP /* Private display filter bindings. */
#include "../core/runtime.hpp"
#include "../render/display_effects.hpp"


/* [GC:] EN: Install the SWF8 filters accessor with retained native filter constructors.
 * RU: Установить свойство filters SWF8 и сохранить нативные конструкторы фильтров. */
void fvm_clip_filters_install(FVM_Object *, FVM_Object *);


/* [GC:] EN: Decode the retained SWF wire list or script-assigned snapshots for the renderer.
 * RU: Декодировать список SWF или присвоенные из скрипта снимки для рендера. */
FVM_Result fvm_clip_filter_values(FVM_Object *, const FVM_Value &, fvm_detail::vector<FVM_DisplayFilter> &);


/* EN: Identify a filters accessor for graph transport. / RU: Определить обработчик filters для переноса. */
unsigned long fvm_clip_filter_callback_id(FVM_NativeFunction);


/* EN: Restore a known filters accessor ID. / RU: Восстановить обработчик filters по ID. */
FVM_NativeFunction fvm_clip_filter_callback_from_id(unsigned long);

#endif
