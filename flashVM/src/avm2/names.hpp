/* Copyright (c) 2026 bhgv
 * EN: Counted ABC names, with distinct identities for private namespaces.
 * RU: Имена ABC с учётом длины и отдельными идентификаторами закрытых пространств.
 */
#ifndef FVM_AVM2_NAMES_HPP
#define FVM_AVM2_NAMES_HPP
#include "types.hpp"
#include "../details/vector.hpp"

struct FVM_ABCLayout; /* Structural locations in a single ABC. */

namespace fvm_avm2
{
#include "global_native.inc"


/* EN: A resolved namespace entry with ABC-local identity.
 * RU: Запись пространства имён с идентификатором в пределах ABC. */
struct Namespace
{
    size_t identity;           /* Canonical pool index; private entries keep their own index. */
    size_t package;            /* Interned package namespace in the movie domain, or zero. */
    size_t id;                 /* Unique movie-local identity for instance lookup. */
    unsigned long uri;         /* String index of the exact namespace URI. */
    unsigned int kind;         /* Encoded namespace kind. */
    unsigned int packages;     /* Approved host package flags; zero for other namespaces. */
};


/* EN: A contiguous range of namespace references owned by Names.
 * RU: Непрерывный диапазон ссылок на пространства, принадлежащий Names. */
struct NamespaceSet
{
    size_t first;      /* First index in namespace_members. */
    size_t count;      /* Number of concrete namespace references. */
    bool any_namespace; /* The set contains the wildcard namespace index zero. */
};


/* EN: Static name information usable by the profile's linker.
 * RU: Статическое имя, поддерживаемое связыванием этого профиля. */
struct Name
{
    unsigned long text;  /* String index; zero for wildcard or unsupported runtime name. */
    unsigned long attribute_text; /* XML attribute spelling, outside ordinary traits. */
    unsigned long space; /* Namespace index for QName or set index for Multiname. */
    unsigned long generic_base; /* TypeName base index; zero for all ordinary names. */
    unsigned long generic_argument; /* TypeName parameter index; zero denotes wildcard *. */
    Type type;           /* Scalar type if builtin_type is true. */
    GlobalNative native; /* Recognized global name, independent of user traits. */
    bool qualified;      /* Named QName rather than namespace-set Multiname. */
    bool public_member;  /* The lookup includes the empty public namespace. */
    bool byte_array_member; /* The name includes a native binary I/O interface namespace. */
    bool dispatcher_member; /* The name includes the exact IEventDispatcher namespace. */
    bool as3_member;     /* The name includes the AS3 builtin namespace. */
    bool late_member;    /* Local name is on the operand stack. */
    bool late_namespace; /* Namespace is on the operand stack. */
    bool builtin_type;   /* The name denotes a recognized scalar type. */
    bool xml_attribute;  /* QNameA or MultinameA lookup. */
    bool xml_wildcard;   /* Static wildcard local name. */
    bool xml_any_namespace; /* QName uses namespace zero, denoting any namespace. */
};


/* EN: Parsed names, scoped to one ABC and borrowing only its string data.
 * RU: Разобранные имена одного ABC, использующие его строки без копирования. */
struct Names
{
    fvm_detail::vector<Namespace> spaces;      /* Index by namespace pool. */
    fvm_detail::vector<NamespaceSet> sets;     /* Index by namespace-set pool. */
    fvm_detail::vector<size_t> namespace_members; /* Canonical indices of set entries. */
    fvm_detail::vector<Name> values;           /* Index by multiname pool. */
};


/* EN: Read names from data, using strings decoded from the same layout.
 * Charge table storage to limit. All borrowed bytes belong to data.
 * RU: Прочитать имена data по layout и ранее прочитанным strings.
 * Размер таблиц списывается из limit. Байты принадлежат data. */
FVM_Result read_names(const unsigned char *data, size_t size, const FVM_ABCLayout &layout,
                      const fvm_detail::vector<FVM_Value> &strings, size_t &limit, Names &out);


/* EN: Validate all retained TypeName links, including forward references and
 * cycles, using at most limit temporary bytes; does not resolve runtime classes.
 * RU: Проверить все ссылки TypeName, включая ссылки вперёд и циклы,
 * используя не более limit временных байтов; не разрешает классы исполнения. */
FVM_Result validate_generic_names(const Names &names, size_t limit);


/* EN: Resolve a type index in names, rejecting unknown types for execution.
 * RU: Разрешить индекс типа в names. Неизвестные типы пока не исполняются. */
FVM_Result type_at(const Names &names, unsigned long index, Type &out);
}
#endif
