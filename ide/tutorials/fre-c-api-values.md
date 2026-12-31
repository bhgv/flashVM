# FRE API · Numbers, strings and null

[Русский](fre-c-api-values.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-context.md)

![Three payload bytes A, zero, B become four bytes including the FRE terminator](images/fre-c-api-values.svg)

Link with `flashvm`. Use these functions inside an active callback on its own thread. An `FREObject` is a temporary handle. Do not dereference, free, transfer or cache it. Return a current handle or NULL. To persist a value use the [context script slot](fre-c-api-context.md).

## Signatures

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectType(FREObject object, FREObjectType *objectType);
FREResult FREGetObjectAsDouble(FREObject object, double *value);
FREResult FRENewObjectFromDouble(double value, FREObject *object);
FREResult FREGetObjectAsBool(FREObject object, uint32_t *value);
FREResult FRENewObjectFromBool(uint32_t value, FREObject *object);
FREResult FREGetObjectAsInt32(FREObject object, int32_t *value);
FREResult FRENewObjectFromInt32(int32_t value, FREObject *object);
FREResult FREGetObjectAsUint32(FREObject object, uint32_t *value);
FREResult FRENewObjectFromUint32(uint32_t value, FREObject *object);
FREResult FREGetObjectAsUTF8(FREObject object, uint32_t *length, const uint8_t **value);
FREResult FRENewObjectFromUTF8(uint32_t length, const uint8_t *value, FREObject *object);
```

## Accepted values

**[Type](../../flashVM/doc/FREGETOBJECTTYPE.md)** returns `FRE_TYPE_NULL` for NULL. The other supported types are `FRE_TYPE_NUMBER`, `FRE_TYPE_BOOLEAN`, `FRE_TYPE_STRING`, `FRE_TYPE_BYTEARRAY` and `FRE_TYPE_BITMAPDATA`, `FRE_TYPE_ARRAY`, `FRE_TYPE_VECTOR` and `FRE_TYPE_OBJECT`. Sending an unsupported object or undefined from the host gives `FVM_UNSUPPORTED` before the callback runs. Returning NULL inside the callback instead conveys ActionScript null.

**ByteArray.** [Acquire](../../flashVM/doc/FREACQUIREBYTEARRAY.md) a temporary writable copy and [release](../../flashVM/doc/FRERELEASEBYTEARRAY.md) the same handle to commit. Only release is allowed during the edit. The context script slot accepts primitives. [Try a colour swap](fre-c-bytes.md).

**BitmapData.** [Acquire](../../flashVM/doc/FREACQUIREBITMAPDATA2.md), [mark](../../flashVM/doc/FREINVALIDATEBITMAPDATARECT.md) and [release](../../flashVM/doc/FRERELEASEBITMAPDATA.md). [Try editing an image](fre-c-bitmap.md).

**Array / Vector.** [Length](../../flashVM/doc/FREGETARRAYLENGTH.md), [Read](../../flashVM/doc/FREGETARRAYELEMENTAT.md), [Resize](../../flashVM/doc/FRESETARRAYLENGTH.md), [Write](../../flashVM/doc/FRESETARRAYELEMENTAT.md). [Урок / Tutorial](fre-c-array.md).

**Object.** [FREGetObjectProperty](../../flashVM/doc/FREGETOBJECTPROPERTY.md) · [FRESetObjectProperty](../../flashVM/doc/FRESETOBJECTPROPERTY.md)

**Number.** [AsDouble](../../flashVM/doc/FREGETOBJECTASDOUBLE.md) requires a Number. [FromDouble](../../flashVM/doc/FRENEWOBJECTFROMDOUBLE.md) creates a Number. [AsInt32](../../flashVM/doc/FREGETOBJECTASINT32.md) accepts integers from −2147483648 to 2147483647. [AsUint32](../../flashVM/doc/FREGETOBJECTASUINT32.md) accepts 0 to 4294967295. Both integer readers accept Boolean as 0 or 1 and reject fractions, NaN and infinity. [FromInt32](../../flashVM/doc/FRENEWOBJECTFROMINT32.md) and [FromUint32](../../flashVM/doc/FRENEWOBJECTFROMUINT32.md) create Numbers.

**Boolean.** [AsBool](../../flashVM/doc/FREGETOBJECTASBOOL.md) requires Boolean and writes 0 or 1. [FromBool](../../flashVM/doc/FRENEWOBJECTFROMBOOL.md) maps any nonzero input to true. A Number equal to 1 is still a type mismatch for the Boolean reader.

**String.** [AsUTF8](../../flashVM/doc/FREGETOBJECTASUTF8.md) borrows immutable bytes. Copy them before another FRE operation or return. [FromUTF8](../../flashVM/doc/FRENEWOBJECTFROMUTF8.md) copies the input. Both lengths count bytes **including the final zero**. Embedded zeros are significant. Call this helper from a callback and compare with the [string tests](../../flashVM/tests/fre_script_data.cpp).

```c
#include "flashvm/fre_values.h"

FREObject label(void)
{
    static const uint8_t bytes[] = {'A', 0, 'B', 0};
    FREObject result;
    if (FRENewObjectFromUTF8(sizeof(bytes), bytes, &result) != FRE_OK)
    {
        return NULL;
    }
    return result;
}
```

Reading the result via FRE gives length 4. In the corresponding host `FVM_Value`, `string_size` is 3. Using strlen would report only 1. An empty string needs one terminator byte in FRE.

## Failures

Check `FRE_OK` before using any output. A failed operation preserves its outputs. Expect `FRE_TYPE_MISMATCH` for the wrong primitive, `FRE_INVALID_OBJECT` for a stale handle during a callback, `FRE_WRONG_THREAD` outside a callback and `FRE_INVALID_ARGUMENT` for missing output storage. A failed allocation can give `FRE_INSUFFICIENT_MEMORY`. The [payload budget](../../flashVM/doc/FRE_ADAPTER.md) per call is 64 MiB or a smaller nonzero VM memory limit. Arguments, new handles and copied strings consume it.

[Previous](fre-c-api-context.md) · [Next](fre-c-api-status.md)
