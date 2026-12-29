/* Copyright (c) 2026 bhgv
 * EN: Describe linked property operands and owner-local public member hints.
 * RU: Описывать связанные операнды свойств и кэш открытых членов домена.
 */
#ifndef FVM_AVM2_LINKED_PROPERTY_HPP
#define FVM_AVM2_LINKED_PROPERTY_HPP
#include "names.hpp"
#include "xml_names.hpp"

namespace fvm_avm2
{


enum BindingKind
{
    NoBinding,    /* No script member was declared for this name. */
    SlotBinding,  /* Script-global variable or constant. */
    MethodBinding,/* Script-global callable method. */
    ClassBinding, /* Script-global class definition slot. */
    GetterBinding,/* Instance getter method. */
    SetterBinding /* Instance setter method. */
};


struct ClassMember;


/* EN: Remember both sides of one exact public name on the last receiver class.
 * RU: Хранить обе стороны открытого имени для последнего класса получателя. */
struct PublicMemberCache
{
    size_t klass;             /* Exact class in the owning movie. */
    const ClassMember *read;  /* Borrowed immutable declaration or null before a hit. */
    const ClassMember *write; /* Borrowed immutable declaration or null before a hit. */
};


/* EN: Link one static name for script or explicitly supported native dispatch.
 * RU: Разрешённое статическое имя скрипта или поддерживаемого нативного объекта. */
struct Property
{
    size_t entry;        /* Lexical owner, or FVM_AVM2_NO_ENTRY for a native binding. */
    BindingKind binding; /* Declared member in the current script. */
    size_t target;       /* Script-relative slot index or absolute method index. */
    GlobalNative native; /* Explicit native lookup for a script-global receiver. */
    FVM_Value member;    /* Counted public name for a native receiver, or undefined. */
    bool exported;       /* The matched declaration is visible to domain-only lookup. */
    bool public_package; /* Exact named public package, eligible for application-domain lookup. */
    bool byte_array_member; /* Candidate for native binary I/O interface dispatch. */
    bool dispatcher_member; /* Candidate for native IEventDispatcher interface dispatch. */
    bool as3_member;     /* Native AS3-qualified member candidate. */
    bool xml_only;       /* Attribute or wildcard selection on XML values only. */
    bool xml_attribute;  /* Select attributes instead of element children. */
    XmlName xml_name;    /* Element or attribute name independent of public trait dispatch. */
    bool runtime_namespace; /* The operand stack contains a Namespace. */
    bool runtime_name;      /* The operand stack contains the local name. */
    bool runtime_public;   /* The late namespace set admits public properties. */
    size_t names;        /* First candidate QName for instance dispatch. */
    size_t name_count;   /* Number of candidate QNames. */
    size_t xml_count;    /* XML namespace-set span starting at names, or zero for a QName. */
    mutable PublicMemberCache public_cache; /* Owner-local memo of resolved public declarations. */
};


/* EN: Accept only unresolved, non-native names from an exact public package.
 * RU: Допустить только ещё не связанные ненативные имена из точного открытого пакета. */
inline bool application_import(const Property &binding)
{
    return binding.public_package && binding.binding == NoBinding && binding.native == NoNative;
}


}
#endif
