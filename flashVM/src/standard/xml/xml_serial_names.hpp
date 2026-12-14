/* Copyright (c) 2026 bhgv
 * EN: Resolve E4X names into the lexical bindings used by one serialization.
 * RU: Разрешать имена E4X в привязки одного прохода сериализации.
 */
#ifndef FVM_XML_SERIAL_NAMES_HPP
#define FVM_XML_SERIAL_NAMES_HPP /* E4X element spelling and declaration snapshot. */
#include "xml_internal.hpp"

namespace fvm_xml
{


/* [GC:] EN: Snapshot strings owned by the rooted XML tree for the writer's current element.
 * RU: Снимок строк удерживаемого дерева для записи текущего элемента. */
struct SerialNames
{
    fvm_detail::string label; /* Serialized name shared by the opening and closing tags. */
    Properties properties;    /* Attributes and declarations in output order. */
    Properties bindings;      /* Lexical declarations available to serialized children. */
};


/* [GC:] EN: Resolve labels and attributes against the emitted ancestor scope.
 * When detached, collect the visible declarations of the original parent for the outer tag.
 * RU: Разрешить метку и атрибуты по выведенным пространствам предков. При detached
 * добавить видимые объявления исходного родителя во внешний тег. */
FVM_Result serial_names(FVM_Object &node, const fvm_detail::string &label, const Properties &ancestors,
                        bool detached, FVM_ExecutionWorkScope &work, SerialNames &out);
}
#endif
