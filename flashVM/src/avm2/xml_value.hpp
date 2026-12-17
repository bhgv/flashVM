/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 XML identities over the shared bounded XML tree.
 * RU: Идентичность AS3 XML поверх общего дерева XML с ограничениями.
 */
#ifndef FVM_AVM2_XML_VALUE_HPP
#define FVM_AVM2_XML_VALUE_HPP
#include "names.hpp"
#include "xml_names.hpp"
#include "../details/string.hpp"

#define FVM_AVM2_XML_SINGLE_ITEM_ERROR 1086U /* XML method requires a singleton XMLList. */

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
class Activation;
class Script; /* Owns the linked namespace table and traversal budget. */
struct Property; /* Verified QName or namespace-set span. */


/* [GC:] EN: Resolve an E4X selector against the frame's default URI and the
 * optional linked name set. Root out.alternates before executing the query.
 * RU: Разрешить имя E4X с пространством кадра и необязательным набором.
 * Удерживать out.alternates при исполнении запроса. */
FVM_Result xml_resolve_binding(Script &script, const Property *binding, const XmlName &selector,
                               const FVM_Value &default_uri, XmlName &out);


/* EN: Match an XML or XMLList value owned by context.
 * RU: Распознать XML или XMLList, принадлежащий context. */
bool xml_value(FVM_Context *context, const FVM_Value &value);


/* [GC:] EN: Concatenate rooted XML operands into a new XMLList of original items.
 * RU: Объединить удерживаемые операнды XML в XMLList с исходными элементами. */
FVM_Result xml_concat(FVM_Object &left, FVM_Object &right, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* EN: Decode a canonical index or saturate it at the supported XML bound.
 * RU: Прочитать канонический индекс и ограничить его пределом XML. */
bool xml_index(const FVM_Value &key, unsigned long &out);


/* [GC:] EN: Return one rooted result XML value per selected child or attribute.
 * A numeric key on a non-descendant read selects an index. Borrow key for the call.
 * RU: Вернуть элементы XML для выбранных дочерних узлов или атрибутов.
 * Числовой ключ при прямом чтении выбирает индекс. Ключ заимствуется на время вызова. */
FVM_Result xml_select(FVM_Object &value, const XmlName &name, bool deep,
                      FVM_ExecutionWorkScope &work, FVM_Value &out);


/* EN: Report direct named membership without allocating a selection.
 * RU: Проверить наличие имени без создания XMLList. */
FVM_Result xml_has_name(FVM_Object &value, const XmlName &name, FVM_ExecutionWorkScope &work, int &present);


/* [GC:] EN: Format the rooted value as simple text or XML markup, within work.
 * RU: Записать удерживаемый value как простой текст или разметку XML в пределах work. */
FVM_Result xml_format(FVM_Object &value, bool markup, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Create an XML wrapper for a retained tree node or reuse its existing wrapper.
 * RU: Создать обёртку удерживаемого узла XML либо вернуть существующую. */
FVM_Result xml_wrap_node(FVM_Context *context, FVM_Object *node, FVM_Object *&out);


/* [GC:] EN: Create an XML attribute carrying its plain string value.
 * RU: Создать атрибут XML с его строковым значением. */
FVM_Result xml_wrap_attribute(FVM_Context *context, const FVM_Value &value, FVM_Object *&out);


/* [GC:] EN: Look up a live attribute by spelling in its rooted element; cache the canonical wrapper.
 * RU: Найти живой атрибут по написанию в удерживаемом элементе, сохранив единую обёртку. */
FVM_Result xml_live_attribute(FVM_Object &node, const fvm_detail::string &key, const FVM_Value &text,
                              FVM_ExecutionWorkScope &work, FVM_Object *&out);


/* [GC:] EN: Borrow the attribute's owner until the next mutation, or return null after detachment.
 * RU: Заимствовать владельца атрибута до следующей правки или вернуть null после отсоединения. */
FVM_Object *xml_attribute_owner(const FVM_Object &attribute);


/* [GC:] EN: Refresh cached values after a committed named edit on node and detach removed attributes.
 * RU: После записи по имени обновить кеш значений node и отсоединить удалённые атрибуты. */
void xml_sync_attributes(FVM_Object &node);


/* [GC:] EN: Set a rooted attribute's managed text or detach it if text is null.
 * RU: Записать управляемый текст удерживаемому атрибуту либо отсоединить его при text == null. */
void xml_publish_attribute(FVM_Object &attribute, const FVM_Value *text);


/* [GC:] EN: Store an attribute's local name, URI and prefix from its rooted source element.
 * RU: Сохранить локальное имя, URI и префикс атрибута из удерживаемого элемента. */
FVM_Result xml_attribute_label(FVM_Object &attribute, FVM_Object &owner, const char *, size_t,
                               FVM_ExecutionWorkScope &);


/* [GC:] EN: Borrow an attribute's expanded name and lexical prefix while its wrapper is rooted.
 * RU: Заимствовать полное имя и префикс атрибута, пока обёртка удерживается. */
void xml_read_attribute_name(const FVM_Object &attribute, XmlName &name, FVM_Value &prefix);


/* [GC:] EN: Retain and publish name and prefix on a rooted attribute; errors leave its name intact.
 * RU: Сохранить имя и префикс удерживаемого атрибута, оставив имя прежним при ошибке. */
FVM_Result xml_store_attribute_name(FVM_Object &attribute, XmlName name, FVM_Value prefix);


/* [GC:] EN: Rename an attached or detached attribute, preserving the original wrapper.
 * RU: Переименовать прикреплённый или отсоединённый атрибут с сохранением обёртки. */
FVM_Result xml_rename_attribute(FVM_Object &attribute, const XmlName &name, const FVM_Value &prefix,
                                FVM_ExecutionWorkScope &work);


/* [GC:] EN: Return name(), localName() or namespace() for an XML item or singleton list.
 * RU: Вернуть name(), localName() или namespace() для узла XML либо списка из одного элемента. */
FVM_Result xml_inspect_name(FVM_Object &, const FVM_Value &, size_t, const FVM_Value *,
                            FVM_ExecutionWorkScope &, FVM_Value &);


/* [GC:] EN: Construct a managed Namespace for a root-retained URI and a counted prefix.
 * RU: Создать управляемый Namespace для удерживаемого URI и префикса заданной длины. */
FVM_Result xml_namespace_value(FVM_Context *context, FVM_Value uri, FVM_Value prefix, FVM_Value &out);


/* [GC:] EN: Create an empty list in context for a caller to fill before publishing.
 * RU: Создать пустой список в context для заполнения до публикации. */
FVM_Result xml_make_list(FVM_Context *context, FVM_Object *&list);


/* EN: Append a rooted XML entry, subject to the XML node count limit.
 * RU: Добавить удерживаемый элемент XML с проверкой лимита числа узлов. */
FVM_Result xml_list_add(FVM_Object &list, FVM_Object *entry);


/* [GC:] EN: Retain the origin and expanded name for resolving or extending a direct selection.
 * RU: Сохранить источник и полное имя для разрешения или расширения прямой выборки. */
FVM_Result xml_set_list_origin(FVM_Object &list, FVM_Object &source, const XmlName &name);


/* [GC:] EN: Deep-copy the XML tree or every item of an XMLList under the frame budget.
 * RU: Глубоко скопировать дерево XML или каждый элемент XMLList в пределах бюджета кадра. */
FVM_Result xml_copy(FVM_Object &value, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Dispatch tree inspection and copy methods. NOT_FOUND means another method.
 * RU: Вызвать метод обхода или копирования дерева. NOT_FOUND означает другое имя. */
FVM_Result xml_tree_call(FVM_Object &value, const FVM_Value &name, size_t count,
                         FVM_ExecutionWorkScope &work, FVM_Value &out);


/* [GC:] EN: Normalize text runs inside XML elements and XMLList entries, returning the input identity.
 * RU: Нормализовать текст внутри элементов XML и записей XMLList, вернув прежнюю обёртку. */
FVM_Result xml_normalize(FVM_Object &value, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* EN: Classify a supported XML/XMLList by element children and list membership.
 * Charge work for each examined child or entry and return its status.
 * RU: Определить наличие сложного содержимого по дочерним элементам и составу
 * списка XML/XMLList. Учесть каждый проверенный узел в work и вернуть статус. */
FVM_Result xml_complex_content(FVM_Object &value, FVM_ExecutionWorkScope &work, bool &complex);


/* EN: Get the shared tree node of an XML value. Attributes have no tree node.
 * RU: Получить общий узел дерева для XML. У атрибута нет узла дерева. */
FVM_Object *xml_node(const FVM_Object &value);


/* [GC:] EN: XML constructor, member calls and interpolation use the current frame budget.
 * RU: Конструктор XML, вызовы членов и подстановки используют бюджет текущего кадра. */
class XmlOperation
{
    Activation &frame_; /* Borrowed frame retains arguments and accounts for native work. */

  public:


    /* EN: Borrow frame for one native XML operation. / RU: Заимствовать кадр для операции XML. */
    explicit XmlOperation(Activation &frame) : frame_(frame) {}


    /* [GC:] EN: Construct or cast XML or XMLList from up to one operand.
     * RU: Создать или привести XML либо XMLList, используя не более одного операнда. */
    FVM_Result construct(GlobalNative id, size_t count, const FVM_Value *args, bool copy, FVM_Value &out);


    /* [GC:] EN: Call an admitted XML or XMLList method by a counted name.
     * RU: Вызвать поддерживаемый метод XML или XMLList по имени с длиной. */
    FVM_Result call(FVM_Object &value, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Read or install an XML notification callback on the receiver.
     * RU: Прочитать или установить обработчик уведомлений получателя XML. */
    FVM_Result notification_call(FVM_Object &, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);


    /* [GC:] EN: Notify a rooted target and its ancestors about a committed edit.
     * RU: Сообщить удерживаемому узлу и предкам об опубликованной правке. */
    FVM_Result notify(FVM_Object &target, const char *command, const FVM_Value &value, const FVM_Value &detail);


    /* [GC:] EN: Report direct child differences from a rooted pre-edit slot list.
     * RU: Сообщить об изменениях списка детей относительно удерживаемого списка до правки. */
    FVM_Result notify_children(FVM_Object &, const fvm_detail::vector<FVM_Value> &before);


    /* [GC:] EN: Call a public member through the XML prototype, with fallback for a missing method.
     * RU: Вызвать открытый член через прототип XML с подстановкой при отсутствии метода. */
    FVM_Result call_member(FVM_Object &value, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Call a String method for simple XML when no child shadows its name.
     * RU: Вызвать метод String для простого XML, если ребёнок не перекрывает имя. */
    FVM_Result call_simple_string(FVM_Object &value, const FVM_Value &name, size_t count,
                                 const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Compare rooted operands using E4X abstract equality and the frame budget.
     * RU: Сравнить удерживаемые операнды по правилам равенства E4X в пределах бюджета кадра. */
    FVM_Result equal(const FVM_Value &left, const FVM_Value &right, bool &matches);


    /* [GC:] EN: Evaluate contains for a rooted XML or XMLList with one candidate.
     * RU: Проверить contains для удерживаемого XML или XMLList с одним операндом. */
    FVM_Result contains(FVM_Object &value, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Inspect XML ownership or enumeration and expose its value identity.
     * RU: Проверить свойства и перечислимость XML и вернуть идентичность его значения. */
    FVM_Result property_call(FVM_Object &value, const FVM_Value &name, size_t count,
                             const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Delete or replace one ordered XMLList entry and update any live parent.
     * RU: Удалить или заменить запись XMLList с обновлением живого родителя. */
    FVM_Result edit_index(FVM_Object &value, unsigned long index, const FVM_Value *assigned, FVM_Value &out);


    /* [GC:] EN: Append to a directly selected child list and its single target parent.
     * RU: Добавить запись в прямую выборку детей и к её единственному родителю. */
    FVM_Result append_selected(FVM_Object &list, const FVM_Value &assigned);


    /* [GC:] EN: Resolve an empty direct selection before writing its named child or attribute.
     * RU: Разрешить пустую прямую выборку перед записью её именованного ребёнка или атрибута. */
    FVM_Result write_empty_selection(FVM_Object &list, const XmlName &name, const FVM_Value &assigned, FVM_Value &out);


    /* [GC:] EN: Insert or replace ordered children of an admitted XML receiver.
     * RU: Вставить или заменить детей допустимого узла XML с сохранением порядка. */
    FVM_Result child_call(FVM_Object &value, const FVM_Value &name, size_t count,
                          const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Rename a single XML node while preserving its identity and child names.
     * RU: Переименовать одиночный узел XML с сохранением идентичности и имён детей. */
    FVM_Result rename_call(FVM_Object &value, const FVM_Value &name, size_t count,
                           const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Inspect or edit a singleton's namespace declarations under the frame budget.
     * RU: Прочитать или изменить пространства одиночного узла в пределах бюджета кадра. */
    FVM_Result namespace_call(FVM_Object &value, const FVM_Value &name, size_t count,
                              const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Escape a literal's operand for attribute or element content.
     * RU: Экранировать операнд литерала для атрибута или содержимого элемента. */
    FVM_Result escape(const FVM_Value &source, bool attribute, FVM_Value &out);


    /* [GC:] EN: Convert one E4X key, preserving QName, attribute and numeric identity.
     * RU: Преобразовать ключ E4X, сохраняя QName, признак атрибута и числовой индекс. */
    FVM_Result selection_name(const FVM_Value &key, bool attribute, XmlName &out, bool numeric = false);


    /* [GC:] EN: Apply a verified property, with delete and deep selecting the
     * corresponding query. An assigned value updates the rooted receiver.
     * RU: Выполнить операцию над свойством, выбирая удаление или потомков.
     * Переданное значение записать удерживаемому получателю. */
    FVM_Result linked_selection(FVM_Object &value, const Property &binding, bool remove, bool deep,
                                 const FVM_Value *assigned, FVM_Value &out);


    /* [GC:] EN: Check a linked name on a rooted XML scope. Report membership through present.
     * RU: Проверить связанное имя в удерживаемой области XML, вернуть наличие через present. */
    FVM_Result linked_has(FVM_Object &value, const Property &binding, int &present);


    /* [GC:] EN: Update or delete a named child or attribute of a rooted XML target.
     * RU: Изменить или удалить именованный узел либо атрибут удерживаемого XML. */
    FVM_Result update_selection(FVM_Object &, const XmlName &, const FVM_Value *, FVM_Value &);


    /* [GC:] EN: Set a simple attribute to assigned, or delete it and report success in out.
     * RU: Записать простому атрибуту assigned либо удалить его с результатом в out. */
    FVM_Result update_attribute(FVM_Object &value, const XmlName &name,
                                const FVM_Value *assigned, FVM_Value &out);


    /* [GC:] EN: Convert assigned to managed attribute text, joining XMLList items with spaces.
     * RU: Преобразовать assigned в управляемый текст атрибута, разделив записи XMLList пробелом. */
    FVM_Result attribute_text(const FVM_Value &assigned, FVM_Value &text);
};
}
#endif
