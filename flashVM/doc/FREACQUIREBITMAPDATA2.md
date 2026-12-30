# FREAcquireBitmapData2

[Русский](FREACQUIREBITMAPDATA2.ru.md) · [API](API_INDEX.md) · [FRE](FRE_ADAPTER.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-bitmap.md)

```c
#include "flashvm/fre_values.h"

FREResult FREAcquireBitmapData2(FREObject object, FREBitmapData2 *out);
```

Acquire a private, writable snapshot of a live local AVM2 BitmapData on the
callback thread. Supply a current object token and a writable descriptor.
Link with `flashvm`. On success, width and height count pixels;
`hasAlpha` is 1 for transparent BitmapData, 0 for opaque. Words are straight,
native-endian ARGB32 (numeric `0xAARRGGBB`), not RGBA bytes.
`lineStride32` counts 32-bit words, not bytes; it equals width in FlashVM.
Rows start at the top. `isPremultiplied` is 0. For opaque images alpha is forced
to 255, both on acquire and on commit.

The adapter owns the pointer `bits32`, valid only until successful release
or callback exit. Modifying the descriptor cannot change the image shape.
For each region you edit call [FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.md)
and then [FREReleaseBitmapData](FRERELEASEBITMAPDATA.md) with the original token.
Unmarked words are not written back. Acquire only one ByteArray or BitmapData
view at a time; all other FRE operations on this thread are blocked except
the matching mark or release operation. Do not retain, free or share the pointer.
For portability use [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.md) when
explicit row orientation is needed.

| Result | Reason |
| --- | --- |
| `FRE_OK` | Descriptor filled; release required even for read-only access. |
| `FRE_WRONG_THREAD` | No callback on this thread. |
| `FRE_ILLEGAL_STATE` | Another view is active; bitmap is disposed or its storage is invalid. |
| `FRE_INVALID_ARGUMENT` | Null output pointer. |
| `FRE_INVALID_OBJECT` | Stale or foreign non-null token. |
| `FRE_TYPE_MISMATCH` | Not a local BitmapData (including null). |
| `FRE_INSUFFICIENT_MEMORY` | Allocation failed or snapshot exceeds remaining budget. |

Failure leaves the descriptor unchanged. For N = width × height, the temporary
charge is 4N + ceil(N/8) bytes. Maximum dimensions follow the current VM
BitmapData limit of 2880 × 2880; the call's shared budget is 64 MiB or a smaller
nonzero configured memory limit, including its argument handles and strings.
See [adapter](FRE_ADAPTER.md#bitmap) and [limits](../../docs/LIMITS.md).

This extended record adds `isInvertedY` before the pointer. FlashVM sets it to 0; in other implementations respect the reported orientation.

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
