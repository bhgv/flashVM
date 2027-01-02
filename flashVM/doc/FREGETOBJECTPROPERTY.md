# FREGetObjectProperty

**0.3135 · [FRE](FRECALLOBJECTMETHOD.md).** Public AS3 methods, slots and accessors on local Object subclasses share the AIR execution budget.

**0.3130 · Error.** The exception token from [FRECallObjectMethod](FRECALLOBJECTMETHOD.md) and an Error created via [FRENewObject](FRENEWOBJECT.md) report FRE_TYPE_OBJECT. Read name and message as strings and errorID as Number. These three properties are read-only through FRE. The [reader](../src/capi/fre_error.inc) requires a tagged local error and rejects accessors, watchers and extra fields. [The AIR test](../tests/fre_air_guest.inc) reads TypeError 1009 after a null dereference, returns the exception as data and checks it after collection.

**0.3127.** [FRENewObject](FRENEWOBJECT.md#vector) creates typed vectors. Read and write length and fixed through properties. When fixed is true, the length is protected and existing elements remain writable.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d) reports FRE_TYPE_OBJECT. position returns an independent Vector3D and rawData a copy of 16 column-major coefficients in a Vector.&lt;Number&gt;. Assign a changed copy back to update the matrix. A null rawData or another length leaves it unchanged. determinant is read-only.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.md#vector3d) reports FRE_TYPE_OBJECT. Extensions can write finite Numbers to x, y, z and w. The length and lengthSquared properties are read-only.

**0.3121 · Date.** Read the numeric fields of a native date. For names and restrictions see [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#date).

**0.3115 · Plain Object.** [FRESetObjectProperty](FRESETOBJECTPROPERTY.md) can create own fields on an Object constructed by FRENewObject during this callback. Previously existing writable data remains replaceable on input objects.

[Matrix](FRENEWOBJECT.md) exposes six finite numbers a, b, c, d, tx and ty by exact name. Private slot indices are inaccessible. The adapter rejects shadow descriptors and respects read-only flags on writes. [Tests](../tests/fre_matrix.inc).

[ColorTransform](FRENEWOBJECT.md) exposes the four `redMultiplier`, `greenMultiplier`, `blueMultiplier`, `alphaMultiplier` values and `redOffset`, `greenOffset`, `blueOffset`, `alphaOffset`. The AS3 field `color` reads packed RGB. Writing it takes the low 24 bits, zeroes the RGB multipliers and sets the three RGB offsets. Both alpha fields survive. Use finite Number tokens. The adapter checks the native getter and setter identities, rejects shadowed names and hides the internal alias `rgb`. See [composition and bitmap example](FRECALLOBJECTMETHOD.md) and [tests](../tests/fre_bitmap_color.inc).

[Point and Rectangle](FRENEWOBJECT.md) report FRE_TYPE_OBJECT. Direct coordinates are x and y, plus width and height on Rectangle. Point.length is read-only. Rectangle exposes left, top, right, bottom, topLeft, bottomRight and size. Reading a corner or size produces an independent Point. Assign a Point to update both axes. Moving a leading edge preserves the opposite edge. Setting right or bottom can give a negative extent. A failed component cancels the entire update. The adapter verifies the native descriptor, bypasses guest dispatch and accepts only finite coordinate values. [Geometry tests](../tests/fre_geometry.inc) · [Methods](FRECALLOBJECTMETHOD.md).

[FRE pixel access for BitmapData](FRECALLOBJECTMETHOD.md). FRE_TYPE_BITMAPDATA exposes width and height in pixels, Boolean transparent and rect. Each read of rect returns a new [Rectangle](../tests/fre_bitmap_bounds.inc) at (0,0) covering the whole bitmap. The internal name rectangle is unavailable. Writes return FRE_READ_ONLY. Disposed bitmaps and outstanding acquisitions give FRE_ILLEGAL_STATE.

[Русский](FREGETOBJECTPROPERTY.ru.md) · [FRE adapter](FRE_ADAPTER.md#properties) · [API index](API_INDEX.md)

Read an existing own public data property of an ordinary owner-local Object or a native Date, ByteArray or BitmapData property.

```c
#include "flashvm/fre_values.h"
FREResult FREGetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject *value, FREObject *thrownException);
```

Link with flashvm. `object` is a current callback token of type FRE_TYPE_OBJECT, FRE_TYPE_BYTEARRAY or FRE_TYPE_BITMAPDATA.
`propertyName` points to a NUL-terminated UTF-8 name, 0–1024 bytes excluding NUL;
leading control characters are rejected. Numeric names use the ordinary numeric
key rules. `value` must point to a writable token. `thrownException` is optional
and never written by this data-only subset; it does not execute script.

FRE_OK writes a fresh local token; actual null writes NULL, and existing
undefined writes a non-null never-valid token. Extracted supported objects
remain rooted until return, even after their parent is changed. Each extra
root costs sizeof([FVM_Value](../include/flashvm/value.h#L26)); strings cost their copied bytes including NUL.
The token belongs to the callback, cannot be used from another thread and
must not be saved after return.

FRE_NO_SUCH_NAME for absent, inherited or intrinsic __proto__ properties;
FRE_ILLEGAL_STATE for accessors, watchers, alternate index descriptors,
unsupported attributes, or an active bitmap/ByteArray view. FRE_INVALID_OBJECT
for a stale token; FRE_TYPE_MISMATCH for an unsupported object or value;
FRE_INVALID_ARGUMENT for invalid names or outputs; FRE_WRONG_THREAD for
no active callback; FRE_INSUFFICIENT_MEMORY for allocation/budget failure.
Read-only data is readable. Failure leaves both outputs unchanged.

Since v0.2987, complete local ByteArray supports native length, position, bytesAvailable, objectEncoding and endian. These are primitive snapshots. Shared Worker storage and private URLStream prefixes return FRE_ILLEGAL_STATE; arbitrary names and indices return FRE_NO_SUCH_NAME. No guest getter dispatch. [Constructor](FRENEWOBJECT.md).

## Example

Inside a registered callback where argc and argv are available:

```c
FREObject field;
if (argc == 1 && FREGetObjectProperty(argv[0],
        (const uint8_t *)"score", &field, NULL) == FRE_OK)
{
    FREObjectType type;
    if (FREGetObjectType(field, &type) == FRE_OK)
    {
        return field;
    }
}
return NULL;
```

[FRESetObjectProperty](FRESETOBJECTPROPERTY.md) · [FREGetObjectType](FREGETOBJECTTYPE.md) · [Tests](../tests/fre_properties.cpp) · [Implementation](../src/capi/fre_properties.cpp) · [Declaration](../include/flashvm/fre_values.h#L237)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
