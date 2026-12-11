/* Copyright (c) 2026 bhgv
 * EN: Public and AS3-namespaced intrinsic methods and scalar properties.
 * RU: Публичные и относящиеся к пространству AS3 встроенные методы и свойства.
 */
#ifndef FVM_AVM2_CORE_MEMBERS_HPP
#define FVM_AVM2_CORE_MEMBERS_HPP
#include "names.hpp"

struct FVM_AVM2Movie;

namespace fvm_avm2
{
struct Property;


/* EN: Borrow the counted builtin name for a public or AS3 binding.
 * RU: Заимствовать имя встроенного члена для публичной привязки или AS3. */
FVM_Value core_member_key(const FVM_AVM2Movie &movie, const Property &binding);


/* EN: Match counted key to a terminated name. / RU: Сравнить ключ с именем. */
bool core_name(const FVM_Value &key, const char *name);


/* EN: Read a scalar property or constant, or return NOT_FOUND for other members.
 * RU: Прочитать свойство скаляра или константу. Для остальных вернуть NOT_FOUND. */
FVM_Result read_core_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out);


/* EN: Report the formal arity of a native member, or NO_METHOD on a miss.
 * RU: Вернуть формальную арность встроенного члена или NO_METHOD. */
size_t string_member_arity(const FVM_Value &key);
size_t math_member_arity(const FVM_Value &key);
size_t array_member_arity(const FVM_Value &key);


/* EN: Test whether receiver is native Array storage owned by context.
 * RU: Проверить, принадлежит ли хранилище Array в receiver контексту context. */
bool array_receiver(FVM_Context *context, const FVM_Value &receiver);


/* EN: Reject writes to Array's static sort constants. Return NOT_FOUND for other members.
 * RU: Отклонить запись в статические константы сортировки Array. Для остальных вернуть NOT_FOUND. */
FVM_Result protect_array_sort_option(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key);
}
#endif
