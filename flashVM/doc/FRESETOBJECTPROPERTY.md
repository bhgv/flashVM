# FRESetObjectProperty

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

Link with flashvm. `object` is a callback-local Object, ByteArray or BitmapData token.
`propertyName` is the [same bounded UTF-8 name](FREGETOBJECTPROPERTY.md).
`value` is a current local token (NULL writes ActionScript null); no conversion.
`thrownException` may be NULL and remains unchanged because no script runs.

FRE_OK replaces the existing value through the GC write barrier. String
values enter VM storage before publication and their copied bytes including NUL
consume the remaining callback budget. Do not retain tokens across callbacks.
No allocation of new property slots, no inherited lookup, and no getters,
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

[FREGetObjectProperty](FREGETOBJECTPROPERTY.md) · [Tests](../tests/fre_properties.cpp) · [Implementation](../src/capi/fre_properties.cpp) · [Declaration](../include/flashvm/fre_values.h#L248)
