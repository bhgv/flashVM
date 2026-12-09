/* Copyright (c) 2026 bhgv
 * EN: Verified instruction stream and frame entries for eager ABC initializers.
 * RU: Проверенные инструкции и точки входа кадров для немедленных инициализаторов ABC.
 */
#ifndef FVM_AVM2_INITIALIZER_HPP
#define FVM_AVM2_INITIALIZER_HPP
#include "abc.hpp"
#include "names.hpp"
#include "flashvm/value.h"
#include "../details/vector.hpp"


class FVM_ExecutionWorkScope; /* Shared budget and worker cancellation. */
namespace fvm_avm2
{
enum Opcode
{
    Nop = 0x02,           /* No operation. */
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
    Construct = 0x42,     /* Construct a supported native class value. */
    CallStatic = 0x44,    /* Invoke a method by index in this ABC block. */
    CallProperty = 0x46,  /* Invoke a bound property and retain the result. */
    ReturnVoid = 0x47,    /* Return undefined to the caller. */
    ReturnValue = 0x48,   /* Return the top operand to the caller. */
    ConstructProp = 0x4a,/* Construct the class resolved by a static name. */
    CallPropLex = 0x4c,   /* Invoke a lexically resolved bound property. */
    CallPropVoid = 0x4f,  /* Invoke and discard the result of a bound property. */
    FindPropStrict = 0x5d,/* Resolve the object declaring a bound property. */
    FindProperty = 0x5e,  /* Find a declaring scope, with global fallback. */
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
    CoerceUInt = 0x88,    /* Deprecated unsigned integer coercion. */
    CoerceObject = 0x89,  /* Coerce undefined to null. */
    Not = 0x96,           /* Convert to Boolean and invert. */
    Add = 0xa0,           /* Add two numbers in the numeric subset. */
    Subtract = 0xa1,      /* Subtract two numbers in the numeric subset. */
    Multiply = 0xa2,      /* Multiply two numbers in the numeric subset. */
    AddInt = 0xc5,        /* Add with signed 32-bit wrap. */
    SubtractInt = 0xc6,   /* Subtract with signed 32-bit wrap. */
    MultiplyInt = 0xc7,   /* Multiply with signed 32-bit wrap. */
    LessThan = 0xad,      /* Compare two numbers in the numeric subset. */
    GetLocal0 = 0xd0,     /* First fixed local read opcode. */
    GetLocal3 = 0xd3,     /* Last fixed local read opcode. */
    SetLocal0 = 0xd4,     /* First fixed local write opcode. */
    SetLocal3 = 0xd7,     /* Last fixed local write opcode. */
    DebugLine = 0xf0,     /* Source line marker. */
    DebugFile = 0xf1      /* Source file marker. */
};


/* EN: One decoded operation. Scalar literals can borrow the canonical SWF.
 * RU: Декодированная операция. Литералы могут заимствовать байты SWF. */
struct Instruction
{
    Opcode opcode;     /* Normalized opcode. */
    size_t index;      /* Local register, branch, method or resolved property index. */
    size_t arguments;  /* Argument count for an ABC method call. */
    FVM_Value literal; /* Scalar constant; string bytes are borrowed. */
};


/* EN: Verified method in the flat instruction stream.
 * RU: Проверенный метод в общем потоке инструкций. */
struct Method
{
    size_t first;          /* First instruction in the movie's stream. */
    size_t locals;         /* Number of local registers, including the receiver. */
    size_t stack;          /* Maximum operand stack. */
    size_t scopes;         /* Maximum local scope depth. */
    size_t outer;          /* Number of captured outer scope entries (zero or one). */
    size_t parameters;     /* Offset into the plan's parameter descriptions. */
    size_t parameter_count;/* Total formal argument count. */
    size_t required;       /* Arguments without a default. */
    Type result;           /* Resolved return type. */
};


/* EN: One eager script entry associated with its SWF frame.
 * RU: Точка входа скрипта с привязкой к кадру SWF. */
struct Entry
{
    unsigned int frame; /* One-based frame that declared the ABC block. */
    size_t method;      /* Index in the movie's verified method table. */
    size_t slots;       /* First slot descriptor owned by this script. */
    size_t slot_count;  /* Number of fixed script slots. */
};


/* EN: One formal argument and its trailing optional default.
 * RU: Формальный параметр и его значение по умолчанию для необязательного аргумента. */
struct Parameter
{
    Type type;         /* Parameter conversion applied on entry. */
    FVM_Value initial; /* Default value from the constant pool. */
};


/* EN: Typed fixed script slot initialized before the script executes.
 * RU: Типизированный слот скрипта, подготовленный до исполнения. */
struct Slot
{
    Type type;         /* Conversion applied when the slot is written. */
    bool constant;     /* Only the first initproperty may set a const. */
    bool initialized;  /* Explicit default already initialized a const. */
    FVM_Value initial; /* Borrowed scalar constant or implicit type default. */
};


enum BindingKind
{
    NoBinding,    /* No script member was declared for this name. */
    SlotBinding,  /* Script-global variable or constant. */
    MethodBinding /* Script-global callable method. */
};


/* EN: Link one static name for script or explicitly supported native dispatch.
 * RU: Разрешённое статическое имя скрипта или поддерживаемого нативного объекта. */
struct Property
{
    BindingKind binding; /* Declared member in the current script. */
    size_t target;       /* Script-relative slot index or absolute method index. */
    GlobalNative native; /* Explicit native lookup for a script-global receiver. */
    FVM_Value member;    /* Counted public name for a native receiver, or undefined. */
};
}


/* EN: Context-owned plan. Borrowed strings live as long as the canonical SWF.
 * RU: План принадлежит контексту. Строки заимствуются на время жизни SWF. */
struct FVM_AVM2Movie
{
    fvm_detail::vector<fvm_avm2::Parameter> parameters;    /* Flattened method argument descriptions. */
    fvm_detail::vector<fvm_avm2::Slot> slots;              /* Per-script fixed slots, concatenated. */
    fvm_detail::vector<fvm_avm2::Property> properties;     /* Static name bindings owned by the movie. */
    fvm_detail::vector<fvm_avm2::Method> methods;          /* Method slots grouped by ABC block. */
    fvm_detail::vector<fvm_avm2::Entry> entries;            /* Initializers in frame and script order. */
    fvm_detail::vector<fvm_avm2::Instruction> instructions;/* Contiguous verified instructions. */
    size_t next;                                          /* First initializer not yet attempted. */
    FVM_Result fault;                                     /* Sticky error from an attempted initializer. */
    bool active;                                          /* Guard against a callback replacing the plan. */
    bool enabled;                                         /* FileAttributes selects AVM2. */


    /* EN: Prepare an empty unpublished plan. RU: Подготовить пустой план до публикации. */
    FVM_AVM2Movie() : next(0), fault(FVM_OK), active(false), enabled(false)
    {
    }
};


/* EN: Verify one eager ABC and append its script entries at frame. The entire
 * plan is discarded on any error. limit caps decoded storage and working sets.
 * RU: Проверить ABC и добавить скрипты кадра frame. Ошибка отменяет весь план.
 * limit ограничивает память декодирования и временных таблиц. */
FVM_Result fvm_avm2_prepare(FVM_AVM2Movie &movie, unsigned int frame, const unsigned char *data,
                           size_t size, const FVM_ABCLayout &layout, size_t limit);


/* EN: Enter verified ABC scripts through frame of the context root with shared work accounting.
 * RU: Исполнить проверенные скрипты до кадра frame корня с общим бюджетом работы. */
FVM_Result fvm_avm2_enter_frame(FVM_Context *context, FVM_Object *root, unsigned long frame,
                               FVM_ExecutionWorkScope &work);

#endif
