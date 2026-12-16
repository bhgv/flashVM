/* Copyright (c) 2026 bhgv
 * [GC:] EN: Link exact interface contracts in other verified SWF plans.
 * RU: Связывать точные контракты интерфейсов из других проверенных планов SWF.
 */
#ifndef FVM_AVM2_FOREIGN_INTERFACES_HPP
#define FVM_AVM2_FOREIGN_INTERFACES_HPP
#include "class_layout.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
struct Linker;


/* EN: Retain the foreign interface closure of parent. A direct declaration also retains parent itself.
 * RU: Сохранить внешние интерфейсы parent. При прямом объявлении сохранить и сам parent. */
FVM_Result inherit_foreign_interfaces(Linker &linker, Class &klass, const ExternalBase &parent, bool direct);


/* EN: Verify that concrete owner satisfies all the interface requirements retained from outside its plan.
 * RU: Проверить внешние требования интерфейсов для конкретного класса owner. */
FVM_Result bind_foreign_interfaces(Linker &linker, size_t owner);


/* EN: Check a class or interface conversion against the original declaration, including other plans.
 * RU: Проверить приведение к исходному объявлению класса или интерфейса, включая другие планы. */
bool matches_authored_type(const FVM_AVM2Movie &domain, const FVM_Value &value, size_t klass);


/* EN: Resolve an exact interface-qualified property of receiver across plans under the current work budget.
 * Writes a borrowed implementing member or null when no matching contract exists.
 * RU: Разрешить точное квалифицированное имя интерфейса у receiver между планами в текущем бюджете.
 * Записать заимствованный член реализации либо null, если подходящего контракта нет. */
FVM_Result find_foreign_interface_member(const FVM_AVM2Movie &caller, const FVM_Value &receiver,
                                         const Property &binding, MemberAccess access, FVM_ExecutionWorkScope &work,
                                         const ClassMember *&out);
}
#endif
