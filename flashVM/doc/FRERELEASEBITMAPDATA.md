# FREReleaseBitmapData

[Русский](FRERELEASEBITMAPDATA.ru.md) · [API](API_INDEX.md) · [FRE](FRE_ADAPTER.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-bitmap.md)

```c
#include "flashvm/fre_values.h"

FREResult FREReleaseBitmapData(FREObject object);
```

Finish either [bitmap acquisition](FREACQUIREBITMAPDATA.md) or
[extended acquisition](FREACQUIREBITMAPDATA2.md) with the identical token
on the same callback thread. On success copy only pixels marked with
[FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.md), then free the
private snapshot and dirty mask and return their budget. If no pixels are
marked, do not request redraw. Nontransparent bitmaps retain alpha 255.
A locked bitmap is updated according to the VM's lock/unlock presentation rules.

Return `FRE_OK` on success; `FRE_WRONG_THREAD` outside a callback,
`FRE_INVALID_OBJECT` for stale or foreign non-null token, `FRE_TYPE_MISMATCH`
for non-bitmap input, `FRE_ILLEGAL_STATE` for a missing/mismatched view, disposed
or changed storage or inability to schedule publication. A failed release
does not invalidate the buffer or commit pixels. Exiting the callback with an
open view fails that invocation and discards the snapshot, including on an
exception. Even a read-only view must be released. Link with `flashvm`.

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
