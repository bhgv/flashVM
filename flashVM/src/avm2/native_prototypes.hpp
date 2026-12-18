/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose domain-owned AVM2 prototypes and their callable methods.
 * RU: Предоставлять принадлежащие домену прототипы AVM2 и их вызываемые методы.
 */
#ifndef FVM_AVM2_NATIVE_PROTOTYPES_HPP
#define FVM_AVM2_NATIVE_PROTOTYPES_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Script;


/* [GC:] EN: Read the stable prototype of a supported rooted class token into out.
 * Return NOT_FOUND for other members or classes. New methods retain the lexical domain.
 * RU: Прочитать стабильный прототип удерживаемого класса в out.
 * Для других членов и классов вернуть NOT_FOUND. Новые методы удерживают лексический домен. */
FVM_Result read_native_prototype(Script &script, const FVM_Value &klass, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Read a counted name from Number's prototype, returning undefined for an absent property.
 * RU: Прочитать имя с длиной из прототипа Number и вернуть undefined для отсутствующего свойства. */
FVM_Result read_number_prototype_member(Script &script, const FVM_Value &name, FVM_Value &out);


/* EN: Check both native prototype links and the authored class chain for a borrowed candidate.
 * RU: Проверить нативные связи прототипа и цепочку авторских классов заимствованного значения. */
FVM_Result object_is_prototype(Script &script, const FVM_Value &receiver, const FVM_Value &candidate, FVM_Value &out);


/* EN: Report the length of an implemented XML method, or NO_METHOD for an unknown name.
 * RU: Вернуть длину сигнатуры реализованного метода XML либо NO_METHOD для неизвестного имени. */
size_t xml_method_arity(GlobalNative id, const FVM_Value &name);


/* [GC:] EN: Resolve a counted public method against the XML receiver's prototype.
 * The caller dispatches an original intrinsic in its current XML namespace.
 * RU: Найти открытый метод по ключу с длиной в прототипе получателя XML.
 * Вызывающий исполняет исходный встроенный метод в текущем пространстве XML. */
FVM_Result read_xml_prototype_method(Script &script, FVM_Object &value, const FVM_Value &name,
                                     FVM_Value &out, bool &intrinsic);


/* EN: Check whether an unqualified key is a member of the XML or XMLList prototype.
 * XML child queries are handled by the caller before this lookup.
 * RU: Проверить неквалифицированный ключ в прототипе XML или XMLList.
 * Поиск дочерних узлов XML выполняет вызывающий код. */
FVM_Result xml_prototype_has(Script &script, const FVM_Value &receiver, const FVM_Value &name, int &present);


/* [GC:] EN: Invoke a rooted Object prototype function on the supplied receiver.
 * Return the receiver for valueOf and a managed class label for toString.
 * RU: Вызвать удерживаемый метод прототипа Object для receiver.
 * Вернуть receiver для valueOf и управляемую метку класса для toString. */
FVM_Result call_object_prototype(Script &script, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);


/* EN: Test whether receiver is this script's rooted XML prototype.
 * RU: Проверить, является ли receiver удерживаемым прототипом XML текущего скрипта. */
bool is_xml_prototype(Script &script, const FVM_Value &receiver);
}
#endif
