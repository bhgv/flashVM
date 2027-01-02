# FRESetObjectProperty

**0.3135 · [FRE](FRECALLOBJECTMETHOD.md).** Public AS3 methods, slots and accessors on local Object subclasses share the AIR execution budget.

**0.3127.** [FRENewObject](FRENEWOBJECT.md#vector) creates typed vectors. Read and write length and fixed through properties. When fixed is true, the length is protected and existing elements remain writable.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d) reports FRE_TYPE_OBJECT. position returns an independent Vector3D and rawData a copy of 16 column-major coefficients in a Vector.&lt;Number&gt;. Assign a changed copy back to update the matrix. A null rawData or another length leaves it unchanged. determinant is read-only.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.md#vector3d) reports FRE_TYPE_OBJECT. Extensions can write finite Numbers to x, y, z and w. The length and lengthSquared properties are read-only.

**0.3121 · Date.** Write the numeric fields of a native date. For names and restrictions see [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#date).

**0.3115 · Plain Object.** FRESetObjectProperty can create own fields on an Object constructed by FRENewObject during this callback. Previously existing writable data remains replaceable on input objects.

[Matrix](FRENEWOBJECT.md) exposes six finite numbers a, b, c, d, tx and ty by exact name. Private slot indices are inaccessible. The adapter rejects shadow descriptors and respects read-only flags on writes. [Tests](../tests/fre_matrix.inc).

[ColorTransform](FRENEWOBJECT.md) exposes the four `redMultiplier`, `greenMultiplier`, `blueMultiplier`, `alphaMultiplier` values and `redOffset`, `greenOffset`, `blueOffset`, `alphaOffset`. The AS3 field `color` reads packed RGB. Writing it takes the low 24 bits, zeroes the RGB multipliers and sets the three RGB offsets. Both alpha fields survive. Use finite Number tokens. The adapter checks the native getter and setter identities, rejects shadowed names and hides the internal alias `rgb`. See [composition and bitmap example](FRECALLOBJECTMETHOD.md) and [tests](../tests/fre_bitmap_color.inc).

[Point and Rectangle](FRENEWOBJECT.md) report FRE_TYPE_OBJECT. Direct coordinates are x and y, plus width and height on Rectangle. Point.length is read-only. Rectangle exposes left, top, right, bottom, topLeft, bottomRight and size. Reading a corner or size produces an independent Point. Assign a Point to update both axes. Moving a leading edge preserves the opposite edge. Setting right or bottom can give a negative extent. A failed component cancels the entire update. The adapter verifies the native descriptor, bypasses guest dispatch and accepts only finite coordinate values. [Geometry tests](../tests/fre_geometry.inc) · [Methods](FRECALLOBJECTMETHOD.md).

[FRE pixel access for BitmapData](FRECALLOBJECTMETHOD.md). FRE_TYPE_BITMAPDATA exposes width and height in pixels, Boolean transparent and rect. Each read of rect returns a new [Rectangle](../tests/fre_bitmap_bounds.inc) at (0,0) covering the whole bitmap. The internal name rectangle is unavailable. Writes return FRE_READ_ONLY. Disposed bitmaps and outstanding acquisitions give FRE_ILLEGAL_STATE.

[Русский](FRESETOBJECTPROPERTY.ru.md) · [FRE adapter](FRE_ADAPTER.md#properties) · [API index](API_INDEX.md)

Replace an existing own public data property without executing ActionScript.

```c
#include "flashvm/fre_values.h"
FREResult FRESetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject value, FREObject *thrownException);
```

Link with flashvm. `object` is a callback-local Object, Date, ByteArray or BitmapData token.
`propertyName` is the [same bounded UTF-8 name](FREGETOBJECTPROPERTY.md).
`value` is a current local token (NULL writes ActionScript null); no conversion.
`thrownException` may be NULL and remains unchanged because no script runs.

FRE_OK replaces the existing value through the GC write barrier. String
values enter VM storage before publication and their copied bytes including NUL
consume the remaining callback budget. Do not retain tokens across callbacks.
No inherited assignment, getters,
setters, coercion or watchers. FRE_READ_ONLY for a read-only own property.
FRE_NO_SUCH_NAME, FRE_TYPE_MISMATCH, FRE_INVALID_OBJECT, FRE_INVALID_ARGUMENT,
FRE_WRONG_THREAD, FRE_ILLEGAL_STATE and FRE_INSUFFICIENT_MEMORY follow the read
contract; work-budget refusal is FRE_ILLEGAL_STATE. Failure does not change
the property or exception output. Use only in the active owner callback.

Since v0.2987, complete local ByteArray permits writes to length and position (exact uint Number), objectEncoding (0 or 3), endian (exact bigEndian or littleEndian string). bytesAvailable is read-only. Incorrect types or fractional/negative numbers return FRE_TYPE_MISMATCH; other integral objectEncoding values return FRE_INVALID_ARGUMENT. Resize uses the existing bounded VM resize, zero-filled growth, preserved prefix and cursor clamped to new length. Growth debits the logical frame budget, with no refund on shrink; acquisition requires its own temporary byte budget. Resize of domainMemory, shared Worker storage or a URLStream prefix is rejected. Failure leaves data unchanged. See [implementation](../src/capi/fre_byte_properties.cpp) and [test](../tests/fre_construct.cpp).

## Example

Inside a registered callback with argc and argv:

```c
FREObject score;
if (argc == 1 && FRENewObjectFromInt32(42, &score) == FRE_OK &&
    FRESetObjectProperty(argv[0], (const uint8_t *)"score", score, NULL) == FRE_OK)
{
    return argv[0];
}
return NULL;
```

### Constructing a result

Only a plain Object from FRENewObject in this frame can gain new data fields. This also applies through a second token for the same object. GC keeps the record alive until return. A later callback may replace an existing writable field. Adding a key to an input or a decoded AMF3 record gives FRE_NO_SUCH_NAME. Numeric keys use index storage. A new named field costs sizeof([FVM_Value](../include/flashvm/value.h#L26)) plus the key bytes including NUL. A numeric slot costs sizeof([FVM_Value](../include/flashvm/value.h#L26)). Replacement does not pay for the slot again. String values are charged separately. The __proto__ key, new constructor fields and collisions with the built-in prototype are refused. No script runs.

[Lifetime test](../tests/fre_property_creation.inc) · [Round trip through AMF3](../tests/fre_method_amf.inc) · [Frame](../src/capi/fre_frame.hpp)

In an active callback, create a record with one numeric field. If successful, return the output token from that callback.

~~~c
static FREResult make_record(FREObject *output)
{
    FREObject result, score;
    FREResult status;
    if (!output)
        return FRE_INVALID_ARGUMENT;
    status = FRENewObject((const uint8_t *)"Object", 0, 0, &result, 0);
    if (status == FRE_OK)
        status = FRENewObjectFromInt32(42, &score);
    if (status == FRE_OK)
        status = FRESetObjectProperty(result, (const uint8_t *)"score", score, 0);
    if (status == FRE_OK)
        *output = result;
    return status;
}
~~~

[FREGetObjectProperty](FREGETOBJECTPROPERTY.md) · [Tests](../tests/fre_properties.cpp) · [Implementation](../src/capi/fre_properties.cpp) · [Declaration](../include/flashvm/fre_values.h#L248)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
