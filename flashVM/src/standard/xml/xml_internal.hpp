/* Copyright (c) 2026 bhgv
 * EN: Shared AVM1 XML node representation, parser and serializer contracts.
 * RU: Общая модель узлов AVM1 XML и контракты разбора и записи.
 */
#ifndef FVM_AVM1_XML_INTERNAL_HPP
#define FVM_AVM1_XML_INTERNAL_HPP /* Internal XML object and text processing declarations. */
#include "../../core/execution_work_scope.hpp"

#define FVM_XML_CLASS_VERSION 0x0008U /* Hide XML and XMLNode before SWF5. */
#define FVM_XML_NAMESPACE_VERSION 0x1000U /* Hide namespace members and idMap before SWF8. */
#define FVM_XML_NAME_BINDING 0x10000U /* Private E4X backing for names with no visible declaration. */
#define FVM_XML_ELEMENT 1U            /* AVM1 element nodeType. */
#define FVM_XML_TEXT 3U               /* AVM1 text nodeType. */
#define FVM_XML_INSTRUCTION 7U        /* E4X processing-instruction node. */
#define FVM_XML_COMMENT 8U            /* E4X comment node. */
#define FVM_XML_CDATA_MARK "cdata"    /* Private flag for literal E4X text serialization. */
#define FVM_XML_INSTRUCTION_DATA "instructionData" /* Private counted PI body, separate from its target. */
#define FVM_XML_INSTRUCTION_HEAD "instructionHead" /* Optional whitespace before an E4X PI target. */
#define FVM_XML_DOCUMENT 0U           /* Internal document container, exposed as nodeType 1. */
#define FVM_XML_MAX_BYTES (1024UL * 1024UL) /* Maximum counted source or output bytes. */
#define FVM_XML_MAX_DEPTH 128U        /* Maximum document tree depth. */
#define FVM_XML_MAX_NODES 65536U      /* Maximum parsed nodes in one document. */
#define FVM_XML_STATUS_CDATA (-2)    /* Unterminated CDATA section. */
#define FVM_XML_STATUS_PROLOG (-3)   /* Unterminated XML declaration. */
#define FVM_XML_STATUS_DOCTYPE (-4)  /* Unterminated document type declaration. */
#define FVM_XML_STATUS_COMMENT (-5)  /* Unterminated comment. */
#define FVM_XML_STATUS_ELEMENT (-6)  /* Malformed XML element or input text. */
#define FVM_XML_STATUS_RESOURCE (-7) /* Document exceeds the supported resource envelope. */
#define FVM_XML_STATUS_ATTRIBUTE (-8) /* Unterminated attribute value. */
#define FVM_XML_STATUS_UNCLOSED (-9) /* Start tag lacks its matching end tag. */
#define FVM_XML_STATUS_CLOSE (-10)   /* End tag has no matching start tag. */

namespace fvm_xml
{
typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties; /* Owned named AVM1 fields. */
typedef fvm_detail::map<fvm_detail::string, unsigned int> PropertyFlags; /* Own property flags. */
typedef fvm_detail::map<unsigned long, FVM_Value> Slots; /* Indexed managed node edges. */


/* [GC:] EN: Wrap a borrowed object as an AVM1 value. Null pointers become null.
 * RU: Обернуть заимствованный объект в AVM1. Пустой указатель становится null. */
inline FVM_Value object(FVM_Object *pointer)
{
    FVM_Value result;
    fvm_value_undefined(&result);
    result.type = pointer ? FVM_VALUE_OBJECT : FVM_VALUE_NULL;
    result.object = pointer;
    return result;
}


/* EN: Make an AVM1 numeric value. / RU: Создать числовое значение AVM1. */
inline FVM_Value number(double value)
{
    FVM_Value result;
    fvm_value_number(&result, value);
    return result;
}


/* [GC:] EN: Read private managed XML state, or null for a foreign object.
 * RU: Получить закрытое состояние XML или ноль для постороннего объекта. */
FVM_Object *state(FVM_Context *context, FVM_Object *node);


/* [GC:] EN: Read an own object-valued field, without running a getter.
 * RU: Прочитать собственное объектное поле без вызова геттера. */
FVM_Object *edge(const FVM_Object *owner, const char *name);


/* EN: Return the validated state record's internal node type.
 * RU: Вернуть внутренний тип узла из проверенной записи состояния. */
unsigned int kind(const FVM_Object *data);


/* EN: Read the stored name or text from validated XML state.
 * RU: Прочитать сохранённое имя или текст из проверенного состояния XML. */
FVM_Value label(const FVM_Object *data);


/* [GC:] EN: Initialize an unpublished node with the retained XMLNode prototype.
 * Text supplies the name for an element, or the value for a text node.
 * RU: Создать неопубликованный узел с сохранённым прототипом XMLNode.
 * text задаёт имя элемента или содержимое текстового узла. */
FVM_Result make_node(FVM_Context *context, FVM_Object *prototype, FVM_Object *node_prototype,
    unsigned int type, const FVM_Value &text, FVM_Object **out);


/* [GC:] EN: Store counted text as an own VM string without invoking script.
 * RU: Скопировать строку заданной длины в объект VM без вызова скрипта. */
FVM_Result store_text(FVM_Context *context, FVM_Object *owner, const fvm_detail::string &key,
    const char *text, size_t size);


/* [GC:] EN: Attach a newly constructed node to a parser-owned parent.
 * Both arguments are private state records retained by the active parser.
 * RU: Добавить новый узел к родителю парсера. Оба состояния удерживаются парсером. */
FVM_Result append_new(FVM_Object *parent_node, FVM_Object *parent_data, FVM_Object *child, FVM_Object *child_data);


/* [GC:] EN: Reparent a node before another child, or append it. Ignore cycles and an existing parent match.
 * RU: Переместить узел перед другим ребёнком или в конец. Не менять дерево при цикле или том же родителе. */
FVM_Result move_node(FVM_Context *context, FVM_Object *parent, FVM_Object *child, FVM_Object *before);


/* [GC:] EN: Detach node from its current parent while preserving sibling order.
 * RU: Отсоединить узел от текущего родителя с сохранением порядка соседей. */
FVM_Result remove_node(FVM_Context *context, FVM_Object *node);


/* [GC:] EN: Clone node attributes and optionally descendants into detached result.
 * RU: Скопировать атрибуты и при deep потомков в отдельный результат. */
FVM_Result clone_node(FVM_Context *context, FVM_Object *node, bool deep, FVM_Object **out,
    FVM_ExecutionWorkScope &work, unsigned int depth);


/* [GC:] EN: Prepare the persistent SWF8 ID map with the parsed subtree's IDs added.
 * RU: Подготовить постоянный индекс ID SWF8, добавив узлы нового дерева. */
FVM_Result stage_ids(FVM_Context *context, FVM_Object *document, FVM_Object *staged, FVM_Object *&map,
    Properties &entries);


/* [GC:] EN: Keep the exposed childNodes Array identity while publishing a revised list.
 * RU: Сохранить идентичность массива childNodes при публикации нового списка. */
struct ChildArrayUpdate
{
    FVM_Object *array; /* Borrowed cached native Array, if the script has already requested it. */
    Slots slots;      /* New authoritative indices, allocated before publishing the tree edit. */


    /* EN: Prepare a new indexed snapshot for an existing view. / RU: Подготовить снимок для существующего массива. */
    ChildArrayUpdate(FVM_Object *data, const Slots &children);


    /* EN: Publish the slots and length without allocation. / RU: Установить список и длину без выделения. */
    void publish();
};


/* [GC:] EN: Return the node's live childNodes Array, creating it on first use.
 * RU: Вернуть живой массив childNodes, создав его при первом чтении. */
FVM_Result child_array(FVM_Context *context, FVM_Object *data, FVM_Value *out);


/* [GC:] EN: Read source text into a detached document and report the Flash parse status.
 * RU: Разобрать текст в отдельном документе и вернуть статус в формате Flash. */
FVM_Result parse_into(FVM_Context *context, FVM_Object *document, FVM_Object *node_prototype,
    const FVM_Value &input, bool ignore_white, int &status, const FVM_XmlSettings *e4x = 0);


/* [GC:] EN: Parse counted XML bytes and publish document children and parse status.
 * RU: Разобрать XML заданной длины и заменить потомков и статус документа. */
FVM_Result parse(FVM_Context *context, FVM_Object *document, const FVM_Value &input);


/* [GC:] EN: Construct a document, including the selected prototype's first-use defaults.
 * RU: Создать документ и при первом использовании заполнить свойства выбранного прототипа. */
FVM_Result construct_document(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Invoke XML as a function or initialize an existing receiver during super().
 * RU: Вызвать XML как функцию или инициализировать существующий receiver при super(). */
FVM_Result invoke_document(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* EN: Decode XML's predefined and numeric entities into owned UTF-8 bytes.
 * RU: Декодировать стандартные и числовые ссылки XML в новый буфер UTF-8. */
FVM_Result unescape(const char *source, size_t size, fvm_detail::vector<char> &bytes);


/* [GC:] EN: Convert node to a counted XML string within the traversal/output limits.
 * RU: Преобразовать узел в строку XML с ограничениями обхода и размера. */
FVM_Result stringify(FVM_Context *context, FVM_Object *node, FVM_Value *out);


/* [GC:] EN: Write a rooted parsed tree, using its labels without AVM1 property access.
 * RU: Записать удерживаемое разобранное дерево по меткам без доступа к свойствам AVM1. */
FVM_Result stringify_tree(FVM_Context *context, FVM_Object *node, FVM_Value *out);


/* [GC:] EN: Collect namespace declarations into target, keeping closer bindings already present.
 * RU: Добавить объявления пространств в target с приоритетом уже найденных ближайших. */
FVM_Result namespace_bindings(FVM_Object *node, bool ancestors, Properties &target, FVM_ExecutionWorkScope &work,
                              bool visible_only = false, FVM_Object *copy_flags = 0);


/* EN: Report whether the attribute map retains this key only to resolve expanded names.
 * RU: Проверить, хранит ли карта ключ только для разрешения полных имён. */
bool name_binding(const FVM_Object &attributes, const fvm_detail::string &key);


/* [GC:] EN: Resolve a namespace declaration from the node and its ancestors.
 * reverse selects URI to prefix instead of prefix to URI.
 * RU: Найти объявление пространства имён по узлу и предкам. reverse ищет префикс по URI. */
FVM_Result namespace_value(FVM_Context *context, FVM_Object *node, const FVM_Value &term,
    bool reverse, FVM_Value *out);
}


/* [GC:] EN: Stage the XMLNode and XML classes before publishing standard bindings.
 * RU: Подготовить классы XMLNode и XML до публикации стандартных имён. */
FVM_Result fvm_xml_stage(FVM_Context *context, fvm_xml::Properties &globals);


/* EN: Identify XML callbacks in an owned graph. / RU: Определить обработчики XML в переносимом графе. */
unsigned long fvm_xml_callback_id(FVM_NativeFunction callback);


/* EN: Resolve an XML callback from its stable ID. / RU: Восстановить обработчик XML по ID. */
FVM_NativeFunction fvm_xml_callback_from_id(unsigned long id);
#endif
