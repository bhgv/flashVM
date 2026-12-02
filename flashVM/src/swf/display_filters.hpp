/* Copyright (c) 2026 bhgv
 * EN: Read the counted SWF FILTERLIST from a bounded tag reader.
 * RU: Разбор списка FILTERLIST из ограниченного тега SWF.
 */
#ifndef FVM_SWF_DISPLAY_FILTERS_HPP
#define FVM_SWF_DISPLAY_FILTERS_HPP /* Guard the shared placement/filter decoder. */
#include "reader.hpp"
#include "../render/display_effects.hpp"


/* EN: Consume a single filter list and return its native copies. Caller discards output on error.
 * RU: Прочитать один список фильтров в нативное представление. При ошибке результат отбрасывается. */
FVM_Result fvm_swf_read_filters(FVM_SWFReader &reader, fvm_detail::vector<FVM_DisplayFilter> &out);
#endif
