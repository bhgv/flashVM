/* Copyright (c) 2026 bhgv
 * EN: Share the runtime script-trait lookup between scope and property dispatch.
 * RU: Переиспользовать поиск глобальных трейтов в областях и свойствах.
 */
#ifndef FVM_AVM2_RUNTIME_GLOBALS_HPP
#define FVM_AVM2_RUNTIME_GLOBALS_HPP /* Guard the script lookup interface. */
#include "initializer.hpp"

namespace fvm_avm2
{
class Script; /* Provides the lexical block and work budget. */


/* EN: Return the entry owning receiver, or FVM_AVM2_NO_ENTRY.
 * RU: Найти запись для receiver либо вернуть FVM_AVM2_NO_ENTRY. */
size_t global_entry(const Script &script, const FVM_Value &receiver);


/* EN: Look up a runtime QName or linked namespace set. When entry names
 * an existing receiver, accept only its own traits. Otherwise use visible
 * definitions in the lexical block and domain. Borrow the result from movie.
 * RU: Найти динамический QName либо имя из набора пространств. Если задана
 * запись получателя, искать его трейты. Иначе искать доступное объявление
 * блока и домена. Результат заимствуется из плана фильма. */
FVM_Result runtime_global_trait(Script &script, size_t entry, const Property *set,
                                const XmlName &name, const Property *&out);
}
#endif
