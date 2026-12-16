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


/* [GC:] EN: Read a linked slot, class or method from its script global.
 * RU: Прочитать связанный слот, класс или метод из глобального объекта скрипта. */
FVM_Result read_global(Script &script, const Property &binding, FVM_Value &out);


/* EN: Find the public exported declaration of local in package in the given
 * movie. Return null if absent, internal or not yet visible. Charge the caller's work.
 * RU: Найти открытое объявление local пакета package в указанном фильме.
 * Вернуть null, если оно отсутствует, закрыто или ещё не видно. Учесть бюджет. */
FVM_Result public_global_trait(FVM_ExecutionWorkScope &work, const FVM_AVM2Movie &movie, const FVM_Value &package,
                               const FVM_Value &local, const Property *&out);


/* EN: Return the different movie plan of a script-global receiver of an exact package import.
 * RU: Вернуть другой план, которому принадлежит глобал для точного имени публичного пакета. */
FVM_AVM2Movie *external_global_plan(const Script &script, const Property &binding, const FVM_Value &receiver);


/* [GC:] EN: Read a slot or bind a method from the exporting script global in plan.
 * RU: Прочитать слот или связать метод с глобалом экспортирующего скрипта в plan. */
FVM_Result read_package_global(Script &script, const Property &binding, const FVM_Value &receiver,
                               FVM_AVM2Movie &plan, FVM_Value &out);


/* [GC:] EN: Write to a mutable exported slot using the declaring script's type.
 * RU: Записать в изменяемый экспортированный слот с учётом типа объявившего скрипта. */
FVM_Result write_package_global(Script &script, const Property &binding, const FVM_Value &receiver,
                                 FVM_AVM2Movie &plan, const FVM_Value &value, bool init);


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
