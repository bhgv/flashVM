/* Copyright (c) 2026 bhgv
 * EN: Define ABC opcode IDs and the classifications shared by decoding and execution.
 * RU: Определить коды инструкций ABC и общие для декодирования и исполнения группы.
 */
#ifndef FVM_AVM2_OPCODES_HPP
#define FVM_AVM2_OPCODES_HPP
#include "../swf/format_constants.h"

namespace fvm_avm2
{


/* EN: Wire opcodes followed by instructions introduced by the verifier.
 * RU: Коды из ABC и инструкции, которые добавляет верификатор. */
enum Opcode
{
    Nop = 0x02,           /* No operation. */
    Throw = 0x03,         /* Raise the top operand through the existing exception API. */
    GetSuper = 0x04,      /* Read a property starting at the lexical base class. */
    SetSuper = 0x05,      /* Write a property starting at the lexical base class. */
    Dxns = 0x06,          /* Set the default XML namespace from a counted literal. */
    DxnsLate = 0x07,      /* Set the default XML namespace from the stack. */
    Kill = 0x08,          /* Reset a local register to undefined. */
    Label = 0x09,         /* Explicit instruction boundary. */
    IfNotLessThan = 0x0c, /* Branch when less-than yields false or unordered. */
    IfNotLessEqual = 0x0d,/* Branch when less-or-equal yields false or unordered. */
    IfNotGreaterThan = 0x0e, /* Branch when greater-than yields false or unordered. */
    IfNotGreaterEqual = 0x0f, /* Branch when greater-or-equal yields false or unordered. */
    Jump = 0x10,          /* Unconditional relative branch. */
    IfTrue = 0x11,        /* Branch on a truthy value. */
    IfFalse = 0x12,       /* Branch on a falsy value. */
    IfEqual = 0x13,       /* Branch on abstract equality. */
    IfNotEqual = 0x14,    /* Branch on abstract inequality. */
    IfLessThan = 0x15,    /* Branch on ordered less-than. */
    IfLessEqual = 0x16,   /* Branch on ordered less-or-equal. */
    IfGreaterThan = 0x17, /* Branch on ordered greater-than. */
    IfGreaterEqual = 0x18,/* Branch on ordered greater-or-equal. */
    IfStrictEqual = 0x19, /* Branch on strict equality. */
    IfStrictNotEqual = 0x1a, /* Branch on strict inequality. */
    LookUpSwitch = 0x1b, /* Select from a table of relative branches using an Int32. */
    PushWith = 0x1c,      /* Push a receiver for dynamic lexical lookup. */
    PopScope = 0x1d,      /* Remove the innermost scope. */
    NextName = 0x1e,      /* Read the current enumerable key. */
    HasNext = 0x1f,       /* Advance an own-property cursor on the operand stack. */
    PushNull = 0x20,      /* Push null. */
    PushUndefined = 0x21, /* Push undefined. */
    NextValue = 0x23,     /* Read the current enumerable value. */
    PushByte = 0x24,      /* Push a sign-extended byte. */
    PushShort = 0x25,     /* Push a signed short from a variable-width 32-bit operand. */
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
    PushNamespace = 0x31, /* Materialize a verified namespace constant. */
    PushScope = 0x30,     /* Push an operand onto the scope stack. */
    HasNext2 = 0x32,      /* Advance an enumeration through two local registers. */
    LoadInt8 = 0x35,     /* Read an unsigned byte from domain memory. */
    LoadInt16 = 0x36,    /* Read an unsigned little-endian halfword. */
    LoadInt32 = 0x37,    /* Read a signed little-endian word. */
    LoadFloat32 = 0x38,  /* Read IEEE binary32 as Number. */
    LoadFloat64 = 0x39,  /* Read IEEE binary64 as Number. */
    StoreInt8 = 0x3a,    /* Write the low byte. */
    StoreInt16 = 0x3b,   /* Write a little-endian halfword. */
    StoreInt32 = 0x3c,   /* Write a little-endian word. */
    StoreFloat32 = 0x3d, /* Write IEEE binary32. */
    StoreFloat64 = 0x3e, /* Write IEEE binary64. */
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
    SignExtend1 = 0x50,  /* Sign-extend the low bit to Int32. */
    SignExtend8 = 0x51,  /* Sign-extend the low byte to Int32. */
    SignExtend16 = 0x52, /* Sign-extend the low halfword to Int32. */
    ApplyType = 0x53,     /* Apply a runtime class argument to a generic factory. */
    NewObject = 0x55,    /* Construct own public properties from name/value pairs. */
    NewArray = 0x56,     /* Construct dense array elements in operand order. */
    NewActivation = 0x57,/* Allocate the managed slots of this method activation. */
    NewClass = 0x58,      /* Create the linked class and initialize its static scope. */
    GetDescendants = 0x59, /* Select matching descendants of an XML value. */
    NewCatch = 0x5a,      /* Allocate the scope described by an exception table entry. */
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
    DeleteProperty = 0x6a, /* Delete a named property when it is configurable. */
    GetSlot = 0x6c,       /* Read a fixed slot from the receiver. */
    SetSlot = 0x6d,       /* Write a fixed slot on the receiver. */
    GetGlobalSlot = 0x6e, /* Read a fixed slot on the script global. */
    SetGlobalSlot = 0x6f, /* Write a fixed slot on the script global. */
    ConvertString = 0x70, /* Explicitly stringify null and undefined as well. */
    EscapeXmlElement = 0x71, /* Escape an expression inserted as XML content. */
    EscapeXmlAttribute = 0x72, /* Escape an expression inserted in an XML attribute. */
    ConvertInt = 0x73,    /* Convert to signed 32-bit. */
    ConvertUInt = 0x74,   /* Convert to unsigned 32-bit. */
    ConvertNumber = 0x75,/* Convert to Number. */
    ConvertBoolean = 0x76, /* Convert to Boolean. */
    ConvertObject = 0x77, /* Reject null and undefined as object receivers. */
    CheckFilter = 0x78,   /* Require an XML or XMLList operand for an E4X filter. */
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
    Negate = 0x90,        /* Negate a Number. */
    Increment = 0x91,     /* Add one as Number. */
    IncLocal = 0x92,      /* Add one to a local as Number. */
    Decrement = 0x93,     /* Subtract one as Number. */
    DecLocal = 0x94,      /* Subtract one from a local as Number. */
    TypeOf = 0x95,        /* Replace one value with its ActionScript type name. */
    Not = 0x96,           /* Convert to Boolean and invert. */
    BitNot = 0x97,        /* Complement a signed 32-bit word. */
    Add = 0xa0,           /* Add Numbers or concatenate strings. */
    Subtract = 0xa1,      /* Subtract two Numbers. */
    Multiply = 0xa2,      /* Multiply two Numbers. */
    Divide = 0xa3,        /* Divide two Numbers. */
    Modulo = 0xa4,        /* Calculate the Number remainder. */
    ShiftLeft = 0xa5,     /* Shift a signed 32-bit word left. */
    ShiftRight = 0xa6,    /* Shift a signed 32-bit word right. */
    ShiftUnsigned = 0xa7, /* Shift an unsigned 32-bit word right. */
    BitAnd = 0xa8,        /* Intersect two signed 32-bit words. */
    BitOr = 0xa9,         /* Combine two signed 32-bit words. */
    BitXor = 0xaa,        /* XOR two signed 32-bit words. */
    Equals = 0xab,        /* Compare values with abstract equality. */
    StrictEquals = 0xac,  /* Compare exact values and object identities without coercion. */
    LessThan = 0xad,      /* Compare ordered values with <. */
    LessEqual = 0xae,     /* Compare ordered values with <=. */
    GreaterThan = 0xaf,   /* Compare ordered values with >. */
    GreaterEqual = 0xb0,  /* Compare ordered values with >=. */
    InstanceOf = 0xb1,    /* Test the class or function prototype chain. */
    IsType = 0xb2,        /* Test for membership in a named reference type. */
    IsTypeLate = 0xb3,    /* Use the authored class value supplied on the stack. */
    In = 0xb4,           /* Test membership without evaluating a getter. */
    IncrementInt = 0xc0,  /* Increment with signed 32-bit wrap. */
    DecrementInt = 0xc1,  /* Decrement with signed 32-bit wrap. */
    IncLocalInt = 0xc2,   /* Increment a local with signed 32-bit wrap. */
    DecLocalInt = 0xc3,   /* Decrement a local with signed 32-bit wrap. */
    NegateInt = 0xc4,     /* Negate with signed 32-bit wrap. */
    AddInt = 0xc5,        /* Add with signed 32-bit wrap. */
    SubtractInt = 0xc6,   /* Subtract with signed 32-bit wrap. */
    MultiplyInt = 0xc7,   /* Multiply with signed 32-bit wrap. */
    GetLocal0 = 0xd0,     /* First fixed local read opcode. */
    GetLocal3 = 0xd3,     /* Last fixed local read opcode. */
    SetLocal0 = 0xd4,     /* First fixed local write opcode. */
    SetLocal3 = 0xd7,     /* Last fixed local write opcode. */
    Debug = 0xef,         /* Debugger local declaration. */
    DebugLine = 0xf0,     /* Source line marker. */
    DebugFile = 0xf1,     /* Source file marker. */
    GetPublicLate = 0x100, /* Verified public MultinameL read, outside the ABC opcode range. */
    SetPublicLate = 0x101, /* Verified public MultinameL write. */
    DeletePublicLate = 0x102, /* Verified public MultinameL deletion. */
    CallPublicLate = 0x103, /* Call a property with a verified stack key. */
    CallPublicLateVoid = 0x104, /* Call a property with a stack key and discard the result. */
    GetQualifiedLate = 0x105,   /* Read using linked and runtime QName operands. */
    SetQualifiedLate = 0x106,   /* Write using linked and runtime QName operands. */
    DeleteQualifiedLate = 0x107, /* Delete using linked and runtime QName operands. */
    DescendantsLate = 0x108,     /* Query descendants with a computed selector. */
    CallQualifiedLate = 0x109,   /* Call using linked and runtime QName operands. */
    CallQualifiedLateVoid = 0x10a, /* Discard the result of a qualified runtime call. */
    ConstructQualifiedLate = 0x10b, /* Construct from a computed property. */
    FindQualifiedLate = 0x10c, /* Locate a computed name in the scope chain. */
    FindQualifiedStrictLate = 0x10d, /* Locate a computed name, requiring a visible match. */
    GetSuperLate = 0x10e, /* Read a computed name from the lexical base. */
    SetSuperLate = 0x10f, /* Write a computed name on the lexical base. */
    CallSuperLate = 0x110, /* Call a computed method on the lexical base. */
    CallSuperLateVoid = 0x111 /* Call the lexical base and discard the result. */
};


/* EN: Return whether opcode has one S24 displacement and may fall through.
 * RU: Проверить, содержит ли opcode одно смещение S24 и допускает ли следующий шаг. */
inline bool is_relative_branch(Opcode opcode)
{
    return opcode >= IfNotLessThan && opcode <= IfStrictNotEqual;
}


/* EN: Report possible ActionScript exceptions from the instruction itself.
 * RU: Указать, может ли сама инструкция выбросить исключение ActionScript. */
inline bool can_throw(Opcode opcode)
{
    switch (opcode)
    {
    case Nop:
    case Label:
    case GetLocal:
    case SetLocal:
    case Kill:
    case PushNull:
    case PushUndefined:
    case PushTrue:
    case PushFalse:
    case PushNaN:
    case PushByte:
    case PushShort:
    case PushString:
    case PushInt:
    case PushUInt:
    case PushDouble:
    case Pop:
    case Dup:
    case Swap:
    case PopScope:
    case GetScopeObject:
    case GetGlobalScope:
        return false;
    default:
        return true;
    }
}


/* EN: Return whether opcode reads and writes a local without using the operand stack.
 * RU: Проверить, читает ли и меняет ли opcode локальную переменную без стека. */
inline bool is_local_numeric(Opcode opcode)
{
    return opcode == IncLocal || opcode == DecLocal || opcode == IncLocalInt || opcode == DecLocalInt;
}


/* EN: Return the operand count of a stack scalar operator, or zero for other opcodes.
 * RU: Вернуть число операндов стекового скалярного оператора либо ноль для других кодов. */
inline unsigned int scalar_arity(Opcode opcode)
{
    if ((opcode >= Add && opcode <= GreaterEqual) || (opcode >= AddInt && opcode <= MultiplyInt))
    {
        return 2;
    }
    switch (opcode)
    {
    case SignExtend1:
    case SignExtend8:
    case SignExtend16:
    case Negate:
    case Increment:
    case Decrement:
    case BitNot:
    case IncrementInt:
    case DecrementInt:
    case NegateInt:
        return 1;
    default:
        return 0;
    }
}


/* EN: Return the count of operand stack entries used by a memory operation.
 * RU: Вернуть число операндов стека операции памяти. */
inline unsigned int memory_arity(Opcode opcode)
{
    if (opcode >= LoadInt8 && opcode <= LoadFloat64)
    {
        return 1;
    }
    return opcode >= StoreInt8 && opcode <= StoreFloat64 ? 2 : 0;
}


/* EN: Admit Player 10 memory and sign-extension opcodes only in SWF 10+.
 * RU: Разрешать операции памяти и расширение знака Player 10 только в SWF 10+. */
inline bool numeric_version_supported(Opcode opcode, unsigned int version)
{
    return version >= FVM_SWF_VERSION_10 ||
        (!memory_arity(opcode) && (opcode < SignExtend1 || opcode > SignExtend16));
}
}
#endif
