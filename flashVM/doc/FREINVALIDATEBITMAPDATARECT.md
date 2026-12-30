# FREInvalidateBitmapDataRect

[Русский](FREINVALIDATEBITMAPDATARECT.ru.md) · [API](API_INDEX.md) · [FRE](FRE_ADAPTER.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-bitmap.md)

```c
#include "flashvm/fre_values.h"

FREResult FREInvalidateBitmapDataRect(FREObject object, uint32_t x, uint32_t y,
    uint32_t width, uint32_t height);
```

Mark a rectangle of the acquired bitmap for later writeback. The origin is
the top-left pixel. All four unsigned arguments count pixels; width and height
are extents, not final coordinates. The half-open rectangle must fit in the
original captured dimensions: x ≤ W, y ≤ H, width ≤ W − x, height ≤ H − y.
Empty rectangles inside this domain succeed without marking pixels.

Multiple calls form an exact union, not one bounding box. No writeback or
redraw occurs until [release](FRERELEASEBITMAPDATA.md). Marked pixels are copied
from the snapshot as it exists at release, so marking before or after changing
the buffer has the same result. Releasing without a mark discards all edits.

Return `FRE_OK` on success; `FRE_INVALID_ARGUMENT` for an out-of-range rectangle,
`FRE_WRONG_THREAD` outside a callback, `FRE_INVALID_OBJECT` for a stale/foreign
non-null token, `FRE_TYPE_MISMATCH` for non-bitmap input, `FRE_ILLEGAL_STATE`
if the exact captured token does not own the active bitmap view. On failure
the existing mask is preserved. Link with `flashvm`.

## Example

Body of a registered callback. On success the top-left pixel turns orange; other pixels remain unchanged.

```c
FREBitmapData2 view;
if (!argc || FREAcquireBitmapData2(argv[0], &view) != FRE_OK)
{
    return NULL;
}
view.bits32[0] = 0xffe89030U;
if (FREInvalidateBitmapDataRect(argv[0], 0, 0, 1, 1) != FRE_OK)
{
    FREReleaseBitmapData(argv[0]);
    return NULL;
}
return FREReleaseBitmapData(argv[0]) == FRE_OK ? argv[0] : NULL;
```

[Header / Объявление](../include/flashvm/fre_values.h) · [Implementation / Реализация](../src/capi/fre_bitmap_data.cpp) · [Tests / Проверки](../tests/fre_bitmap_data.cpp)
