# FREGetObjectType

**0.3135 · [FRE](FRECALLOBJECTMETHOD.md).** Public AS3 methods, slots and accessors on local Object subclasses share the AIR execution budget.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d) reports FRE_TYPE_OBJECT. position returns an independent Vector3D and rawData a copy of 16 column-major coefficients in a Vector.&lt;Number&gt;. Assign a changed copy back to update the matrix. A null rawData or another length leaves it unchanged. determinant is read-only.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.md#vector3d) reports FRE_TYPE_OBJECT. Extensions can write finite Numbers to x, y, z and w. The length and lengthSquared properties are read-only.

**0.3121 · Date.** A native Date from [FRENewObject](FRENEWOBJECT.md) or readObject() reports FRE_TYPE_OBJECT.

[ColorTransform](FRENEWOBJECT.md) reports FRE_TYPE_OBJECT. Private channel state is checked without getters.

[Point and Rectangle](FRENEWOBJECT.md) report FRE_TYPE_OBJECT. Only finite own coordinates x and y, plus width and height on Rectangle, are accessible. No getters, setters or watchers run.

[Русский](FREGETOBJECTTYPE.ru.md) · [FRE adapter](FRE_ADAPTER.md)

Identify a callback argument before choosing a getter. This source-level
FlashVM adapter distinguishes Number, Boolean, String, Object, ByteArray, BitmapData, Array, Vector and null.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectType(FREObject object, FREObjectType *objectType);
```

Link with `flashvm`. Call synchronously during a trusted native callback on
its own thread. The adapter owns the `object` handle for this invocation.
A null handle denotes ActionScript null. Pass a non-null writable pointer
as `objectType`.

On `FRE_OK`, the result is `FRE_TYPE_NUMBER`, `FRE_TYPE_BOOLEAN`,
`FRE_TYPE_STRING`, `FRE_TYPE_BYTEARRAY`, `FRE_TYPE_BITMAPDATA`, `FRE_TYPE_ARRAY`, `FRE_TYPE_VECTOR`, `FRE_TYPE_OBJECT` or `FRE_TYPE_NULL`. The output stays unchanged on failure.
Without an active callback on this thread the function returns
`FRE_WRONG_THREAD`. A missing output gives `FRE_INVALID_ARGUMENT`. A non-null
handle outside this call gives `FRE_INVALID_OBJECT`.

While this thread holds a [ByteArray view](FREACQUIREBYTEARRAY.md) or [BitmapData view](FREACQUIREBITMAPDATA.md),
the function returns `FRE_ILLEGAL_STATE`.

## Example

Use this body in the [registered callback example](FVM_FRE_CONTEXT_CREATE.md)
to return its first argument unchanged when it is a string.
Missing arguments, failed checks and other types return null. Checking the
tag avoids allocating a second copy of the string.

```c
FREObjectType kind;
if (argc > 0 && FREGetObjectType(argv[0], &kind) == FRE_OK &&
    kind == FRE_TYPE_STRING)
{
    return argv[0];
}
return NULL;
```

Read a [Number](FREGETOBJECTASDOUBLE.md), [Boolean](FREGETOBJECTASBOOL.md) or
[String](FREGETOBJECTASUTF8.md).

[Declaration](../include/flashvm/fre_values.h#L65) · [Type codes](../include/flashvm/fre_values.h#L40) · [Implementation](../src/capi/fre_values.cpp)
