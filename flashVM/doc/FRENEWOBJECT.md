# FRENewObject

**0.3136.** An AIR callback can construct a public Object subclass already initialized in the calling movie.

Built-in names retain priority. For a public AS3 class use the same local name, dotted package name or package::name as AVM2 reflection. The [lookup](../src/avm2/reflection_definitions.inc) charges the calling script for each class examined. Only visible definitions in the caller's own domain with a completed script initializer are eligible. Lookup does not initialize lazy scripts or search parent movies. Interfaces, display classes and unrecognized names return FRE_NO_SUCH_NAME.

For example, the [executable fixture](../tests/fre_air_record.inc) calls `FRENewObject((const uint8_t *)"GuestRecord", 1, &arg, &result, &thrown)`. A 5 creates a separate object with code equal to 5. A 0 makes this constructor throw the number 0. FRE_ACTIONSCRIPT_ERROR leaves result untouched and writes the thrown value only when requested. A failed constructor does not roll back script side effects. Arguments, result and exception use the same token lifetime and limits as [FRECallObjectMethod](FRECALLOBJECTMETHOD.md).

**0.3130 · Error.** Use Error, TypeError or another built-in [AVM2 error class](../src/avm2/error.cpp). Classes in flash.errors need that prefix, as in flash.errors.IOError or flash.errors::IOError. Supply no arguments, a message String or a message and an exact signed int32 Number. Defaults are the empty string and zero. The [constructor](../src/capi/fre_error_construct.inc) preserves embedded NULs. Neither implicit conversions nor a guest constructor run. [Budget and lifetime tests](../tests/fre_error_construct.inc).

**0.3128.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#vector) accepts ranges and numeric batches.

## Vector

In a live callback this creates a fixed-length buffer holding (3, 0, 0). The transformVectors method of [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d) can take the same buffer as input and output. Indexed writes remain available when fixed is true.

```c
FREObject args[2], xyz;
FREResult result = FRENewObjectFromDouble(3, &args[0]);
if (result == FRE_OK) {
    result = FRENewObjectFromBool(1, &args[1]);
}
if (result == FRE_OK) {
    result = FRENewObject((const uint8_t *)"Vector.<Number>", 2, args, &xyz, 0);
}
if (result == FRE_OK) {
    result = FRESetArrayElementAt(xyz, 0, args[0]);
}
```

Use `Vector.<T>` with int, uint, Number, *, Object, String, Vector3D or BitmapData. One additional level of nesting is supported for all except BitmapData, for example `Vector.<Vector.<Number>>`. The adapter accepts AVM2 reflection names such as `__AS3__.vec::Vector.<flash.geom::Vector3D>` and fully qualified source names such as `Vector.<flash.display.BitmapData>`. An unknown class yields FRE_NO_SUCH_NAME without guest dispatch.

The first argument is an integral Number from 0 to 4294967295. The second is a Boolean. Defaults are length zero and fixed false. Dense storage must fit the byte limit, callback budget and VM work limit. A failure leaves the output token unchanged. The result reports FRE_TYPE_VECTOR. Use FREGetObjectProperty and FRESetObjectProperty with length and fixed. A fractional length yields FRE_INVALID_ARGUMENT. Assigning length on a fixed vector yields FRE_READ_ONLY. Set fixed to false before resizing.

[Implementation](../src/capi/fre_vector_construct.inc) · [Examples and budget tests](../tests/fre_method_vectors.inc)

## Other constructors

**0.3121 · Date.** Create the epoch inside a live FRE callback

```c
FREObject epoch, ms;
FREResult result = FRENewObjectFromDouble(0, &ms);
if (result == FRE_OK) {
    result = FRENewObject((const uint8_t *)"Date", 1, &ms, &epoch, 0);
}
```

**0.3114 · ByteArray.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md) supports readObject() and writeObject(value) on a private complete ByteArray with objectEncoding 3. No ActionScript serialization callbacks are invoked. Failed calls leave both cursor and data unchanged.

[Русский](FRENEWOBJECT.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Array access](FREGETARRAYELEMENTAT.md)

Construct a new built-in Object, Array, Point, Rectangle, Matrix, ColorTransform, Vector3D, Matrix3D, Vector, Date, ByteArray or BitmapData in the current live owner callback of the FlashVM FRE source adapter.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObject(const uint8_t *className, uint32_t argc,
                      FREObject argv[], FREObject *object,
                      FREObject *thrownException);
```

Link with `flashvm`. The NUL-terminated, valid UTF-8 class name is case-sensitive, at most 1024 bytes excluding NUL. The exact supported names are:

- `Object`: zero arguments or one AS null; a new plain Object with the original built-in prototype. The creating callback can add own fields using [FRESetObjectProperty](FRESETOBJECTPROPERTY.md).
- `Array`: zero arguments makes an empty Array. One Number makes a sparse array of that exact integral length (0..4294967295), without allocating holes. Other argument lists copy each supported current local handle into an own element, including AS null. Strings are copied into VM storage with their counted length, including embedded NUL. Objects remain identity-preserving references.

- `flash.geom.Point` and `flash.geom.Rectangle` take up to two and four finite Numbers respectively. Supply x, y, width and height in that order. Missing coordinates default to zero. Short names and the `::` separator also work. Both have native prototypes and report FRE_TYPE_OBJECT. [Read](FREGETOBJECTPROPERTY.md) and [write](FRESETOBJECTPROPERTY.md) direct numeric coordinates and derived Rectangle edges, corners and size. Point.length is read-only. Fields, token and root cost four or six [FVM_Value](../include/flashvm/value.h#L26) records. [Budget and GC tests](../tests/fre_geometry.inc).

- [`flash.geom.Matrix`](../src/capi/fre_matrix.hpp), `flash.geom::Matrix` and `Matrix` accept up to six finite Number values in a, b, c, d, tx, ty order. Omitted coefficients use the corresponding identity values (1, 0, 0, 1, 0, 0). This local AVM2 type has private slots and reports FRE_TYPE_OBJECT. Coefficients, token and root cost eight [FVM_Value](../include/flashvm/value.h#L26) cells. [Methods](FRECALLOBJECTMETHOD.md) · [Tests](../tests/fre_matrix.inc).

- [`flash.geom.ColorTransform`](../src/capi/fre_color_construct.inc) also accepts `flash.geom::ColorTransform` and `ColorTransform`. Supply up to eight finite Numbers in RGBA multiplier order and then RGBA offset order. Defaults are one for multipliers and zero for offsets. Pass the private state to [BitmapData.colorTransform](FRECALLOBJECTMETHOD.md). Use [FREGetObjectProperty](FREGETOBJECTPROPERTY.md) and [FRESetObjectProperty](FRESETOBJECTPROPERTY.md) for individual channels or packed `color`.

- [Vector](#vector) accepts an optional length and fixed flag. The class name specifies the element type.

- [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d) takes an optional Vector.&lt;Number&gt; of 16 coefficients in column order. No argument, null or another length yields identity. Both flash.geom.Matrix3D and flash.geom::Matrix3D are accepted.

- [Vector3D](FRECALLOBJECTMETHOD.md#vector3d) accepts zero to four finite Numbers in x, y, z, w order. Omitted coordinates default to zero. The names flash.geom.Vector3D and flash.geom::Vector3D also work.

- [Date](../src/capi/fre_date.inc) accepts zero to seven Numbers. No arguments selects the current clock. One argument specifies milliseconds since the start of 1970 UTC. Two to seven specify local year, zero-based month, day of month, hours, minutes, seconds and milliseconds. The day defaults to 1 and the time of day defaults to midnight. Strings yield FRE_TYPE_MISMATCH. See [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#date).

- `flash.utils.ByteArray` (also `flash.utils::ByteArray` and `ByteArray`): no arguments creates an empty local big-endian buffer with position=0 and the AVM2 domain’s defaultObjectEncoding (AMF3 for direct host callbacks). Then [set length](FRESETOBJECTPROPERTY.md) and fill using [FREAcquireByteArray](FREACQUIREBYTEARRAY.md).

- `flash.display.BitmapData` (also `flash.display::BitmapData` and `BitmapData`): two required exact integer Numbers width/height (1–2880), optional exact Boolean transparent (default true), optional exact uint Number ARGB fill (default 0xffffffff). Uses the registered native type and its direct data prototype, without a getter, watcher or guest constructor; absent/altered descriptor is rejected. Opaque mode forces alpha to 255. The frame pays 4×width×height bytes plus token roots; [BitmapData acquisition](FREACQUIREBITMAPDATA2.md) has a separate temporary budget.

Provide `argv` for nonzero `argc` and a writable non-null `object`. On success a fresh callback token roots the object until return. Return it to the caller or use it with other FRE operations; never retain the handle across calls. No guest class lookup, property dispatch, constructor execution or coercion occurs; a replaced guest global cannot supply the constructor. An optional `thrownException` is never written, since this subset does not execute guest code. Failure leaves `object` unchanged.

| Status | Meaning |
| --- | --- |
| FRE_WRONG_THREAD | No active callback on this thread |
| FRE_ILLEGAL_STATE | No live owner, an acquired bitmap/byte view, absent built-in prototype, exhausted token or execution work budget |
| FRE_INVALID_ARGUMENT | Missing pointer, invalid name, unsupported Object/ByteArray arguments, invalid BitmapData dimensions/fill or Array length |
| FRE_TYPE_MISMATCH | BitmapData argument is not an exact Number/Boolean |
| FRE_INVALID_OBJECT | Unknown, stale or foreign argument token |
| FRE_NO_SUCH_NAME | Valid class name outside the supported class subset |
| FRE_INSUFFICIENT_MEMORY | Allocation failure or budget exceeded |

The existing 64 MiB callback budget (or smaller configured memory limit) charges two sizeof([FVM_Value](../include/flashvm/value.h#L26)) for the returned handle/root, one sizeof([FVM_Value](../include/flashvm/value.h#L26)) per packed cell, plus copied string bytes and terminators. Sparse holes are not cells. Array scanning and filling consume the existing execution-work budget. No external input, blocking I/O or general AIR class construction is performed.

### Example

Create a two-element Array containing a Number and null. If either call fails, return AS null rather than an invalid token.

```c
FREObject items[2], result;
if (FRENewObjectFromInt32(42, &items[0]) != FRE_OK) {
    return NULL;
}
items[1] = NULL;
if (FRENewObject((const uint8_t *)"Array", 2, items, &result, NULL) != FRE_OK) {
    return NULL;
}
return result;
```

[Declaration](../include/flashvm/fre_values.h) · [Implementation](../src/capi/fre_construct.cpp) · [Source-only AIR SWF51/GC/budget tests](../tests/fre_construct.cpp). Arbitrary named class construction, full exception propagation, added dynamic properties and foreign SDK ABI are separate open tasks.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
