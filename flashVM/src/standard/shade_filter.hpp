/* Copyright (c) 2026 bhgv
 * EN: ActionScript filter objects for the shared shadow and bevel renderer.
 * RU: Объекты фильтров ActionScript для общего рендера теней и рельефа.
 */
#ifndef FVM_SHADE_FILTER_HPP
#define FVM_SHADE_FILTER_HPP /* Native render and script filter contracts. */
#include "../core/runtime.hpp"
#include "../render/display_effects.hpp"


/* EN: Lookup an exported shade filter's short class name, or null for a different filter.
 * RU: Получить имя класса эффекта или null для другого вида фильтра. */
const char *fvm_shade_filter_name(unsigned int kind);


/* EN: Recognize a native shade instance by its private kind and native clone method.
 * RU: Распознать нативный фильтр по закрытому типу и нативному методу clone. */
int fvm_shade_filter_kind(FVM_Object *filter);


/* [GC:] EN: Read a detached renderer model from an ActionScript shade filter.
 * RU: Прочитать независимые параметры рендера из фильтра ActionScript. */
FVM_Result fvm_shade_filter_read(FVM_Context *, FVM_Object *, FVM_DisplayFilter &, bool &);


/* [GC:] EN: Build a fresh typed object for the permitted shade filter in values.
 * RU: Создать отдельный объект нужного типа для параметров values. */
FVM_Result fvm_shade_filter_create(FVM_Context *, FVM_Object *, const FVM_DisplayFilter &, FVM_Object **);


/* [GC:] EN: Stage the shade filter classes beside BlurFilter and the other bitmap filters.
 * RU: Подготовить классы эффектов рядом с BlurFilter и остальными фильтрами. */
FVM_Result fvm_shade_filter_stage(FVM_Context *, FVM_Object *, FVM_Object *, FVM_Object *, FVM_Object *,
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &);


/* EN: Identify a shade filter callback for graph transfer. / RU: Определить обработчик фильтра при переносе. */
unsigned long fvm_shade_filter_callback_id(FVM_NativeFunction);


/* EN: Restore a valid callback ID after graph transfer. / RU: Восстановить обработчик фильтра по ID. */
FVM_NativeFunction fvm_shade_filter_callback_from_id(unsigned long);

#endif
