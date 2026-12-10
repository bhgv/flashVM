/* Copyright (c) 2026 bhgv
 * EN: Verified instruction stream and frame entries for eager ABC initializers.
 * RU: Проверенные инструкции и точки входа кадров для немедленных инициализаторов ABC.
 */
#ifndef FVM_AVM2_INITIALIZER_HPP
#define FVM_AVM2_INITIALIZER_HPP
#include "abc.hpp"
#include "abc_ids.h"
#include "names.hpp"
#include "flashvm/value.h"
#include "../details/vector.hpp"
#include "../details/hash_table.hpp"


class FVM_ExecutionWorkScope; /* Shared budget and worker cancellation. */
struct FVM_JitCode;           /* Owned executable mapping for a verified method. */
struct FVM_GCVisitor;         /* Owner-thread managed value traversal. */
namespace fvm_avm2
{
enum Opcode
{
    Nop = 0x02,           /* No operation. */
    Throw = 0x03,         /* Raise the top operand through the existing exception API. */
    GetSuper = 0x04,      /* Read a property starting at the lexical base class. */
    SetSuper = 0x05,      /* Write a property starting at the lexical base class. */
    Label = 0x09,         /* Explicit instruction boundary. */
    Jump = 0x10,          /* Unconditional relative branch. */
    IfTrue = 0x11,        /* Branch on a truthy value. */
    IfFalse = 0x12,       /* Branch on a falsy value. */
    Kill = 0x08,          /* Reset a local register to undefined. */
    PopScope = 0x1d,      /* Remove the innermost scope. */
    PushNull = 0x20,      /* Push null. */
    PushUndefined = 0x21, /* Push undefined. */
    PushByte = 0x24,      /* Push a sign-extended byte. */
    PushShort = 0x25,     /* Push a sign-extended short from U30. */
    PushTrue = 0x26,      /* Push boolean true. */
    PushFalse = 0x27,     /* Push boolean false. */
    PushNaN = 0x28,       /* Push Not-a-Number. */
    Pop = 0x29,           /* Discard a value. */
    Dup = 0x2a,           /* Duplicate the top value. */
    Swap = 0x2b,          /* Swap the top two values. */
    PushString = 0x2c,    /* Push a counted ABC string constant. */
    PushInt = 0x2d,       /* Push an ABC Int32 constant. */
    PushUInt = 0x2e,      /* Push an ABC UInt32 constant. */
    PushDouble = 0x2f,    /* Push an ABC binary64 constant. */
    PushScope = 0x30,     /* Push an operand onto the scope stack. */
    NewFunction = 0x40,   /* Create a function with the current lexical scopes. */
    Call = 0x41,          /* Invoke a function value with an explicit receiver. */
    Construct = 0x42,     /* Construct a supported native class value. */
    CallStatic = 0x44,    /* Invoke a method by index in this ABC block. */
    CallSuper = 0x45,     /* Call a method starting at the lexical base class. */
    CallProperty = 0x46,  /* Invoke a bound property and retain the result. */
    ReturnVoid = 0x47,    /* Return undefined to the caller. */
    ReturnValue = 0x48,   /* Return the top operand to the caller. */
    ConstructSuper = 0x49, /* Construct the lexical base on the same instance. */
    ConstructProp = 0x4a,/* Construct the class resolved by a static name. */
    CallPropLex = 0x4c,   /* Invoke a lexically resolved bound property. */
    CallSuperVoid = 0x4e,/* Call the lexical base and discard its result. */
    CallPropVoid = 0x4f,  /* Invoke and discard the result of a bound property. */
    NewObject = 0x55,    /* Construct own public properties from name/value pairs. */
    NewArray = 0x56,     /* Construct dense array elements in operand order. */
    NewActivation = 0x57,/* Allocate the managed slots of this method activation. */
    NewClass = 0x58,      /* Create the linked class and initialize its static scope. */
    FindPropStrict = 0x5d,/* Resolve the object declaring a bound property. */
    FindProperty = 0x5e,  /* Find a declaring scope, with global fallback. */
    FindDefinition = 0x5f,/* Find a definition in the current movie domain. */
    GetLex = 0x60,        /* Read a property in the lexical scope. */
    SetProperty = 0x61,  /* Write a property by static name. */
    GetLocal = 0x62,      /* Push a local register. */
    SetLocal = 0x63,      /* Store a local register. */
    GetGlobalScope = 0x64, /* Get the outermost scope object. */
    GetScopeObject = 0x65,/* Read a scope entry by its index from the bottom. */
    GetProperty = 0x66,   /* Read a property by static name. */
    GetOuterScope = 0x67, /* Read a captured outer scope object. */
    InitProperty = 0x68,  /* Initialize a slot, including an uninitialized const. */
    GetSlot = 0x6c,       /* Read a fixed slot from the receiver. */
    SetSlot = 0x6d,       /* Write a fixed slot on the receiver. */
    GetGlobalSlot = 0x6e, /* Read a fixed slot on the script global. */
    SetGlobalSlot = 0x6f, /* Write a fixed slot on the script global. */
    ConvertString = 0x70, /* Explicitly stringify null and undefined as well. */
    ConvertInt = 0x73,    /* Convert to signed 32-bit. */
    ConvertUInt = 0x74,   /* Convert to unsigned 32-bit. */
    ConvertNumber = 0x75,/* Convert to Number. */
    ConvertBoolean = 0x76, /* Convert to Boolean. */
    Coerce = 0x80,        /* Apply a resolved type conversion. */
    CoerceBoolean = 0x81, /* Deprecated Boolean coercion. */
    CoerceAny = 0x82,     /* Preserve a value as type *. */
    CoerceInt = 0x83,     /* Deprecated signed integer coercion. */
    CoerceNumber = 0x84,  /* Deprecated Number coercion. */
    CoerceString = 0x85,  /* Coerce to String, preserving null. */
    AsType = 0x86,        /* Keep a value of the named reference type, or return null. */
    AsTypeLate = 0x87,    /* Use the authored class value supplied on the stack. */
    CoerceUInt = 0x88,    /* Deprecated unsigned integer coercion. */
    CoerceObject = 0x89,  /* Coerce undefined to null. */
    Not = 0x96,           /* Convert to Boolean and invert. */
    Add = 0xa0,           /* Add two numbers in the numeric subset. */
    Subtract = 0xa1,      /* Subtract two numbers in the numeric subset. */
    Multiply = 0xa2,      /* Multiply two numbers in the numeric subset. */
    StrictEquals = 0xac,  /* Compare exact values and object identities without coercion. */
    IncrementInt = 0xc0,  /* Increment with signed 32-bit wrap. */
    DecrementInt = 0xc1,  /* Decrement with signed 32-bit wrap. */
    AddInt = 0xc5,        /* Add with signed 32-bit wrap. */
    SubtractInt = 0xc6,   /* Subtract with signed 32-bit wrap. */
    MultiplyInt = 0xc7,   /* Multiply with signed 32-bit wrap. */
    LessThan = 0xad,      /* Compare two numbers in the numeric subset. */
    IsType = 0xb2,        /* Test for membership in a named reference type. */
    IsTypeLate = 0xb3,    /* Use the authored class value supplied on the stack. */
    GetLocal0 = 0xd0,     /* First fixed local read opcode. */
    GetLocal3 = 0xd3,     /* Last fixed local read opcode. */
    SetLocal0 = 0xd4,     /* First fixed local write opcode. */
    SetLocal3 = 0xd7,     /* Last fixed local write opcode. */
    DebugLine = 0xf0,     /* Source line marker. */
    DebugFile = 0xf1,     /* Source file marker. */
    GetPublicLate = 0x100, /* Verified public MultinameL read, outside the ABC opcode range. */
    SetPublicLate = 0x101  /* Verified public MultinameL write, outside the ABC opcode range. */
};


/* EN: One decoded operation. Scalar literals can borrow the canonical SWF.
 * RU: Декодированная операция. Литералы могут заимствовать байты SWF. */
struct Instruction
{
    Opcode opcode;     /* Normalized opcode. */
    size_t index;      /* Local register, branch, method or resolved property index. */
    size_t arguments;  /* Argument count, or linked class index for reference coercion. */
    FVM_Value literal; /* Scalar constant; string bytes are borrowed. */
};


/* EN: Verified method in the flat instruction stream.
 * RU: Проверенный метод в общем потоке инструкций. */
struct Method
{
    size_t entry;          /* Lexical script owner selected at link time. */
    size_t klass;          /* Declaring class, or FVM_AVM2_NO_CLASS for script methods. */
    size_t first;          /* First instruction in the movie's stream. */
    size_t length;         /* Verified instruction count. */
    size_t locals;         /* Number of local registers, including the receiver. */
    size_t stack;          /* Maximum operand stack. */
    size_t scopes;         /* Maximum local scope depth. */
    size_t outer;          /* Number of captured outer scope entries. */
    size_t enclosing;      /* Lexical creator of a function, or FVM_AVM2_NO_METHOD. */
    size_t lexical_class;  /* Declaring class inherited by nested functions. */
    size_t activation;     /* Offset into the plan's activation slots. */
    size_t activation_count; /* Number of fixed slots retained by newactivation. */
    size_t parameters;     /* Offset into the plan's parameter descriptions. */
    size_t parameter_count;/* Total formal argument count. */
    size_t required;       /* Arguments without a default. */
    Type result;           /* Resolved return type. */
    size_t result_class;   /* Authored class for a reference return type. */
    FVM_JitCode *native;   /* Owned code, built on first JIT entry. */
    bool jit_attempted;    /* Positive or negative result cached by the movie. */
};


/* EN: Persistent script globals and native base handles traced by the movie resource.
 * RU: Постоянные глобалы и нативные базы, которые обходит ресурс фильма. */
struct ScriptState
{
    fvm_detail::vector<FVM_Value> values;      /* Global receiver followed by the fixed slots. */
    fvm_detail::vector<FVM_Value> display;     /* Native base class identities. */
    fvm_detail::vector<unsigned char> isolated; /* Worker globals whose owner object could not be copied. */
    bool initializing;                        /* An initializer is already on the call stack. */
    bool ready;                               /* Its scope was initialized successfully. */


    /* EN: Prepare an uninitialized script. RU: Подготовить новый скрипт. */
    ScriptState() : initializing(false), ready(false)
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
    bool has_classes;  /* Native base handles can be needed to create its classes. */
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


/* EN: One formal argument and its trailing optional default.
 * RU: Формальный параметр и его значение по умолчанию для необязательного аргумента. */
struct Parameter
{
    Type type;         /* Parameter conversion applied on entry. */
    size_t klass;      /* Authored class for a reference argument. */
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
    size_t names;        /* First candidate QName for instance dispatch. */
    size_t name_count;   /* Number of candidate QNames. */
};


/* EN: An addressable instance field or method.
 * RU: Адресуемое поле или метод экземпляра. */
struct InstanceMember
{
    BindingKind binding; /* Slot, method or accessor. */
    size_t target;       /* Fixed field ordinal or absolute method index. */
    unsigned int flags;  /* ABC final and override attributes. */
    bool private_name;   /* Requires the declaring class as the lexical owner. */
};


/* EN: Read and write sides of one named instance trait.
 * RU: Чтение и запись одного именованного члена экземпляра. */
struct InstanceTraits
{
    InstanceMember read;  /* Field, method or getter, or NoBinding. */
    InstanceMember write; /* Field or setter, or NoBinding. */
};


/* EN: A fixed instance field, including its access rule for numeric slots.
 * RU: Фиксированное поле экземпляра с правилом доступа по числовому слоту. */
struct InstanceField
{
    Slot slot;          /* Type and initial state. */
    bool private_name;  /* Numeric access is restricted to that class. */
};


/* [GC:] EN: An authored class declaration and its captured lexical scope.
 * RU: Объявление авторского класса и захваченная лексическая область. */
struct Class
{
    size_t entry;                                      /* Script that publishes this class. */
    size_t static_init;                                /* Static initializer method. */
    size_t instance_init;                              /* Constructor method. */
    size_t slot;                                       /* Owning script's class slot. */
    GlobalNative base;                                 /* Ultimate supported native base. */
    size_t base_class;                                  /* Closest authored base or FVM_AVM2_NO_CLASS. */
    size_t protected_namespace;                         /* Canonical protected namespace or zero. */
    size_t first_field;                                 /* First own field in the domain's fixed field table. */
    size_t field_count;                                 /* Number of own fields in that table. */
    unsigned long highest_slot;                        /* Highest fixed slot in the lineage. */
    unsigned int hierarchy_depth;                      /* Number of classes in the verified chain. */
    bool linking;                                      /* An ancestor walk is currently visiting this class. */
    bool final_class;                                   /* Disallows an authored subclass. */
    unsigned int symbol;                               /* SWF character ID, zero for the document. */
    unsigned int symbol_frame;                         /* First linked frame, zero without linkage. */
    fvm_detail::map<unsigned long, size_t> slot_ids;    /* Own slot ID to domain field ordinal. */
    fvm_detail::map<TraitKey, InstanceTraits> members;  /* Own fixed traits by exact QName. */
    fvm_detail::vector<FVM_Value> scope;                /* Captured scope ending with the class value. */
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
    fvm_detail::vector<fvm_avm2::Instruction> instructions;/* Contiguous verified instructions. */
    fvm_detail::vector<fvm_avm2::Class> classes;             /* Authored display-backed classes. */
    fvm_detail::vector<fvm_avm2::InstanceField> fields;       /* Fixed fields grouped by declaring class. */
    fvm_detail::map<size_t, size_t> protected_spaces;        /* Protected namespace to its class owner. */
    fvm_detail::vector<fvm_avm2::TraitKey> member_names;     /* Instance name candidates used by properties. */
    fvm_detail::map<unsigned long, size_t> symbols;         /* SWF resource ID to authored class. */
    size_t document_class;                                 /* Class linked to the root, or no class. */
    size_t class_bytes;                                    /* Retained instance trait and slot table storage. */
    unsigned int registered_frame;                         /* Highest frame whose ABC has been registered. */
    size_t native_bytes;                                  /* Bytes of mapped native method code. */
    size_t native_methods;                                /* Count of cached native method mappings. */
    size_t visible;                                       /* First entry whose ABC has not yet been registered. */
    size_t state_bytes;                                   /* Logical bytes charged for live script states. */
    size_t next;                                          /* First initializer not yet attempted. */
    FVM_Result fault;                                     /* Sticky error from an attempted initializer. */
    bool enabled;                                         /* FileAttributes selects AVM2. */
    bool constructed;                                     /* Document instance was constructed. */
    bool unloaded;                                        /* Loader or canonical root retired this movie. */
    FVM_Context *owner;                                   /* Owner for resource lifetime accounting. */
    FVM_Object *resource;                                 /* [GC:] Managed anchor for authored class values. */
    FVM_Object *library;                                  /* [GC:] Native dictionary for instances. */


    /* EN: Prepare an empty unpublished plan. RU: Подготовить пустой план до публикации. */
    FVM_AVM2Movie() : document_class(FVM_AVM2_NO_CLASS), class_bytes(0), registered_frame(0), native_bytes(0), native_methods(0),
        visible(0), state_bytes(0), next(0), fault(FVM_OK), enabled(false), constructed(false), unloaded(false),
        owner(0), resource(0), library(0)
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


/* EN: One validated SymbolClass record borrowing its spelling from the SWF.
 * RU: Проверенная запись SymbolClass с заимствованным именем из SWF. */
struct FVM_AVM2SymbolSource
{
    unsigned int id;      /* Dictionary character ID, zero for the document. */
    const char *name;     /* NUL-terminated fully qualified class name. */
    unsigned int frame;   /* Frame that declares the binding. */
    size_t blocks;        /* Number of ABC tags seen before the binding. */
};


/* EN: Index declarations across sources, then verify reachable methods. Copy ABC
 * data into movie. Discard movie on failure. limit bounds retained and temporary data.
 * RU: Индексировать объявления sources и проверить достижимые методы. Скопировать
 * ABC в movie. При ошибке отбросить movie. limit ограничивает общую память. */
FVM_Result fvm_avm2_prepare(FVM_AVM2Movie &movie, const fvm_detail::vector<FVM_AVM2BlockSource> &sources,
                           const fvm_detail::vector<FVM_AVM2SymbolSource> &symbols, size_t limit);


/* EN: Enter the clip's AVM2 frame in domain, using the existing traversal budget.
 * RU: Войти на кадр клипа AVM2 в domain, используя существующий бюджет обхода. */
FVM_Result fvm_avm2_enter_frame(FVM_Context *context, FVM_Object *clip, FVM_Object *domain,
                               unsigned long frame, FVM_ExecutionWorkScope &work);

#endif
