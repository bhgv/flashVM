/* Copyright (c) 2026 bhgv
 * EN: Verified instruction stream and frame entries for eager ABC initializers.
 * RU: Проверенные инструкции и точки входа кадров для немедленных инициализаторов ABC.
 */
#ifndef FVM_AVM2_INITIALIZER_HPP
#define FVM_AVM2_INITIALIZER_HPP
#include "abc.hpp"
#include "abc_ids.h"
#include "names.hpp"
#include "xml_names.hpp"
#include "opcodes.hpp"
#include "flashvm/value.h"
#include "flashvm/avm2_api_profile.h"
#include "../details/vector.hpp"
#include "../details/hash_table.hpp"


class FVM_ExecutionWorkScope; /* Shared budget and worker cancellation. */
struct FVM_JitCode;           /* Owned executable mapping for a verified method. */
struct FVM_GCVisitor;         /* Owner-thread managed value traversal. */
namespace fvm_avm2
{


/* EN: One decoded operation. Scalar literals can borrow the canonical SWF.
 * RU: Декодированная операция. Литералы могут заимствовать байты SWF. */
struct Instruction
{
    Opcode opcode;     /* Normalized opcode. */
    size_t index;      /* Local register, branch, method or resolved property index. */
    size_t arguments;  /* Extra operand data, including arity, a class index or a lexical scope skip. */
    FVM_Value literal; /* Scalar constant; string bytes are borrowed. */
    unsigned int offset; /* Byte offset within the original ABC method body. */
    unsigned int source; /* One-based movie source position, or zero. */
};


/* EN: Location encoded by ABC debugfile and debugline.
 * RU: Положение из команд ABC debugfile и debugline. */
struct SourceLocation
{
    FVM_Value file;    /* Counted filename borrowed from the movie's ABC. */
    unsigned int line; /* One-based source line. */
    unsigned int offset; /* Body offset of the debugline instruction. */
};


/* EN: A local's name from an ABC debug instruction, starting at an exact byte offset.
 * RU: Имя локального регистра из команды debug ABC, действующее с заданного смещения. */
struct DebugLocal
{
    FVM_Value name;      /* Counted name borrowed from the ABC string pool. */
    unsigned int offset; /* Start of the declaration in the original method body. */
    unsigned int slot;   /* Verified register index, including receiver slot zero. */
    bool indirect;       /* The register holds an implementation Ref for this variable. */
};

/* EN: Verified method in the flat instruction stream.
 * RU: Проверенный метод в общем потоке инструкций. */
struct Method
{
    size_t entry;          /* Lexical script owner selected at link time. */
    size_t klass;          /* Declaring class, or FVM_AVM2_NO_CLASS for script methods. */
    size_t first;          /* First instruction in the movie's stream. */
    size_t length;         /* Verified instruction count. */
    const unsigned char *code; /* Borrowed immutable body in abc_bytes. */
    size_t code_size;      /* Byte length of the original method body. */
    FVM_Value name;        /* Optional counted debug name in abc_bytes. */
    size_t debug_locals;   /* First named register in the movie's debug table. */
    size_t debug_count;    /* Number of declarations for this method. */
    size_t locals;         /* Number of local registers, including the receiver. */
    size_t stack;          /* Maximum operand stack. */
    size_t scopes;         /* Maximum local scope depth. */
    size_t outer;          /* Outer scope depth declared in ABC. */
    size_t outer_required; /* Outer entries read by slot index or captured by newfunction. */
    size_t enclosing;      /* Lexical creator of a function, or FVM_AVM2_NO_METHOD. */
    size_t lexical_class;  /* Declaring class inherited by nested functions. */
    size_t activation;     /* Offset into the plan's activation slots. */
    size_t activation_count; /* Number of fixed slots retained by newactivation. */
    size_t handlers;       /* Offset into the ordered exception table. */
    size_t handler_count;  /* Number of protected ranges and handlers. */
    size_t parameters;     /* Offset into the plan's parameter descriptions. */
    size_t parameter_count;/* Total formal argument count. */
    size_t required;       /* Arguments without a default. */
    Type result;           /* Resolved return type. */
    size_t result_class;   /* Authored class index or external type's Property index. */
    FVM_JitCode *native;   /* Owned original call-plan code, built on first legacy entry. */
    FVM_JitCode *register_native; /* Owned code with register entry gates, built independently. */
    bool arguments_object; /* Materialize actual arguments and arguments.callee. */
    bool sets_dxns;        /* The method may change its default XML namespace. */
    bool rest;             /* Collect surplus actual arguments in a new local Array. */
    bool jit_attempted;   /* Positive or negative call-plan result cached by the movie. */
    bool register_jit_attempted; /* Positive or negative register result cached by the movie. */
    bool static_member;    /* The receiver is the declaring class object. */
    unsigned long invocations; /* Saturating count of sampled entries for this method. */
};


/* EN: Ordered ABC exception descriptor with verified instruction indices.
 * RU: Запись таблицы исключений ABC с проверенными индексами инструкций. */
struct ExceptionHandler
{
    size_t first;  /* First protected instruction. */
    size_t end;    /* One past the protected range. */
    size_t target; /* Entry with one operand and the initial scope chain. */
    Type type;     /* Declared catch type, including *. */
    size_t klass;  /* Linked class for an authored catch type. */
    size_t slot;   /* Named catch slot, or FVM_AVM2_NO_SLOT. */
};


/* EN: Persistent script globals and native base handles traced by the movie resource.
 * RU: Постоянные глобалы и нативные базы, которые обходит ресурс фильма. */
struct ScriptState
{
    fvm_detail::vector<FVM_Value> values;      /* Global receiver followed by the fixed slots. */
    fvm_detail::vector<unsigned char> isolated; /* Worker globals whose owner object could not be copied. */
    FVM_Result fault;                         /* Sticky failure outside ActionScript exception handling. */
    bool initializing;                        /* An initializer is already on the call stack. */
    bool ready;                               /* Its script ran and its global remains visible. */


    /* EN: Prepare an uninitialized script. RU: Подготовить новый скрипт. */
    ScriptState() : fault(FVM_OK), initializing(false), ready(false)
    {
    }
};


/* EN: One script definition and its visibility in a movie domain.
 * RU: Определение скрипта и граница его видимости в домене фильма. */
struct Entry
{
    unsigned int frame; /* One-based frame that declared the ABC block. */
    size_t block;       /* Declaring block's index during linking. */
    size_t visible;     /* One past the last entry of the declaring block. */
    size_t method;      /* Index in the movie's verified method table. */
    size_t slots;       /* First slot descriptor owned by this script. */
    size_t slot_count;  /* Number of fixed script slots. */
    bool eager;        /* The last script of an ABC without its lazy flag. */
    ScriptState state; /* Allocated on demand and retained until domain release. */
};


/* EN: Key a trait by its namespace and counted spelling.
 * RU: Ключ члена по номеру пространства и имени с длиной. */
struct TraitKey
{
    size_t space;      /* Namespace identity within the owning map. */
    const char *text;  /* Borrowed local name. */
    size_t length;     /* Counted name byte length. */


    /* EN: Compare counted names and namespaces. RU: Сравнить имена с длиной и пространства. */
    bool operator==(const TraitKey &other) const;
};


/* EN: Hash the namespace and name bytes. RU: Хешировать пространство и байты имени. */
unsigned long hash_key(const TraitKey &key);


/* EN: Keep an ABC block's local script declarations separate from exports.
 * RU: Отделять локальные объявления блока ABC от экспортируемых. */
struct ScriptTraitKey
{
    size_t block;  /* Declaring ABC block. / Блок объявления ABC. */
    TraitKey name; /* Linked namespace and counted spelling. / Связанное пространство и имя. */


    /* EN: Match the block and its exact name. / RU: Сопоставить блок и точное имя. */
    bool operator==(const ScriptTraitKey &other) const;
};


/* EN: Hash the block and qualified name. / RU: Хешировать блок и полное имя. */
unsigned long hash_key(const ScriptTraitKey &key);


/* EN: One formal argument and its trailing optional default.
 * RU: Формальный параметр и его значение по умолчанию для необязательного аргумента. */
struct Parameter
{
    Type type;         /* Parameter conversion applied on entry. */
    size_t klass;      /* Authored class index or external type's Property index. */
    bool namespace_initial; /* The default carries a URI to materialize as a Namespace. */
    FVM_Value initial; /* Default value from the constant pool. */
};


/* EN: Typed fixed script slot initialized before the script executes.
 * RU: Типизированный слот скрипта, подготовленный до исполнения. */
struct Slot
{
    Type type;         /* Conversion applied when the slot is written. */
    size_t klass;      /* Required class identity for a class definition slot, otherwise no class. */
    size_t value_class;/* Authored instance type, or no class for a built-in type. */
    bool constant;     /* Only the first initproperty may set a const. */
    bool initialized;  /* Explicit default already initialized a const. */
    bool namespace_initial; /* An explicit namespace literal begins as its borrowed URI. */
    FVM_Value initial; /* Borrowed scalar constant or implicit type default. */
};


/* EN: Fixed activation member with an exact QName and declared slot number.
 * RU: Фиксированный член активации с точным QName и объявленным номером слота. */
struct ActivationSlot
{
    TraitKey name;    /* QName using the domain's namespace identity. */
    unsigned long id; /* Slot number used by getslot and setslot. */
    Slot slot;        /* Resolved type and default value. */
};


enum BindingKind
{
    NoBinding,    /* No script member was declared for this name. */
    SlotBinding,  /* Script-global variable or constant. */
    MethodBinding,/* Script-global callable method. */
    ClassBinding, /* Script-global class definition slot. */
    GetterBinding,/* Instance getter method. */
    SetterBinding /* Instance setter method. */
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
};


/* EN: Accept only unresolved, non-native names from an exact public package.
 * RU: Допустить только ещё не связанные ненативные имена из точного открытого пакета. */
inline bool application_import(const Property &binding)
{
    return binding.public_package && binding.binding == NoBinding && binding.native == NoNative;
}


enum MemberVisibility
{
    NamedMember,           /* A qualified trait with no public numeric access. */
    PublicMember,          /* The empty public namespace. */
    PrivateMember,         /* Accessible within the declaring class. */
    StaticProtectedMember  /* Accessible from the declaring class and its subclasses. */
};


/* EN: An addressable field or method.
 * RU: Адресуемое поле или метод класса либо экземпляра. */
struct ClassMember
{
    BindingKind binding; /* Slot, method or accessor. */
    size_t target;       /* Fixed field ordinal or absolute method index. */
    unsigned int flags;  /* ABC final and override attributes. */
    MemberVisibility visibility; /* Access rule for the declared namespace. */
    FVM_AVM2Movie *domain;        /* Owning runtime plan after publication. */
};


/* EN: Read and write sides of one named trait.
 * RU: Чтение и запись одного именованного члена. */
struct ClassTraits
{
    ClassMember read;  /* Field, method or getter, or NoBinding. */
    ClassMember write; /* Field or setter, or NoBinding. */
};


/* EN: A fixed field with a typed default and a numeric access rule.
 * RU: Фиксированное поле с типизированным значением и правилом числового доступа. */
struct ClassField
{
    Slot slot;          /* Type and initial state. */
    MemberVisibility visibility; /* Access rule for numeric slots. */
};


/* EN: One fixed member table for an instance layout or a class object.
 * RU: Таблица фиксированных членов экземпляра или объекта класса. */
struct MemberLayout
{
    size_t first_field;                              /* First own field in the domain's field table. */
    size_t field_count;                              /* Number of own fields in that table. */
    unsigned long highest_slot;                      /* Last occupied ID including inherited slots. */
    fvm_detail::map<unsigned long, size_t> slot_ids;  /* Own ABC slot ID to field ordinal. */
    fvm_detail::map<TraitKey, ClassTraits> members; /* Own named traits by exact QName. */
};


/* [GC:] EN: Identify a class or interface in an already registered movie plan.
 * RU: Указать класс или интерфейс в уже зарегистрированном плане фильма. */
struct ExternalBase
{
    FVM_AVM2Movie *movie; /* Borrowed plan, kept alive by its managed resource. */
    size_t index;       /* Class index in the defining plan. */


    /* EN: Match the exact declaring plan and the class index.
     * RU: Сопоставить точный план-объявитель и индекс класса. */
    bool operator==(const ExternalBase &other) const;
};


/* EN: Hash the retained declaration key. RU: Хешировать ключ удерживаемого объявления. */
unsigned long hash_key(const ExternalBase &definition);
typedef fvm_detail::map<ExternalBase, unsigned char> ExternalInterfaces; /* Exact external interface and directness. */


/* [GC:] EN: An authored class declaration and its captured lexical scope.
 * RU: Объявление авторского класса и захваченная лексическая область. */
struct Class
{
    FVM_Value name;                                   /* Borrowed counted local name from ABC. */
    FVM_Value package;                                /* Borrowed counted namespace URI from ABC. */
    size_t entry;                                      /* Script that publishes this class. */
    size_t static_init;                                /* Static initializer method. */
    size_t instance_init;                              /* Constructor method. */
    size_t slot;                                       /* Owning script's class slot. */
    GlobalNative base;                                 /* Ultimate supported native base. */
    size_t base_class;                                  /* Closest authored base or FVM_AVM2_NO_CLASS. */
    ExternalBase external_base;                         /* Base in another plan when present. */
    size_t protected_namespace;                         /* Canonical protected namespace or zero. */
    unsigned int hierarchy_depth;                      /* Number of classes in the verified chain. */
    bool linking;                                      /* An ancestor walk is currently visiting this class. */
    bool sealed;                                        /* Reject new public instance properties. */
    bool final_class;                                   /* Disallows an authored subclass. */
    unsigned int amf_interfaces;                       /* Declared and inherited AMF3 interfaces. */
    bool interface_type;                                /* Abstract type, with a class value but no instances. */
    bool public_name;                                   /* A public definition accessible by runtime spelling. */
    unsigned int symbol;                               /* SWF character ID, zero for the document. */
    unsigned int symbol_frame;                         /* First linked frame, zero without linkage. */
    size_t symbol_blocks;                              /* ABC blocks preceding the binding tag. */
    MemberLayout instance;                             /* Own instance fields and methods. */
    MemberLayout statics;                              /* Fields and methods on the exact class object. */
    fvm_detail::map<size_t, unsigned char> interfaces;   /* All direct and inherited interface indices. */
    ExternalInterfaces external_interfaces;                    /* Imported interface closure. */
    fvm_detail::map<TraitKey, unsigned char> interface_aliases; /* Interface names bound to public methods. */
    fvm_detail::vector<FVM_Value> scope;                /* Captured scope ending with the class value. */
    fvm_detail::vector<unsigned char> unshared_statics;  /* Worker-local flags for omitted static fields. */
};
}


/* EN: Locate one verified ABC payload in the plan's owned byte storage.
 * RU: Положение проверенного блока ABC в памяти плана. */
struct FVM_AVM2BlockImage
{
    size_t size;         /* Bytes from the previous block end. */
    unsigned int frame;  /* One-based frame. */
    bool lazy;           /* Initialize on first use. */
};


/* EN: Plan and script state, owned by a movie resource. The plan owns ABC strings.
 * RU: План и состояние скриптов принадлежат ресурсу фильма. Строки ABC принадлежат плану. */
struct FVM_AVM2Movie
{
    fvm_detail::vector<unsigned char> abc_bytes;             /* Stable storage of all verified ABC payloads. */
    fvm_detail::vector<FVM_AVM2BlockImage> abc_blocks;        /* Layout for recreating the plan on a worker. */
    fvm_detail::vector<fvm_avm2::Parameter> parameters;    /* Flattened method argument descriptions. */
    fvm_detail::vector<fvm_avm2::Slot> slots;              /* Per-script fixed slots, concatenated. */
    fvm_detail::vector<fvm_avm2::ActivationSlot> activation_slots; /* Fixed slots, grouped by method. */
    fvm_detail::vector<fvm_avm2::Property> properties;     /* Static name bindings owned by the movie. */
    fvm_detail::vector<fvm_avm2::Method> methods;          /* Method slots grouped by ABC block. */
    fvm_detail::vector<fvm_avm2::Entry> entries;            /* Initializers in frame and script order. */
    fvm_detail::map<fvm_avm2::ScriptTraitKey, fvm_avm2::Property> script_traits; /* Local script QNames. */
    fvm_detail::map<fvm_avm2::TraitKey, fvm_avm2::Property> exported_traits; /* Exported script QNames. */
    fvm_detail::map<uintptr_t, size_t> global_owners;         /* Rooted global object address to its entry. */
    fvm_detail::vector<fvm_avm2::Instruction> instructions;/* Contiguous verified instructions. */
    fvm_detail::vector<fvm_avm2::SourceLocation> source_locations; /* Sparse ABC source positions. */
    fvm_detail::vector<fvm_avm2::DebugLocal> debug_locals; /* Register declarations grouped by method and slot. */
    fvm_detail::vector<fvm_avm2::ExceptionHandler> handlers; /* Ordered handlers grouped by method. */
    fvm_detail::vector<size_t> switch_targets;               /* Default and case indices of each switch. */
    fvm_detail::vector<fvm_avm2::Class> classes;             /* Authored display-backed classes. */
    fvm_detail::vector<fvm_avm2::ClassField> fields;       /* Fixed fields grouped by declaring class. */
    fvm_detail::map<size_t, size_t> protected_spaces;        /* Protected namespace to its class owner. */
    fvm_detail::map<size_t, FVM_Value> protected_uris;       /* Counted protected URI by canonical namespace ID. */
    fvm_detail::vector<fvm_avm2::TraitKey> member_names;     /* Instance name candidates used by properties. */
    fvm_detail::map<unsigned long, size_t> symbols;         /* SWF resource ID to authored class. */
    size_t document_class;                                 /* Class linked to the root, or no class. */
    size_t amf_output_namespace;                           /* IDynamicPropertyOutput namespace. */
    size_t amf_writer_namespace;                           /* IDynamicPropertyWriter namespace. */
    size_t amf_external_namespace;                         /* IExternalizable namespace. */
    size_t proxy_namespace;                                /* Canonical flash_proxy namespace. */
    fvm_detail::map<size_t, FVM_Value> proxy_uris;           /* ABC public namespace URIs used by Proxy arguments. */
    fvm_detail::map<size_t, unsigned char> namespace_kinds; /* ABC kinds of named, canonical namespaces. */
    size_t public_namespace;                               /* Canonical empty public namespace, or zero. */
    size_t class_bytes;                                    /* Retained instance trait and slot table storage. */
    unsigned int registered_frame;                         /* Highest frame whose ABC has been registered. */
    size_t native_bytes;                                  /* Bytes of mapped native method code. */
    size_t native_methods;                                /* Count of cached native method mappings. */
    size_t visible;                                       /* First entry whose ABC has not yet been registered. */
    size_t state_bytes;                                   /* Logical bytes charged for live script states. */
    size_t next;                                          /* First initializer not yet attempted. */
    FVM_Result fault;                                     /* Sticky error from an attempted initializer. */
    unsigned int swf_version;                             /* Originating SWF container, not caller or stage version. */
    FVM_AVM2ApiProfile api_profile;                        /* EN: Declared selection. RU: Выбранный профиль. */
    bool enabled;                                         /* FileAttributes selects AVM2. */
    bool constructed;                                     /* Document instance was constructed. */
    bool unloaded;                                        /* Loader or canonical root retired this movie. */
    bool external_bases;                                  /* Any declared class retains a base in another plan. */
    size_t external_interface_edges;                      /* Number of retained foreign interface edges. */
    uint64_t transfer_id;                                 /* Process-local declaration identity copied by worker plans. */
    FVM_Context *owner;                                   /* Owner for resource lifetime accounting. */
    FVM_Object *resource;                                 /* [GC:] Managed anchor for authored class values. */
    FVM_Object *library;                                  /* [GC:] Native dictionary for instances. */


    /* EN: Prepare an empty unpublished plan. RU: Подготовить пустой план до публикации. */
    FVM_AVM2Movie() : document_class(FVM_AVM2_NO_CLASS), amf_output_namespace(0),
        amf_writer_namespace(0), amf_external_namespace(0), proxy_namespace(0), public_namespace(0), class_bytes(0), registered_frame(0),
        native_bytes(0), native_methods(0),
        visible(0), state_bytes(0), next(0), fault(FVM_OK), swf_version(0), api_profile(FVM_AVM2_API_AUTO), enabled(false), constructed(false), unloaded(false), external_bases(false),
        external_interface_edges(0), transfer_id(0), owner(0), resource(0), library(0)
    {
    }


    /* EN: Release native mappings before discarding the verified code.
     * RU: Освободить нативные отображения перед удалением проверенного кода. */
    ~FVM_AVM2Movie();

  private:

    /* EN: The plan has unique ownership of its native mappings.
     * RU: План единолично владеет отображениями нативного кода. */
    FVM_AVM2Movie(const FVM_AVM2Movie &);
    FVM_AVM2Movie &operator=(const FVM_AVM2Movie &);
};


/* EN: One borrowed ABC payload and its authored frame and initialization policy.
 * RU: Заимствованный блок ABC, его кадр и авторский порядок инициализации. */
struct FVM_AVM2BlockSource
{
    const unsigned char *data; /* Borrowed ABC bytes, excluding the tag prefix. */
    size_t size;               /* Size of data. */
    FVM_ABCLayout layout;      /* Checked table offsets in data. */
    unsigned int frame;        /* One-based frame. */
    bool lazy;                 /* Auto-run only when the flag is clear. */
};


enum FVM_AVM2SymbolKind
{
    FVM_AVM2_SPRITE_SYMBOL,   /* Local DefineSprite. */
    FVM_AVM2_BUTTON_SYMBOL,   /* Local DefineButton or DefineButton2. */
    FVM_AVM2_FONT_SYMBOL,     /* Local DefineFont2 or DefineFont3. */
    FVM_AVM2_IMPORTED_SYMBOL  /* Kind becomes known when resolving ImportAssets2. */
};


/* EN: One validated SymbolClass record borrowing its spelling from the SWF.
 * RU: Проверенная запись SymbolClass с заимствованным именем из SWF. */
struct FVM_AVM2SymbolSource
{
    unsigned int id;      /* Dictionary character ID, zero for the document. */
    const char *name;     /* NUL-terminated fully qualified class name. */
    unsigned int frame;   /* Frame that declares the binding. */
    size_t blocks;        /* Number of ABC tags seen before the binding. */
    FVM_AVM2SymbolKind kind; /* Native dictionary definition type. */
};


/* EN: Copy and verify ABC from sources. An optional rooted application scope supplies external bases.
 * Discard movie on failure. limit bounds retained and temporary data.
 * RU: Скопировать и проверить ABC из sources. Необязательный домен приложений предоставляет внешние
 * базовые классы. При ошибке отбросить movie. limit ограничивает общую память. */
FVM_Result fvm_avm2_prepare(FVM_AVM2Movie &movie, const fvm_detail::vector<FVM_AVM2BlockSource> &sources,
                           const fvm_detail::vector<FVM_AVM2SymbolSource> &symbols, size_t limit, FVM_Object *scope = 0);


/* EN: Enter the clip's AVM2 frame in domain, using the existing traversal budget.
 * RU: Войти на кадр клипа AVM2 в domain, используя существующий бюджет обхода. */
FVM_Result fvm_avm2_enter_frame(FVM_Context *context, FVM_Object *clip, FVM_Object *domain,
                               unsigned long frame, FVM_ExecutionWorkScope &work);

#endif
