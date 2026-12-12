/* Copyright (c) 2026 bhgv
 * EN: Expose the shared native bitmap filters to typed AS3 code.
 * RU: Предоставить типизированному коду AS3 общие нативные фильтры.
 */
#ifndef FVM_AVM2_FILTERS_HPP
#define FVM_AVM2_FILTERS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Identify a filter instance owned by context, or return NoNative.
 * RU: Распознать экземпляр фильтра в context либо вернуть NoNative. */
GlobalNative filter_value_id(FVM_Context *context, const FVM_Value &value);


/* EN: Match one of the exported constant-only filter classes.
 * RU: Распознать один из классов констант фильтров. */
bool filter_option_class(GlobalNative id);


/* EN: Return the typed value for an exact filter option, or NOT_FOUND.
 * RU: Вернуть значение точной константы фильтра либо NOT_FOUND. */
FVM_Result read_filter_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Read a supported native filter property by its counted name.
 * RU: Прочитать поддерживаемое свойство фильтра по имени с длиной. */
FVM_Result read_filter_property(FVM_Object &filter, GlobalNative id, const FVM_Value &key, FVM_Value &out);


/* [GC:] EN: Produce an independent copy through the filter's native clone method.
 * RU: Создать независимую копию штатным методом clone фильтра. */
FVM_Result clone_filter(FVM_Object &filter, size_t count, FVM_Value &out);
}
#endif
