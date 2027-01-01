# FRECallObjectMethod

[Русский](FRECALLOBJECTMETHOD.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Constructor](FRENEWOBJECT.md) · [Native properties](FREGETOBJECTPROPERTY.md)

The FlashVM FRE source adapter provides a deliberately restricted method dispatcher from the current owner-local FRE callback. It does not execute guest code.

```c
#include "flashvm/fre_values.h"

FREResult FRECallObjectMethod(FREObject object, const uint8_t *methodName,
    uint32_t argc, FREObject argv[], FREObject *result,
    FREObject *thrownException);
```

Link with `flashvm`. The target must be a complete native ByteArray in the current live owner, not shared, subscribed as domainMemory, or a partial URLStream buffer. The case-sensitive UTF-8 method name is NUL-terminated (1–1024 bytes excluding NUL). Alternate own descriptors, prototypes or metatables are not dispatched.

| Methods | Argument / result |
| --- | --- |
| readByte, readShort, readInt | zero arguments; signed Number |
| readUnsignedByte, readUnsignedShort, readUnsignedInt | zero arguments; unsigned Number |
| readBoolean | zero arguments; Boolean (nonzero byte means true) |
| writeByte, writeShort, writeInt | one exact signed 32-bit integral Number; low 8, 16, 32 bits |
| writeUnsignedInt | one exact unsigned 32-bit integral Number |
| writeBoolean | one exact Boolean |

Both endian settings use the existing AVM2 field codec. Writes grow the array within the existing native size/work and callback growth budgets; gaps are zero-filled. Reads check the complete field before advancing the cursor and issue a result token before committing the new position. No coercion takes place. For a non-null result pointer, writes return a null token; a null result pointer is also permitted for reads. The optional exception output is never written. Refused calls leave result, bytes and cursor unchanged.

| Status | Meaning |
| --- | --- |
| FRE_WRONG_THREAD | No current FRE callback |
| FRE_ILLEGAL_STATE | No live owner, acquired view, shared/subscribed/partial buffer, short read, execution work limit |
| FRE_INVALID_ARGUMENT | Null/invalid name or argument vector, wrong argument count |
| FRE_INVALID_OBJECT | Unknown current-call token |
| FRE_TYPE_MISMATCH | Wrong target or argument type, non-integral or out-of-range value |
| FRE_NO_SUCH_NAME | Unsupported or shadowed method |
| FRE_INSUFFICIENT_MEMORY | Size, callback growth/result budget or allocation failure |

A returned token is valid only for the current callback. No new memory limit is introduced. Floating-point/UTF/AMF/copy methods, arbitrary script and inherited dispatch, exception propagation and foreign SDK ABI compatibility are not part of this subset.

[Declaration](../include/flashvm/fre_values.h) · [Implementation](../src/capi/fre_methods.cpp) · [Native descriptor/codec](../src/avm2/byte_array.cpp) · [SWF51 interpreter/JIT and budget tests](../tests/fre_methods.cpp).
