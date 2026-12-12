/* Copyright (c) 2026 bhgv
 * EN: Managed DisplacementMapFilter class and portable scene state.
 * RU: Управляемый класс DisplacementMapFilter и переносимое состояние сцены.
 */
#ifndef FVM_STANDARD_DISPLACEMENT_HPP
#define FVM_STANDARD_DISPLACEMENT_HPP /* Owners use the map only under a native guard. */
#include "geometry_support.hpp"
#include "../render/displacement.hpp"


/* EN: Index positions of normalized, private displacement state.
 * RU: Позиции в закрытом нормализованном состоянии смещения. */
enum FVM_DisplacementSlot
{
    FVM_DISPLACEMENT_MAP_SLOT,         /* Optional BitmapData edge. */
    FVM_DISPLACEMENT_MAP_X_SLOT,       /* Signed horizontal map point. */
    FVM_DISPLACEMENT_MAP_Y_SLOT,       /* Signed vertical map point. */
    FVM_DISPLACEMENT_COMPONENT_X_SLOT, /* Signed horizontal selector. */
    FVM_DISPLACEMENT_COMPONENT_Y_SLOT, /* Signed vertical selector. */
    FVM_DISPLACEMENT_SCALE_X_SLOT,     /* Finite horizontal multiplier. */
    FVM_DISPLACEMENT_SCALE_Y_SLOT,     /* Finite vertical multiplier. */
    FVM_DISPLACEMENT_MODE_SLOT,        /* Native out-of-range policy. */
    FVM_DISPLACEMENT_COLOR_SLOT,       /* Unsigned packed RGB. */
    FVM_DISPLACEMENT_ALPHA_SLOT,       /* Replacement alpha as a byte. */
    FVM_DISPLACEMENT_SLOT_COUNT        /* Exact portable field count. */
};


/* [GC:] EN: Write normalized settings and an optional map into an unpublished state record.
 * RU: Записать нормализованные параметры и карту в неопубликованную запись. */
void fvm_displacement_store(FVM_Object *, const FVM_Displacement &, FVM_Object *map);


/* [GC:] EN: Validate a record and borrow its managed map edge. No script getters are called.
 * RU: Проверить запись и заимствовать ссылку на карту без вызова геттеров скрипта. */
bool fvm_displacement_restore(FVM_Object *, FVM_Displacement &, FVM_Object *&map);


/* EN: Recognize a displacement filter without reading its public properties.
 * RU: Распознать фильтр смещения без чтения открытых свойств. */
bool fvm_displacement_instance(FVM_Context *context, FVM_Object *filter);


/* [GC:] EN: Extract operands from a filter belonging to context. False means unsupported state.
 * RU: Прочитать параметры фильтра из указанного контекста. False означает неподдерживаемое состояние. */
bool fvm_displacement_read(FVM_Context *, FVM_Object *, FVM_Displacement &, FVM_Object *&map);


/* [GC:] EN: Build a fresh filter with copied settings and a shared BitmapData map.
 * RU: Создать отдельный фильтр с копией параметров и общей картой BitmapData. */
FVM_Result fvm_displacement_create(FVM_Context *, FVM_Object *klass, const FVM_Displacement &, FVM_Object *map,
    FVM_Object **out);


/* [GC:] EN: Stage the class under flash.filters, capturing Point and BitmapFilter factories.
 * RU: Подготовить класс в flash.filters с удержанием фабрик Point и BitmapFilter. */
FVM_Result fvm_displacement_stage(FVM_Context *, FVM_Object *space, FVM_Object *bindings, FVM_Object *base,
    FVM_Object *function, fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors);


/* EN: Map class callbacks to and from stable graph IDs. / RU: Преобразовать обработчики класса в ID графа и обратно. */
unsigned long fvm_displacement_callback_id(FVM_NativeFunction);
FVM_NativeFunction fvm_displacement_callback_from_id(unsigned long);
#endif
