/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stage namespace changes and moves of retained attribute spellings.
 * RU: Подготавливать изменения пространств и перенос имён удерживаемых атрибутов.
 */
#ifndef FVM_AVM2_XML_NAMESPACE_EDIT_HPP
#define FVM_AVM2_XML_NAMESPACE_EDIT_HPP
#include "xml_names.hpp"
#include "../details/hash_table.hpp"
#include "../details/string.hpp"

namespace fvm_avm2
{
typedef fvm_detail::map<fvm_detail::string, fvm_detail::string> XmlAttributeKeys; /* Old to new spellings. */


/* [GC:] EN: Add ns to the rooted element and preserve all expanded names under a new binding.
 * RU: Добавить ns удерживаемому элементу и сохранить полные имена при новой привязке. */
FVM_Result xml_add_namespace(FVM_Object &node, const FVM_Value &uri, const FVM_Value &prefix, FVM_ExecutionWorkScope &work);


/* EN: Report whether an element or attribute spelling uses the given prefix.
 * RU: Проверить, использует ли имя элемента или атрибута данный префикс. */
bool xml_uses_prefix(const char *text, size_t size, const fvm_detail::string &prefix, bool attribute);


/* [GC:] EN: Search rooted node and descendants, skipping branches that shadow the binding.
 * RU: Проверить удерживаемый узел и потомков, пропуская ветви с переобъявлением. */
FVM_Result xml_namespace_used(FVM_Object &node, const fvm_detail::string &key,
                              const fvm_detail::string &prefix, bool include_local, unsigned int depth,
                              FVM_ExecutionWorkScope &work, bool &used);


/* [GC:] EN: Move cached wrappers to staged keys and set their managed prefix. The caller publishes
 * matching lexical attributes immediately on success without any further fallible preparation.
 * RU: Перенести обёртки к подготовленным ключам и установить управляемый префикс.
 * После успеха вызывающий публикует совпадающие лексические атрибуты без новых выделений. */
FVM_Result xml_rekey_attribute_cache(FVM_Object &node, const XmlAttributeKeys &keys, FVM_Value prefix,
                                     FVM_ExecutionWorkScope &work);


/* [GC:] EN: Set the prefix slot already present on a rooted attribute; the value is managed.
 * RU: Изменить существующий слот префикса удерживаемого атрибута управляемым значением. */
void xml_publish_attribute_prefix(FVM_Object &attribute, const FVM_Value &prefix);
}
#endif
