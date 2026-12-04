/* FlashVM: shared counted-name comparison and keyword recognition without stack access. */
#ifndef FVM_AVM1_SCOPE_KEYWORDS_HPP
#define FVM_AVM1_SCOPE_KEYWORDS_HPP /* Private versioned namespace recognition guard. */
#include "../core/runtime.hpp"
#include "scope_keyword_constants.h"


/* Compare validated counted names using the pinned Flash lowercase map per UTF-16 unit. */
bool fvm_avm1_folded_name_equal(const fvm_detail::string &, const fvm_detail::string &);


/* EN: Mix the same case-folded units into a 32-bit seed without allocating.
 * RU: Смешать те же приведённые единицы с 32-битным началом без выделения памяти. */
unsigned long fvm_avm1_folded_name_hash(const fvm_detail::string &, unsigned long seed);


/* Match counted UCS2 text against an ASCII keyword, with optional pinned Flash folding. */
bool fvm_avm1_keyword_name(const fvm_detail::string &, const char *, size_t, bool sensitive);


/* Recognize the namespace fallback, retaining unloaded exact spelling and SWF6 availability. */
bool fvm_avm1_global_keyword(FVM_Context *, const fvm_detail::string &);


/* EN: Return the static canonical alias for a mixed-case name on a concrete
 * MovieClip under the loaded SWF policy. Return null for other keys.
 * RU: Вернуть статическое каноническое имя для ключа в смешанном регистре
 * экземпляра MovieClip загруженного SWF. Для других ключей вернуть null. */
const char *fvm_avm1_movieclip_classic_alias(FVM_Context *, FVM_Object *, const fvm_detail::string &);


/* Classify virtual presence without allocation, getters or reading scene provenance. */
unsigned int fvm_avm1_movieclip_path_kind(FVM_Context *, FVM_Object *, const fvm_detail::string &);
/* EN: Read paths and classic display aliases after ordinary own slots. A
 * matching alias invokes the normal named-member getter on the owner thread.
 * RU: Прочитать пути и классические свойства после собственных полей.
 * Сопоставленный псевдоним вызывает обычный getter в потоке владельца. */
FVM_Result
fvm_avm1_movieclip_path_property(FVM_Context *, FVM_Object *, const fvm_detail::string &, FVM_Value *, int *present);
#endif
