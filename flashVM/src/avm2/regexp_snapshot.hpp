/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve RegExp state in portable graphs without native PCRE2 storage.
 * RU: Сохранять состояние RegExp в переносимых графах без хранилища PCRE2.
 */
#ifndef FVM_AVM2_REGEXP_SNAPSHOT_HPP
#define FVM_AVM2_REGEXP_SNAPSHOT_HPP /* Private portable RegExp graph payload. */
#include "../core/runtime.hpp"

namespace fvm_avm2
{


/* EN: Copy object's Int32 cursor and AS3 flags to output. Source travels in the graph slot.
 * RU: Скопировать курсор Int32 и флаги AS3 из object в output. Исходник хранится в слоте графа. */
FVM_Result capture_regexp(const FVM_Object &object, fvm_detail::string &output);


/* EN: Check input's fixed size and flag bits before graph restoration.
 * RU: Проверить размер input и биты флагов до восстановления графа. */
bool regexp_snapshot_valid(const fvm_detail::string &input);


/* [GC:] EN: Recompile the private source of rooted object and restore input's flags and cursor.
 * Caller owns object; on failure no native resource is attached.
 * RU: Скомпилировать источник удерживаемого object и вернуть флаги и курсор input.
 * Объект принадлежит вызывающему. При ошибке ресурс не закрепляется. */
FVM_Result restore_regexp(FVM_Object &object, const fvm_detail::string &input);
}
#endif
