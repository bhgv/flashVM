/* Copyright (c) 2026 bhgv
 * EN: Public and AS3-namespaced intrinsic methods and scalar properties.
 * RU: Публичные и относящиеся к пространству AS3 встроенные методы и свойства.
 */
#ifndef FVM_AVM2_CORE_MEMBERS_HPP
#define FVM_AVM2_CORE_MEMBERS_HPP
#include "names.hpp"
#include "flashvm/avm2_api_profile.h"

struct FVM_AVM2Movie;

namespace fvm_avm2
{


/* EN: Report the declared arity of a numeric instance method, or NO_METHOD.
 * RU: Вернуть объявленную арность метода числа либо NO_METHOD. */
size_t number_member_arity(const FVM_Value &key);


/* EN: Read a public Number, int or uint constant from its class ID.
 * RU: Прочитать открытую константу Number, int или uint по ID класса. */
FVM_Result read_number_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out);


/* EN: Identify receivers handled by the intrinsic method dispatcher.
 * RU: Определить получателей, обслуживаемых диспетчером встроенных методов. */
bool intrinsic_receiver(FVM_Context *context, const FVM_Value &receiver);
struct Property;


/* EN: Borrow the builtin name, accepting binary interfaces for a ByteArray receiver.
 * RU: Заимствовать имя встроенного члена с учётом интерфейсов получателя ByteArray. */
FVM_Value amf_member_key(const FVM_AVM2Movie &, const Property &, const FVM_Value &);
FVM_Value core_member_key(const FVM_AVM2Movie &movie, const Property &binding, bool binary = false);


/* EN: Match counted key to a terminated name. / RU: Сравнить ключ с именем. */
bool core_name(const FVM_Value &key, const char *name);


/* EN: Read a scalar property or constant in context on receiver, identified by key,
 * using caller SWF version. Write out on success; NOT_FOUND for unknown members.
 * RU: Прочитать свойство или константу receiver по key в context с учётом
 * версии SWF вызывающего; при успехе записать out, иначе NOT_FOUND для неизвестного. */
FVM_Result read_core_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out,
                            unsigned int version, FVM_AVM2ApiProfile profile);


/* EN: Report the formal arity of a native member, or NO_METHOD on a miss.
 * RU: Вернуть формальную арность встроенного члена или NO_METHOD. */
size_t string_member_arity(const FVM_Value &key);
size_t math_member_arity(const FVM_Value &key);
size_t array_member_arity(const FVM_Value &key, FVM_AVM2ApiProfile level);


/* EN: Return the effective FP19 single-element edit arity for Array or Vector.
 * RU: Вернуть доступную с FP19 арность правки одного элемента Array или Vector. */
size_t collection_edit_arity(const FVM_Value &key, FVM_AVM2ApiProfile level);


/* EN: Test whether receiver is native Array storage owned by context.
 * RU: Проверить, принадлежит ли хранилище Array в receiver контексту context. */
bool array_receiver(FVM_Context *context, const FVM_Value &receiver);


/* EN: Reject writes to native class constants. Return NOT_FOUND for other members.
 * RU: Отклонить запись в константы нативного класса. Для остальных вернуть NOT_FOUND. */
FVM_Result protect_core_constant(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key);
}
#endif
