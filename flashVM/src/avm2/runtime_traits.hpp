/* Copyright (c) 2026 bhgv
 * EN: Resolve namespace-qualified operands against authored class layouts.
 * RU: Разрешать квалифицированные операнды в раскладках авторских классов.
 */
#ifndef FVM_AVM2_RUNTIME_TRAITS_HPP
#define FVM_AVM2_RUNTIME_TRAITS_HPP /* Guard the runtime trait resolver declarations. */
#include "class_layout.hpp"

namespace fvm_avm2
{
class Script; /* Owner of the current movie domain and traversal budget. */


/* EN: Check whether selection admits public dynamic properties, using an
 * optional linked namespace set instead of the expanded URI when present.
 * RU: Проверить доступ к открытым динамическим свойствам. При наличии
 * связанного набора пространств использовать его вместо URI. */
bool runtime_public_name(const XmlName &selector, const Property *set);


/* EN: Locate the exact class of a receiving instance across linked domains.
 * RU: Найти точный класс экземпляра-получателя в связанных доменах. */
ExternalBase runtime_instance_class(FVM_Context *context, const FVM_Value &value);


/* EN: Resolve name and optional linked set on klass, using lexical visibility.
 * Charge work to script and return an absent out for a missing trait. A
 * matching trait without the requested access side returns FVM_NOT_FOUND.
 * RU: Найти name в klass с учётом видимости из lexical и связанного набора.
 * Учесть поиск в бюджете script. Отсутствие передать через out, а отсутствие
 * нужной стороны найденного трейта вернуть как FVM_NOT_FOUND. */
FVM_Result resolve_runtime_trait(Script &script, size_t klass, size_t lexical, bool statics, const ExternalBase &start,
                                 const Property *set, const XmlName &name, MemberAccess access,
                                 const ClassMember *&out);
}
#endif
