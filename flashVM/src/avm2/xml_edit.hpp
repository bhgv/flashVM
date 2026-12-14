/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stage E4X child list changes and their private parent edges.
 * RU: Подготавливать изменения списка детей E4X и их закрытых связей с родителями.
 */
#ifndef FVM_AVM2_XML_EDIT_HPP
#define FVM_AVM2_XML_EDIT_HPP
#include "xml_names.hpp"
#include "../standard/xml/xml_internal.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Retain a rooted source's namespace bindings on a clone inserted into receiver.
 * RU: Сохранить пространства удерживаемого источника на копии для receiver. */
FVM_Result xml_retain_bindings(FVM_Object &source, FVM_Object &clone, FVM_Object &receiver,
                               FVM_ExecutionWorkScope &work);


/* [GC:] EN: Prepare an independent tree or text node from a rooted XML item.
 * RU: Подготовить независимое дерево или текстовый узел из удерживаемого XML. */
FVM_Result xml_copy_edit_item(FVM_Object &item, FVM_Object &receiver, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Make a detached empty element of name, with an explicit default namespace.
 * RU: Создать отделённый пустой элемент name с явным пространством по умолчанию. */
FVM_Result xml_make_edit_element(FVM_Object &receiver, const XmlName &name, FVM_Value &out);


/* EN: Match an immediate child by expanded name, including non-elements for the full wildcard.
 * RU: Сопоставить ребёнка по полному имени, включая узлы прочих видов для полного шаблона. */
FVM_Result xml_child_matches(FVM_Object &node, const XmlName &name, FVM_ExecutionWorkScope &work, bool &found);


/* [GC:] EN: Stage and publish named removals across the element entries in value.
 * RU: Подготовить и опубликовать удаления по имени в элементах value. */
FVM_Result xml_delete_named(FVM_Object &value, const XmlName &name, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Choose an attribute spelling, adding any needed binding to staged declarations.
 * RU: Выбрать написание атрибута и подготовить нужное объявление пространства. */
FVM_Result xml_stage_attribute_key(FVM_Object &node, const XmlName &name, const FVM_Value *preferred,
                                   fvm_xml::Properties &declarations, FVM_ExecutionWorkScope &work,
                                   fvm_detail::string &key);


/* [GC:] EN: Create one missing attribute on node and append its wrapper to staged list entries.
 * RU: Создать один недостающий атрибут node и добавить обёртку в подготавливаемый список. */
FVM_Result xml_append_attribute(fvm_xml::Slots &entries, FVM_Object &node, const XmlName &name,
                                const FVM_Value &text, FVM_ExecutionWorkScope &work);


/* EN: Append a borrowed rooted child to ordered staging slots, within the node limit.
 * RU: Добавить удерживаемого ребёнка в подготовленный список в пределах лимита узлов. */
FVM_Result xml_push_child(fvm_xml::Slots &slots, const FVM_Value &value);


/* [GC:] EN: Populate caller-rooted insertion values from an XML or XMLList.
 * RU: Заполнить удерживаемые вызывающим значения вставки из XML или XMLList. */
FVM_Result xml_prepare_children(FVM_Object &value, FVM_Object &receiver, bool copy,
                                FVM_ExecutionWorkScope &work, fvm_detail::vector<FVM_Value> &incoming);


/* EN: Check staged children against the depth available below their rooted receiver.
 * RU: Сверить глубину подготовленных узлов с пределом под удерживаемым родителем. */
FVM_Result xml_check_child_depth(FVM_Object &node, const fvm_detail::vector<FVM_Value> &incoming,
                                 bool nested, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Insert at position or replace its child, publishing the complete order once.
 * RU: Вставить в position или заменить ребёнка, опубликовав полный порядок за один раз. */
FVM_Result xml_splice_children(FVM_Object &node, size_t position, bool replace,
                             const fvm_detail::vector<FVM_Value> &incoming, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Publish staged children and their parents after every allocation succeeds.
 * RU: Сохранить подготовленных детей и их родителей после завершения всех выделений. */
void xml_publish_children(FVM_Object &node, FVM_Object &data, fvm_xml::Slots &replacement, fvm_xml::ChildArrayUpdate &view);


/* [GC:] EN: Replace matching children, with optional creation and first-item retention.
 * RU: Заменить подходящих детей, при необходимости создать их или сохранить первый узел. */
FVM_Result xml_replace_named_children(FVM_Object &node, const XmlName &name, const fvm_detail::vector<FVM_Value> &incoming,
                                     bool preserve_first, FVM_ExecutionWorkScope &work, bool create_missing = true);
}
#endif
