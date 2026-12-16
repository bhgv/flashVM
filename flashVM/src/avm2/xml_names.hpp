/* Copyright (c) 2026 bhgv
 * EN: Share the expanded E4X name representation between linking and XML operations.
 * RU: Использовать общую модель полного имени E4X при связывании и операциях XML.
 */
#ifndef FVM_AVM2_XML_NAMES_HPP
#define FVM_AVM2_XML_NAMES_HPP
#include "flashvm/value.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
struct XmlName
{
    FVM_Value local;    /* Counted local name or numeric key for indexed reads. */
    FVM_Value uri;      /* Counted namespace URI, null for any namespace, undefined for the lexical default. */
    bool attribute;     /* Select attributes independently of the default namespace. */
    bool indexed;       /* The caller admits canonical numeric list indices. */
    FVM_Object *alternates; /* [GC:] Borrowed, rooted object with additional counted URIs. */
    const FVM_Object *protected_namespace; /* [GC:] Namespace operand retaining a verified class identity. */


    /* EN: Prepare an unqualified selector. / RU: Подготовить неквалифицированное имя. */
    XmlName() : local(), uri(), attribute(false), indexed(false), alternates(0), protected_namespace(0)
    {
    }
};


/* EN: Supply the default namespace and normalize an unqualified wildcard for traversal.
 * RU: Подставить пространство по умолчанию и нормализовать неквалифицированный шаблон. */
XmlName resolve_xml_name(const XmlName &name, const FVM_Value &default_uri);


/* EN: Return an empty namespace or decode a QName without calling guest code.
 * RU: Получить пустое пространство или разобрать QName без вызова гостя. */
FVM_Value empty_xml_uri();
bool xml_qname(FVM_Context *, const FVM_Value &, XmlName &);


/* EN: Validate a simple XML local name without accepting a prefix or numeric index.
 * RU: Проверить простое локальное имя XML без префикса и числового индекса. */
bool xml_local_name(const FVM_Value &name);


/* EN: Test whether a lexical XML field is a namespace declaration.
 * RU: Проверить, является ли лексическое поле XML объявлением пространства имён. */
bool xml_namespace_declaration(const char *, size_t);


/* [GC:] EN: Borrow the URI of a name's prefix by walking the rooted node and its ancestors.
 * RU: Заимствовать URI префикса, обходя удерживаемый узел и его предков. */
FVM_Result xml_namespace_uri(FVM_Object &, const char *, size_t, bool, FVM_ExecutionWorkScope &, FVM_Value &,
                             bool *declared = 0, bool visible_only = false);


/* EN: Match an expanded name in a rooted tree; charge namespace resolution to work.
 * RU: Сопоставить полное имя в удерживаемом дереве и учесть поиск пространства в work. */
FVM_Result match_xml_name(FVM_Object &, const char *, size_t, const XmlName &,
                           FVM_ExecutionWorkScope &, bool &);
}
#endif
