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


/* [GC:] EN: Bind a new or restored TextField using the native filter registry, if installed.
 * RU: Привязать новый или восстановленный TextField к нативным классам фильтров при их наличии. */
bool fvm_clip_filters_install_textfield(FVM_Context *, FVM_Object *);


/* [GC:] EN: Direct native access for AVM2 display traits. It does not depend
 * on the AVM1 prototype chain or a script-created shadow property.
 * RU: Прямой нативный доступ к свойствам AVM2. Не зависит от цепочки
 * прототипов AVM1 или одноимённого свойства, созданного скриптом. */
FVM_Result fvm_clip_effect_read(FVM_Context *context, FVM_Object *clip, bool filters, FVM_Value &out);
FVM_Result fvm_clip_effect_write(FVM_Context *context, FVM_Object *clip, bool filters, const FVM_Value &value);


/* EN: Read the explicit cache preference in display state without running script or allocating.
 * RU: Прочитать явный признак кэша из состояния сцены без вызовов скрипта и выделения памяти. */
bool fvm_clip_cache_requested(const FVM_Object *state);


/* EN: Include implicit bitmap caching from filters in the internal display state.
 * RU: Учесть неявное растровое кэширование фильтров во внутреннем состоянии сцены. */
bool fvm_clip_uses_bitmap_cache(const FVM_Object *state);


/* [GC:] EN: Decode SWF or script settings and fill the zero-initialized array of borrowed maps.
 * RU: Декодировать параметры SWF или скрипта и заполнить обнулённый массив заимствованных карт. */
FVM_Result fvm_clip_filter_values(FVM_Object *, const FVM_Value &, fvm_detail::vector<FVM_DisplayFilter> &,
    FVM_Object **maps);


/* EN: Identify a filters accessor for graph transport. / RU: Определить обработчик filters для переноса. */
unsigned long fvm_clip_filter_callback_id(FVM_NativeFunction);


/* EN: Restore a known filters accessor ID. / RU: Восстановить обработчик filters по ID. */
FVM_NativeFunction fvm_clip_filter_callback_from_id(unsigned long);

#endif
